#ifndef CACHE_PERSISTENCE_RDB_H
#define CACHE_PERSISTENCE_RDB_H

#include "../storage/store.h"
#include "../common/config.h"

#include <string>
#include <fstream>
#include <mutex>
#include <thread>
#include <atomic>

namespace cache {

/**
 * @brief RDB 持久化
 * 
 * 快照方式持久化数据
 */
class RDB {
public:
    /**
     * @brief 构造函数
     * @param store 存储引擎
     * @param config 配置
     */
    RDB(Store* store, const Config& config);
    ~RDB();

    /**
     * @brief 启动 RDB
     * @return 是否成功
     */
    bool start();

    /**
     * @brief 停止 RDB
     */
    void stop();

    /**
     * @brief 保存 RDB 快照（BGSAVE）
     * @return 是否成功
     */
    bool save();

    /**
     * @brief 同步保存 RDB 快照（SAVE）
     * @return 是否成功
     */
    bool saveSync();

    /**
     * @brief 加载 RDB 快照
     * @return 加载的键值对数量
     */
    int64_t load();

    /**
     * @brief 获取 RDB 文件大小
     */
    size_t getFileSize() const;

    /**
     * @brief 获取最后保存时间
     */
    int64_t getLastSaveTime() const { return last_save_time_; }

    /**
     * @brief 是否正在保存
     */
    bool isSaving() const { return saving_; }

    /**
     * @brief 获取保存进度（百分比）
     */
    int getSaveProgress() const { return save_progress_; }

private:
    /**
     * @brief RDB 后台保存线程函数
     */
    void saveThreadFunc();

    /**
     * @brief 写入 RDB 文件头
     */
    bool writeHeader(std::ofstream& file);

    /**
     * @brief 写入数据库信息
     */
    bool writeDatabase(std::ofstream& file, int db_index);

    /**
     * @brief 写入键值对
     */
    bool writeKeyValue(std::ofstream& file, const std::string& key, const std::string& value, uint64_t expire_time);

    /**
     * @brief 写入 RDB 文件尾
     */
    bool writeFooter(std::ofstream& file, int64_t checksum);

    /**
     * @brief 读取 RDB 文件头
     */
    bool readHeader(std::ifstream& file);

    /**
     * @brief 读取数据库信息
     */
    bool readDatabase(std::ifstream& file, int db_index);

    /**
     * @brief 读取键值对
     */
    bool readKeyValue(std::ifstream& file, std::string& key, std::string& value, uint64_t& expire_time);

    /**
     * @brief 读取 RDB 文件尾
     */
    bool readFooter(std::ifstream& file, int64_t& checksum);

    /**
     * @brief 计算校验和
     */
    int64_t calculateChecksum(const std::string& data);

    Store* store_;                              // 存储引擎
    Config config_;                             // 配置
    
    std::string rdb_filename_;                  // RDB 文件名
    std::thread save_thread_;                   // 保存线程
    std::atomic<bool> running_;                 // 是否正在运行
    std::atomic<bool> saving_;                  // 是否正在保存
    int64_t last_save_time_;                    // 最后保存时间
    int save_progress_;                         // 保存进度
    mutable std::mutex mutex_;                  // 互斥锁
};

} // namespace cache

#endif // CACHE_PERSISTENCE_RDB_H
