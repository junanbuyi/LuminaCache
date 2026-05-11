#include "network/connection.h"
#include "../common/utils.h"
#include <iostream>
#include <sys/uio.h>
#include <unistd.h>
#include <cstring>

namespace cache {

Connection::Connection(int fd, EventLoop* event_loop)
    : fd_(fd), event_loop_(event_loop), state_(ConnectionState::CONNECTED),
      client_port_(0), last_interaction_time_(0) {
    updateLastInteractionTime();
}

Connection::~Connection() {
    close();
}

int Connection::read(std::vector<char>& buffer) {
    if (state_ == ConnectionState::CLOSED) {
        return -1;
    }
    
    // 读取数据
    char temp_buffer[4096];
    ssize_t n = ::read(fd_, temp_buffer, sizeof(temp_buffer));
    
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0;  // 没有数据可读
        }
        return -1;  // 错误
    }
    
    if (n == 0) {
        return 0;  // 连接关闭
    }
    
    // 添加到输入缓冲区
    std::unique_lock<std::mutex> lock(mutex_);
    input_buffer_.insert(input_buffer_.end(), temp_buffer, temp_buffer + n);
    
    return static_cast<int>(n);
}

int Connection::send(const void* data, size_t size) {
    if (state_ == ConnectionState::CLOSED) {
        return -1;
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 添加到输出缓冲区
    addToOutputBuffer(data, size);
    
    // 尝试立即发送
    return flushOutputBuffer();
}

int Connection::send(const std::string& str) {
    return send(str.c_str(), str.size());
}

void Connection::addToOutputBuffer(const void* data, size_t size) {
    const char* bytes = static_cast<const char*>(data);
    output_buffer_.insert(output_buffer_.end(), bytes, bytes + size);
}

int Connection::flushOutputBuffer() {
    if (output_buffer_.empty()) {
        return 0;
    }
    
    // 发送数据
    ssize_t n = ::send(fd_, output_buffer_.data(), output_buffer_.size(), MSG_NOSIGNAL);
    
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // 暂时无法发送，等待可写事件
            event_loop_->modifyEvent(fd_, EventType::READABLE | EventType::WRITABLE,
                nullptr, nullptr);
            return 0;
        }
        return -1;  // 错误
    }
    
    // 移除已发送的数据
    output_buffer_.erase(output_buffer_.begin(), output_buffer_.begin() + n);
    
    // 如果输出缓冲区为空，取消可写事件
    if (output_buffer_.empty()) {
        event_loop_->modifyEvent(fd_, EventType::READABLE, nullptr, nullptr);
    }
    
    return static_cast<int>(n);
}

void Connection::handleRead() {
    std::vector<char> buffer;
    int n = read(buffer);
    
    if (n < 0) {
        handleClose();
        return;
    }
    
    if (n == 0) {
        handleClose();
        return;
    }
    
    updateLastInteractionTime();
    
    // 调用消息回调
    if (message_callback_) {
        std::string data(buffer.begin(), buffer.end());
        message_callback_(shared_from_this(), data);
    }
}

void Connection::handleWrite() {
    std::unique_lock<std::mutex> lock(mutex_);
    flushOutputBuffer();
}

void Connection::handleClose() {
    if (state_ == ConnectionState::CLOSED) {
        return;
    }
    
    state_ = ConnectionState::CLOSED;
    
    // 关闭文件描述符
    if (fd_ != -1) {
        event_loop_->deleteEvent(fd_);
        close(fd_);
        fd_ = -1;
    }
}

void Connection::close() {
    handleClose();
}

} // namespace cache
