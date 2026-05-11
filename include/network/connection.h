#ifndef CACHE_NETWORK_CONNECTION_H
#define CACHE_NETWORK_CONNECTION_H

#include "event_loop.h"
#include <string>
#include <vector>
#include <mutex>
#include <memory>
#include <chrono>

namespace cache {

/**
 * @brief 连接状态
 */
enum class ConnectionState {
    CONNECTED,      // 已连接
    CLOSING,        // 正在关闭
    CLOSED          // 已关闭
};

/**
 * @brief 客户端连接
 * 
 * 管理客户端连接的状态和缓冲区
 */
class Connection : public std::enable_shared_from_this<Connection> {
public:
    /**
     * @brief 构造函数
     * @param fd 文件描述符
     * @param event_loop 事件循环
     */
    Connection(int fd, EventLoop* event_loop);
    ~Connection();

    /**
     * @brief 获取文件描述符
     */
    int getFd() const { return fd_; }

    /**
     * @brief 获取事件循环
     */
    EventLoop* getEventLoop() const { return event_loop_; }

    /**
     * @brief 获取连接状态
     */
    ConnectionState getState() const { return state_; }

    /**
     * @brief 设置连接状态
     */
    void setState(ConnectionState state) { state_ = state; }

    /**
     * @brief 获取客户端地址
     */
    std::string getClientAddress() const { return client_address_; }

    /**
     * @brief 设置客户端地址
     */
    void setClientAddress(const std::string& address) { client_address_ = address; }

    /**
     * @brief 获取客户端端口
     */
    uint16_t getClientPort() const { return client_port_; }

    /**
     * @brief 设置客户端端口
     */
    void setClientPort(uint16_t port) { client_port_ = port; }

    /**
     * @brief 获取最后交互时间
     */
    int64_t getLastInteractionTime() const { return last_interaction_time_; }

    /**
     * @brief 更新最后交互时间
     */
    void updateLastInteractionTime() { last_interaction_time_ = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count(); }

    // ========== 缓冲区操作 ==========
    
    /**
     * @brief 读取数据
     * @param buffer 输出缓冲区
     * @return 读取的字节数，-1表示错误，0表示连接关闭
     */
    int read(std::vector<char>& buffer);

    /**
     * @brief 发送数据
     * @param data 数据指针
     * @param size 数据大小
     * @return 发送的字节数，-1表示错误
     */
    int send(const void* data, size_t size);

    /**
     * @brief 发送字符串
     */
    int send(const std::string& str);

    /**
     * @brief 获取输入缓冲区
     */
    const std::vector<char>& getInputBuffer() const { return input_buffer_; }

    /**
     * @brief 获取输出缓冲区
     */
    const std::vector<char>& getOutputBuffer() const { return output_buffer_; }

    /**
     * @brief 清除输入缓冲区
     */
    void clearInputBuffer() { input_buffer_.clear(); }

    /**
     * @brief 清除输出缓冲区
     */
    void clearOutputBuffer() { output_buffer_.clear(); }

    // ========== 事件处理 ==========
    
    /**
     * @brief 处理读事件
     */
    void handleRead();

    /**
     * @brief 处理写事件
     */
    void handleWrite();

    /**
     * @brief 处理关闭
     */
    void handleClose();

    /**
     * @brief 关闭连接
     */
    void close();

    /**
     * @brief 是否可写
     */
    bool isWritable() const { return !output_buffer_.empty(); }

private:
    /**
     * @brief 将数据添加到输出缓冲区
     */
    void addToOutputBuffer(const void* data, size_t size);

    int fd_;                                   // 文件描述符
    EventLoop* event_loop_;                    // 事件循环
    ConnectionState state_;                    // 连接状态
    
    std::string client_address_;               // 客户端地址
    uint16_t client_port_;                    // 客户端端口
    int64_t last_interaction_time_;           // 最后交互时间
    
    std::vector<char> input_buffer_;          // 输入缓冲区
    std::vector<char> output_buffer_;         // 输出缓冲区
    mutable std::mutex mutex_;                // 互斥锁
};

} // namespace cache

#endif // CACHE_NETWORK_CONNECTION_H
