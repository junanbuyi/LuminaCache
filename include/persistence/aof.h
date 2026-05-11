#ifndef CACHE_PERSISTENCE_AOF_H
#define CACHE_PERSISTENCE_AOF_H

#include "../storage/store.h"
#include "../common/config.h"

#include <string>
#include <fstream>
#include <mutex>
#include <thread>
#include <atomic>
#include <queue>
#include <condition_variable>

namespace cache {

/**
 * @brief AOF 缓冲区条目
 */
struct AofBufferEntry {
    std::string command;          // 命令
    int64_t timestamp;            // 时间戳
};

/**
 * @brief AOF 持久化
 * 
 * 异步追加日志方式持久化数据
 */
class AOF {
public:
    /**
     * @brief 构造函数
     * @param store 存储引擎
     * @param config 配置
     */
    AOF(Store* store, const Config& config);
    ~AOF();

    /**
     * @brief 启动 AOF
     * @return 是否成功
     */
    bool start();

    /**
     * @brief 停止 AOF
     */
    void stop();

    /**
     * @brief 追加命令到 AOF 缓冲区
     * @param command 命令字符串
     * @return 是否成功
     */
    bool append(const std::string& command);

    /**
     * @brief 同步刷新 AOF 缓冲区到磁盘
     * @return 是否成功
     */
    bool flush();

    /**
     * @brief 重写 AOF 文件（BGREWRITEAOF）
     * @return 是否成功
     */
    bool rewrite();

    /**
     * @brief 加载 AOF 文件
     * @return 加载的键值对数量
     */
    int64_t load();

    /**
     * @brief 获取 AOF 文件大小
     */
    size_t getFileSize() const;

    /**
     * @brief 获取 AOF 缓冲区大小
     */
    size_t getBufferSize() const { return buffer_.size(); }

    /**
     * @brief 是否正在重写
     */
    bool isRewriting() const { return rewriting_; }

    /**
     * @brief 获取最后同步时间
     */
    int64_t getLastSyncTime() const { return last_sync_time_; }

private:
    /**
     * @brief AOF 后台同步线程函数
     */
    void syncThreadFunc();

    /**
     * @brief AOF 重写线程函数
     */
    void rewriteThreadFunc();

    /**
     * @brief 执行 fsync
     */
    bool doFsync();

    /**
     * @brief 创建新的 AOF 文件
     */
    bool createNewAofFile(const std::string& temp_file);

    Store* store_;                              // 存储引擎
    Config config_;                             // 配置
    
    std::string aof_filename_;                  // AOF 文件名
    std::ofstream aof_stream_;                  // AOF 文件流
    std::vector<AofBufferEntry> buffer_;        // AOF 缓冲区
    mutable std::mutex buffer_mutex_;            // 缓冲区互斥锁
    
    std::thread sync_thread_;                   // 同步线程
    std::thread rewrite_thread_;                // 重写线程
    std::atomic<bool> running_;                 // 是否正在运行
    std::atomic<bool> rewriting_;               // 是否正在重写
    
    std::condition_variable sync_cv_;           // 同步条件变量
    std::mutex sync_mutex_;                     // 同步互斥锁
    bool sync_pending_ = false;                 // 是否有同步等待
    
    int64_t last_sync_time_;                    // 最后同步时间
    size_t sync_offset_;                        // 同步偏移量
};

} // namespace cache

#endif // CACHE_PERSISTENCE_AOF_H
