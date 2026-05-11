#ifndef CACHE_CLUSTER_REPLICATION_H
#define CACHE_CLUSTER_REPLICATION_H

#include "../storage/store.h"
#include "../network/connection.h"
#include "../common/config.h"

#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <queue>

namespace cache {

/**
 * @brief 复制状态
 */
enum class ReplicationState {
    MASTER,         // 主节点
    SLAVE,          // 从节点
    CONNECTING,     // 正在连接
    CONNECTED,      // 已连接
    DISCONNECTED    // 已断开
};

/**
 * @brief 复制偏移量
 */
struct ReplicationOffset {
    int64_t master_offset;      // 主节点偏移量
    int64_t slave_offset;       // 从节点偏移量
};

/**
 * @brief 主从复制
 * 
 * 异步同步数据
 */
class Replication {
public:
    /**
     * @brief 构造函数
     * @param store 存储引擎
     * @param config 配置
     */
    Replication(Store* store, const Config& config);
    ~Replication();

    /**
     * @brief 启动复制
     * @return 是否成功
     */
    bool start();

    /**
     * @brief 停止复制
     */
    void stop();

    /**
     * @brief 设置为从节点
     * @param master_address 主节点地址
     * @param master_port 主节点端口
     * @return 是否成功
     */
    bool becomeSlave(const std::string& master_address, uint16_t master_port);

    /**
     * @brief 设置为主节点
     * @return 是否成功
     */
    bool becomeMaster();

    /**
     * @brief 添加从节点
     * @param slave_conn 从节点连接
     * @return 是否成功
     */
    bool addSlave(std::shared_ptr<Connection> slave_conn);

    /**
     * @brief 移除从节点
     * @param slave_conn 从节点连接
     * @return 是否成功
     */
    bool removeSlave(std::shared_ptr<Connection> slave_conn);

    /**
     * @brief 传播命令到从节点
     * @param command 命令字符串
     * @return 传播的从节点数量
     */
    int propagate(const std::string& command);

    /**
     * @brief 同步数据到从节点
     * @param slave_conn 从节点连接
     * @return 是否成功
     */
    bool syncToSlave(std::shared_ptr<Connection> slave_conn);

    /**
     * @brief 处理从节点同步请求
     * @param slave_conn 从节点连接
     * @return 是否成功
     */
    bool handleSlaveSync(std::shared_ptr<Connection> slave_conn);

    /**
     * @brief 获取复制状态
     */
    ReplicationState getState() const { return state_; }

    /**
     * @brief 获取主节点地址
     */
    std::string getMasterAddress() const { return master_address_; }

    /**
     * @brief 获取主节点端口
     */
    uint16_t getMasterPort() const { return master_port_; }

    /**
     * @brief 获取从节点列表
     */
    std::vector<std::shared_ptr<Connection>> getSlaves() const;

    /**
     * @brief 获取复制偏移量
     */
    ReplicationOffset getOffset() const;

    /**
     * @brief 是否为主节点
     */
    bool isMaster() const { return state_ == ReplicationState::MASTER; }

    /**
     * @brief 是否为从节点
     */
    bool isSlave() const { return state_ == ReplicationState::SLAVE; }

private:
    /**
     * @brief 复制线程函数（从节点）
     */
    void replicationThreadFunc();

    /**
     * @brief 发送同步请求到主节点
     */
    bool sendSyncRequest();

    /**
     * @brief 接收主节点数据
     */
    bool receiveMasterData();

    /**
     * @brief 发送心跳到主节点
     */
    bool sendHeartbeat();

    Store* store_;                              // 存储引擎
    Config config_;                             // 配置
    
    ReplicationState state_;                     // 复制状态
    std::string master_address_;                // 主节点地址
    uint16_t master_port_;                      // 主节点端口
    
    std::shared_ptr<Connection> master_conn_;    // 主节点连接（从节点使用）
    std::vector<std::shared_ptr<Connection>> slave_conns_; // 从节点连接（主节点使用）
    
    std::thread replication_thread_;             // 复制线程
    std::atomic<bool> running_;                 // 是否正在运行
    
    int64_t master_offset_;                     // 主节点偏移量
    int64_t slave_offset_;                      // 从节点偏移量
    
    mutable std::mutex mutex_;                  // 互斥锁
    std::condition_variable sync_cv_;           // 同步条件变量
};

} // namespace cache

#endif // CACHE_CLUSTER_REPLICATION_H
