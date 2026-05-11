#ifndef CACHE_NETWORK_EVENT_LOOP_H
#define CACHE_NETWORK_EVENT_LOOP_H

#include <vector>
#include <functional>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <chrono>

struct epoll_event;

namespace cache {

/**
 * @brief 事件类型
 */
enum class EventType {
    NONE = 0,
    READABLE = 1,
    WRITABLE = 2
};

/**
 * @brief 事件回调函数类型
 */
using EventCallback = std::function<void(int, void*)>;

/**
 * @brief 定时器回调函数类型
 */
using TimerCallback = std::function<void(void*)>;

/**
 * @brief 定时器节点
 */
struct TimerNode {
    int64_t id;                    // 定时器ID
    int64_t expire_time;           // 过期时间（毫秒）
    int64_t interval;              // 间隔时间（毫秒），0表示一次性
    TimerCallback callback;         // 回调函数
    void* data;                    // 回调数据
    
    bool operator<(const TimerNode& other) const {
        return expire_time > other.expire_time;  // 小根堆
    }
};

/**
 * @brief 事件循环
 * 
 * 基于 epoll 的事件驱动模型
 */
class EventLoop {
public:
    /**
     * @brief 构造函数
     */
    EventLoop();
    ~EventLoop();

    /**
     * @brief 创建事件循环
     * @return 是否成功
     */
    bool create();

    /**
     * @brief 销毁事件循环
     */
    void destroy();

    /**
     * @brief 添加文件描述符到事件循环
     * @param fd 文件描述符
     * @param events 事件类型
     * @param callback 回调函数
     * @param data 回调数据
     * @return 是否成功
     */
    bool addEvent(int fd, EventType events, EventCallback callback, void* data);

    /**
     * @brief 修改文件描述符的事件
     */
    bool modifyEvent(int fd, EventType events, EventCallback callback, void* data);

    /**
     * @brief 删除文件描述符的事件
     */
    bool deleteEvent(int fd);

    /**
     * @brief 启动事件循环
     */
    void start();

    /**
     * @brief 停止事件循环
     */
    void stop();

    /**
     * @brief 等待事件并处理
     * @param timeout 超时时间（毫秒），-1表示无限等待
     * @return 处理的事件数量
     */
    int processEvents(int timeout = -1);

    /**
     * @brief 添加定时器
     * @param interval 间隔时间（毫秒）
     * @param callback 回调函数
     * @param data 回调数据
     * @param repeated 是否重复执行
     * @return 定时器ID
     */
    int64_t addTimer(int64_t interval, TimerCallback callback, void* data, bool repeated = false);

    /**
     * @brief 删除定时器
     * @param timer_id 定时器ID
     * @return 是否成功
     */
    bool deleteTimer(int64_t timer_id);

    /**
     * @brief 处理定时器
     */
    void processTimers();

    /**
     * @brief 获取当前时间（毫秒）
     */
    int64_t getCurrentTime();

    /**
     * @brief 是否在运行
     */
    bool isRunning() const { return running_; }

    /**
     * @brief 获取线程ID
     */
    std::thread::id getThreadId() const { return thread_id_; }

private:
    /**
     * @brief 初始化 epoll
     */
    bool initEpoll();

    /**
     * @brief 关闭 epoll
     */
    void closeEpoll();

    int epoll_fd_;                             // epoll 文件描述符
    std::vector<epoll_event> events_;          // 事件数组
    bool running_;                             // 是否正在运行
    std::thread::id thread_id_;               // 线程ID
    mutable std::mutex mutex_;                // 互斥锁
    
    // 文件描述符到回调的映射
    struct FdInfo {
        int fd;
        EventCallback read_callback;
        void* read_data;
        EventCallback write_callback;
        void* write_data;
    };
    std::unordered_map<int, FdInfo> fd_map_;  // 文件描述符映射
    
    // 定时器
    std::vector<TimerNode> timers_;            // 定时器堆
    int64_t next_timer_id_;                   // 下一个定时器ID
    std::mutex timer_mutex_;                  // 定时器互斥锁
};

} // namespace cache

#endif // CACHE_NETWORK_EVENT_LOOP_H
