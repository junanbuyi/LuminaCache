#ifndef CACHE_COMMON_CONFIG_H
#define CACHE_COMMON_CONFIG_H

#include <string>
#include <unordered_map>
#include <cstdint>

namespace cache {

/**
 * @brief 服务器配置类
 * 
 * 从配置文件加载服务器运行参数
 */
class Config {
public:
    Config();
    ~Config() = default;

    /**
     * @brief 从文件加载配置
     * @param filename 配置文件路径
     * @return 是否加载成功
     */
    bool loadFromFile(const std::string& filename);

    /**
     * @brief 从命令行参数加载配置
     * @param argc 参数个数
     * @param argv 参数数组
     * @return 是否加载成功
     */
    bool loadFromArgs(int argc, char* argv[]);

    // Getter 方法
    uint16_t getPort() const { return port_; }
    int getMaxClients() const { return max_clients_; }
    int getTimeout() const { return timeout_; }
    int getDatabaseCount() const { return database_count_; }
    size_t getMaxMemory() const { return max_memory_; }
    const std::string& getEvictionPolicy() const { return eviction_policy_; }
    bool isAofEnabled() const { return aof_enabled_; }
    const std::string& getAofFilename() const { return aof_filename_; }
    int getAofFsyncPolicy() const { return aof_fsync_policy_; }
    bool isRdbEnabled() const { return rdb_enabled_; }
    const std::string& getRdbFilename() const { return rdb_filename_; }
    int getRdbSaveInterval() const { return rdb_save_interval_; }
    int getTtlScanInterval() const { return ttl_scan_interval_; }
    int getWorkerThreads() const { return worker_threads_; }
    const std::string& getClusterEnabled() const { return cluster_enabled_; }
    const std::string& getClusterConfigFile() const { return cluster_config_file_; }
    int getClusterNodeTimeout() const { return cluster_node_timeout_; }

    // Setter 方法
    void setPort(uint16_t port) { port_ = port; }
    void setMaxMemory(size_t max_memory) { max_memory_ = max_memory; }
    void setEvictionPolicy(const std::string& policy) { eviction_policy_ = policy; }

private:
    /**
     * @brief 解析配置行
     * @param line 配置行
     * @return 是否解析成功
     */
    bool parseLine(const std::string& line);

    /**
     * @brief 设置配置项
     * @param key 配置键
     * @param value 配置值
     * @return 是否设置成功
     */
    bool setValue(const std::string& key, const std::string& value);

    // 网络配置
    uint16_t port_ = 6379;           // 监听端口
    int max_clients_ = 10000;        // 最大客户端连接数
    int timeout_ = 0;                // 客户端超时时间(秒)

    // 数据库配置
    int database_count_ = 16;         // 数据库数量

    // 内存配置
    size_t max_memory_ = 0;           // 最大内存限制(字节)，0表示不限制
    std::string eviction_policy_ = "noeviction";  // 内存淘汰策略

    // AOF 配置
    bool aof_enabled_ = false;        // 是否启用 AOF
    std::string aof_filename_ = "appendonly.aof";  // AOF 文件名
    int aof_fsync_policy_ = 0;        // AOF fsync 策略: 0=always, 1=everysec, 2=no

    // RDB 配置
    bool rdb_enabled_ = false;        // 是否启用 RDB
    std::string rdb_filename_ = "dump.rdb";  // RDB 文件名
    int rdb_save_interval_ = 3600;    // RDB 保存间隔(秒)

    // TTL 配置
    int ttl_scan_interval_ = 10;      // TTL 扫描间隔(秒)

    // 线程配置
    int worker_threads_ = 4;          // 工作线程数

    // 集群配置
    std::string cluster_enabled_ = "no";  // 是否启用集群
    std::string cluster_config_file_ = "nodes.conf";  // 集群配置文件
    int cluster_node_timeout_ = 15000;    // 集群节点超时(毫秒)
};

} // namespace cache

#endif // CACHE_COMMON_CONFIG_H
