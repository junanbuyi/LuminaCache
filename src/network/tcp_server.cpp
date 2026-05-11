#include "network/tcp_server.h"
#include "network/connection.h"
#include "../common/utils.h"
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

namespace cache {

TcpServer::TcpServer(const Config& config) 
    : config_(config), port_(config.getPort()), listen_fd_(-1), running_(false),
      event_loop_(nullptr), next_worker_(0) {
}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::start() {
    // 创建监听socket
    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ == -1) {
        std::cerr << "Failed to create socket: " << strerror(errno) << std::endl;
        return false;
    }
    
    // 设置SO_REUSEADDR
    Utils::setReuseAddr(listen_fd_, true);
    
    // 绑定地址
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port_);
    
    if (bind(listen_fd_, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        std::cerr << "Failed to bind: " << strerror(errno) << std::endl;
        close(listen_fd_);
        return false;
    }
    
    // 监听
    if (listen(listen_fd_, config_.getMaxClients()) == -1) {
        std::cerr << "Failed to listen: " << strerror(errno) << std::endl;
        close(listen_fd_);
        return false;
    }
    
    // 创建事件循环
    event_loop_ = new EventLoop();
    if (!event_loop_->create()) {
        std::cerr << "Failed to create event loop" << std::endl;
        close(listen_fd_);
        return false;
    }
    
    // 添加监听事件
    event_loop_->addEvent(listen_fd_, EventType::READABLE, 
        [this](int fd, void* data) { acceptConnection(); }, nullptr);
    
    running_ = true;
    
    // 启动工作线程
    int worker_count = config_.getWorkerThreads();
    for (int i = 0; i < worker_count; i++) {
        worker_threads_.emplace_back([this, i]() {
            EventLoop worker_loop;
            worker_loop.create();
            worker_event_loops_.push_back(&worker_loop);
            worker_loop.start();
        });
    }
    
    // 主线程运行事件循环
    event_loop_->start();
    
    return true;
}

void TcpServer::stop() {
    running_ = false;
    
    if (event_loop_) {
        event_loop_->stop();
        delete event_loop_;
        event_loop_ = nullptr;
    }
    
    if (listen_fd_ != -1) {
        close(listen_fd_);
        listen_fd_ = -1;
    }
    
    // 等待工作线程结束
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    worker_threads_.clear();
    worker_event_loops_.clear();
}

void TcpServer::wait() {
    // 等待主线程结束（不会结束，除非调用stop）
}

void TcpServer::acceptConnection() {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_fd = accept(listen_fd_, (struct sockaddr*)&client_addr, &client_len);
    if (client_fd == -1) {
        std::cerr << "Failed to accept: " << strerror(errno) << std::endl;
        return;
    }
    
    // 设置非阻塞
    Utils::setNonBlocking(client_fd);
    Utils::setTcpNoDelay(client_fd, true);
    
    // 创建连接对象
    EventLoop* worker_loop = worker_event_loops_[next_worker_ % worker_event_loops_.size()];
    next_worker_++;
    
    auto conn = std::make_shared<Connection>(client_fd, worker_loop);
    conn->setClientAddress(inet_ntoa(client_addr.sin_addr));
    conn->setClientPort(ntohs(client_addr.sin_port));
    conn->updateLastInteractionTime();
    
    // 添加到连接列表
    {
        std::unique_lock<std::mutex> lock(connections_mutex_);
        connections_.push_back(conn);
    }
    
    // 设置事件回调
    worker_loop->addEvent(client_fd, EventType::READABLE,
        [conn](int fd, void* data) { conn->handleRead(); }, nullptr);
    
    // 调用连接回调
    if (connection_callback_) {
        connection_callback_(conn);
    }
    
    std::cout << "New connection: " << conn->getClientAddress() 
              << ":" << conn->getClientPort() << std::endl;
}

void TcpServer::handleConnectionClose(std::shared_ptr<Connection> conn) {
    // 从连接列表移除
    {
        std::unique_lock<std::mutex> lock(connections_mutex_);
        auto it = std::find(connections_.begin(), connections_.end(), conn);
        if (it != connections_.end()) {
            connections_.erase(it);
        }
    }
    
    // 调用关闭回调
    if (close_callback_) {
        close_callback_(conn);
    }
    
    std::cout << "Connection closed: " << conn->getClientAddress() 
              << ":" << conn->getClientPort() << std::endl;
}

void TcpServer::cleanTimeoutConnections() {
    int64_t current_time = Utils::getCurrentTimeMillis();
    int timeout = config_.getTimeout() * 1000;  // 转换为毫秒
    
    std::unique_lock<std::mutex> lock(connections_mutex_);
    
    for (auto it = connections_.begin(); it != connections_.end(); ) {
        if (timeout > 0 && current_time - (*it)->getLastInteractionTime() > timeout) {
            (*it)->close();
            it = connections_.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace cache
