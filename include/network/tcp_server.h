#ifndef CACHE_NETWORK_TCP_SERVER_H
#define CACHE_NETWORK_TCP_SERVER_H

#include "event_loop.h"
#include "../common/config.h"

#include <string>
#include <vector>
#include <memory>
#include <thread>
#include <atomic>
#include <functional>

namespace cache {

class Connection;

/**
 * @brief TCP 服务器
 * 
 * 负责监听端口、接受客户端连接
 */
class TcpServer {
public:
    /**
     * @brief 构造函数
     * @param config 服务器配置
     */
    TcpServer(const Config& config);
    ~TcpServer();

    /**
     * @brief 启动服务器
     * @return 是否成功
     */
    bool start();

    /**
     * @brief 停止服务器
     */
    void stop();

    /**
     * @brief 等待服务器停止
     */
    void wait();

    /**
     * @brief 获取监听端口
     */
    uint16_t getPort() const { return port_; }

    /**
     * @brief 获取连接数量
     */
    size_t getConnectionCount() const { return connections_.size(); }

    /**
     * @brief 设置连接回调函数
     */
    void setConnectionCallback(std::function<void(std::shared_ptr<Connection>)> callback) {
        connection_callback_ = callback;
    }

    /**
     * @brief 设置消息回调函数
     */
    void setMessageCallback(std::function<void(std::shared_ptr<Connection>, const std::string&)> callback) {
        message_callback_ = callback;
    }

    /**
     * @brief 设置关闭回调函数
     */
    void setCloseCallback(std::function<void(std::shared_ptr<Connection>)> callback) {
        close_callback_ = callback;
    }

private:
    /**
     * @brief 接受新连接
     */
    void acceptConnection();

    /**
     * @brief 处理连接关闭
     */
    void handleConnectionClose(std::shared_ptr<Connection> conn);

    /**
     * @brief 清理超时连接
     */
    void cleanTimeoutConnections();

    Config config_;                             // 服务器配置
    uint16_t port_;                            // 监听端口
    int listen_fd_;                            // 监听文件描述符
    std::atomic<bool> running_;                // 是否正在运行
    
    EventLoop* event_loop_;                    // 主线程事件循环
    
    // 连接管理
    std::vector<std::shared_ptr<Connection>> connections_;  // 所有连接
    mutable std::mutex connections_mutex_;       // 连接互斥锁
    
    // 回调函数
    std::function<void(std::shared_ptr<Connection>)> connection_callback_;
    std::function<void(std::shared_ptr<Connection>, const std::string&)> message_callback_;
    std::function<void(std::shared_ptr<Connection>)> close_callback_;
    
    // 工作线程池
    std::vector<std::thread> worker_threads_;   // 工作线程
    std::vector<EventLoop*> worker_event_loops_; // 工作线程事件循环
    size_t next_worker_;                       // 下一个工作线程索引
};

} // namespace cache

#endif // CACHE_NETWORK_TCP_SERVER_H
