#include "network/event_loop.h"
#include <iostream>
#include <sys/epoll.h>
#include <unistd.h>
#include <cstring>
#include <algorithm>

namespace cache {

EventLoop::EventLoop() 
    : epoll_fd_(-1), running_(false), next_timer_id_(1) {
    events_.resize(1024);  // 初始事件数组大小
}

EventLoop::~EventLoop() {
    destroy();
}

bool EventLoop::create() {
    epoll_fd_ = epoll_create1(0);
    if (epoll_fd_ == -1) {
        std::cerr << "Failed to create epoll: " << strerror(errno) << std::endl;
        return false;
    }
    return true;
}

void EventLoop::destroy() {
    if (epoll_fd_ != -1) {
        close(epoll_fd_);
        epoll_fd_ = -1;
    }
}

bool EventLoop::addEvent(int fd, EventType events, EventCallback callback, void* data) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    
    if (events == EventType::READABLE) {
        ev.events = EPOLLIN;
    } else if (events == EventType::WRITABLE) {
        ev.events = EPOLLOUT;
    } else {
        ev.events = EPOLLIN | EPOLLOUT;
    }
    
    ev.data.fd = fd;
    
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd, &ev) == -1) {
        std::cerr << "Failed to add epoll event: " << strerror(errno) << std::endl;
        return false;
    }
    
    // 保存回调信息
    FdInfo info;
    info.fd = fd;
    
    if (events == EventType::READABLE || events == EventType::READABLE) {
        info.read_callback = callback;
        info.read_data = data;
    }
    if (events == EventType::WRITABLE || events == EventType::READABLE) {
        info.write_callback = callback;
        info.write_data = data;
    }
    
    fd_map_[fd] = info;
    return true;
}

bool EventLoop::modifyEvent(int fd, EventType events, EventCallback callback, void* data) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    auto it = fd_map_.find(fd);
    if (it == fd_map_.end()) {
        return false;
    }
    
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    
    if (events == EventType::READABLE) {
        ev.events = EPOLLIN;
        it->second.read_callback = callback;
        it->second.read_data = data;
    } else if (events == EventType::WRITABLE) {
        ev.events = EPOLLOUT;
        it->second.write_callback = callback;
        it->second.write_data = data;
    } else {
        ev.events = EPOLLIN | EPOLLOUT;
        it->second.read_callback = callback;
        it->second.read_data = data;
        it->second.write_callback = callback;
        it->second.write_data = data;
    }
    
    ev.data.fd = fd;
    
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, fd, &ev) == -1) {
        std::cerr << "Failed to modify epoll event: " << strerror(errno) << std::endl;
        return false;
    }
    
    return true;
}

bool EventLoop::deleteEvent(int fd) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr) == -1) {
        std::cerr << "Failed to delete epoll event: " << strerror(errno) << std::endl;
        return false;
    }
    
    fd_map_.erase(fd);
    return true;
}

void EventLoop::start() {
    if (running_) {
        return;
    }
    
    running_ = true;
    thread_id_ = std::this_thread::get_id();
    
    // 主循环
    while (running_) {
        processEvents(1000);  // 1秒超时
        processTimers();
    }
}

void EventLoop::stop() {
    running_ = false;
}

int EventLoop::processEvents(int timeout) {
    int num_events = epoll_wait(epoll_fd_, events_.data(), 
                                static_cast<int>(events_.size()), timeout);
    
    if (num_events == -1) {
        if (errno != EINTR) {
            std::cerr << "epoll_wait error: " << strerror(errno) << std::endl;
        }
        return 0;
    }
    
    for (int i = 0; i < num_events; i++) {
        int fd = events_[i].data.fd;
        uint32_t events = events_[i].events;
        
        std::shared_lock<std::mutex> lock(mutex_);
        auto it = fd_map_.find(fd);
        if (it == fd_map_.end()) {
            continue;
        }
        
        if (events & EPOLLIN) {
            if (it->second.read_callback) {
                it->second.read_callback(fd, it->second.read_data);
            }
        }
        
        if (events & EPOLLOUT) {
            if (it->second.write_callback) {
                it->second.write_callback(fd, it->second.write_data);
            }
        }
        
        if (events & (EPOLLERR | EPOLLHUP)) {
            // 错误 or 挂断
            if (it->second.read_callback) {
                it->second.read_callback(fd, it->second.read_data);
            }
        }
    }
    
    return num_events;
}

int64_t EventLoop::addTimer(int64_t interval, TimerCallback callback, void* data, bool repeated) {
    std::unique_lock<std::mutex> lock(timer_mutex_);
    
    int64_t timer_id = next_timer_id_++;
    int64_t expire_time = getCurrentTime() + interval;
    
    TimerNode node;
    node.id = timer_id;
    node.expire_time = expire_time;
    node.interval = repeated ? interval : 0;
    node.callback = callback;
    node.data = data;
    
    timers_.push_back(node);
    std::push_heap(timers_.begin(), timers_.end());
    
    return timer_id;
}

bool EventLoop::deleteTimer(int64_t timer_id) {
    std::unique_lock<std::mutex> lock(timer_mutex_);
    
    for (auto it = timers_.begin(); it != timers_.end(); ++it) {
        if (it->id == timer_id) {
            timers_.erase(it);
            std::make_heap(timers_.begin(), timers_.end());
            return true;
        }
    }
    
    return false;
}

void EventLoop::processTimers() {
    int64_t current_time = getCurrentTime();
    
    std::unique_lock<std::mutex> lock(timer_mutex_);
    
    while (!timers_.empty() && timers_[0].expire_time <= current_time) {
        TimerNode node = timers_[0];
        std::pop_heap(timers_.begin(), timers_.end());
        timers_.pop_back();
        
        // 执行回调
        if (node.callback) {
            node.callback(node.data);
        }
        
        // 如果是重复定时器，重新添加
        if (node.interval > 0) {
            node.expire_time = current_time + node.interval;
            timers_.push_back(node);
            std::push_heap(timers_.begin(), timers_.end());
        }
    }
}

int64_t EventLoop::getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
}

} // namespace cache
