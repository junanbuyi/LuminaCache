#ifndef CACHE_CLUSTER_HEARTBEAT_H
#define CACHE_CLUSTER_HEARTBEAT_H

#include "consistent_hash.h"
#include "../network/connection.h"
#include "../common/config.h"

#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <thread>
#include <atomic>
#include <chrono>
#include <functional>
#include <unordered_map>

namespace cache {

/**
 * @brief 节点状态
 */
enum class NodeStatus {
    ALIVE,          // 存活
    SUSPECT,        // 可疑（可能故障）
    DEAD,           // 死亡
    LEFT            // 已离开
};

/**
 * @brief 集群节点信息
 */
struct ClusterNode {
    std::string node_id;                  // 节点ID
    std::string address;                  // 节点地址
    uint16_t port;                        // 节点端口
    NodeStatus status;                    // 节点状态
    int64_t last_heartbeat_time;          // 最后心跳时间
    int64_t join_time;                    // 加入时间
    size_t keys_count;                    // 键数量
    size_t memory_usage;                  // 内存使用量
    
    ClusterNode(const std::string& id, const std::string& addr, uint16_t p)
        : node_id(id), address(addr), port(p), status(NodeStatus::ALIVE),
          last_heartbeat_time(0), join_time(0), keys_count(0), memory_usage(0) {}
};

/**
 * @brief 心跳消息类型
 */
enum class HeartbeatMessageType {
    PING,           // 心跳请求
    PONG,           // 心跳响应
    JOIN,           // 加入集群
    LEAVE,          // 离开集群
    STATUS_UPDATE   // 状态更新
};

/**
 * @brief 心跳消息
 */
struct HeartbeatMessage {
    HeartbeatMessageType type;             // 消息类型
    std::string from_node_id;              // 发送节点ID
    std::string to_node_id;               // 接收节点ID
    int64_t timestamp;                     // 时间戳
    ClusterNode node_info;                 // 节点信息
    
    HeartbeatMessage(HeartbeatMessageType t, const std::string& from, const std::string& to)
        : type(t), from_node_id(from), to_node_id(to), timestamp(0),
          node_info(from, "", 0) {}
};

/**
 * @brief 心跳检测
 * 
 * 故障节点的自动切换和高可用性保证
 */
class Heartbeat {
public:
    /**
     * @brief 构造函数
     * @param config 配置
     * @param consistent_hash 一致性哈希环
     */
    Heartbeat(const Config& config, ConsistentHash* consistent_hash);
    ~Heartbeat();

    /**
     * @brief 启动心跳检测
     * @return 是否成功
     */
    bool start();

    /**
     * @brief 停止心跳检测
     */
    void stop();

    /**
     * @brief 加入集群
     * @param node_id 节点ID
     * @param address 节点地址
     * @param port 节点端口
     * @return 是否成功
     */
    bool joinCluster(const std::string& node_id, const std::string& address, uint16_t port);

    /**
     * @brief 离开集群
     * @param node_id 节点ID
     * @return 是否成功
     */
    bool leaveCluster(const std::string& node_id);

    /**
     * @brief 发送心跳
     * @param target_node_id 目标节点ID
     * @return 是否成功
     */
    bool sendHeartbeat(const std::string& target_node_id);

    /**
     * @brief 处理心跳消息
     * @param message 心跳消息
     * @return 是否成功
     */
    bool handleHeartbeatMessage(const HeartbeatMessage& message);

    /**
     * @brief 检查节点是否存活
     * @param node_id 节点ID
     * @return 是否存活
     */
    bool isNodeAlive(const std::string& node_id);

    /**
     * @brief 获取节点状态
     * @param node_id 节点ID
     * @return 节点状态
     */
    NodeStatus getNodeStatus(const std::string& node_id);

    /**
     * @brief 获取所有节点
     */
    std::vector<ClusterNode> getAllNodes();

    /**
     * @brief 获取存活节点
     */
    std::vector<ClusterNode> getAliveNodes();

    /**
     * @brief 设置节点故障回调
     */
    void setNodeFailureCallback(std::function<void(const std::string&)> callback) {
        node_failure_callback_ = callback;
    }

    /**
     * @brief 设置节点恢复回调
     */
    void setNodeRecoveryCallback(std::function<void(const std::string&)> callback) {
        node_recovery_callback_ = callback;
    }

private:
    /**
     * @brief 心跳线程函数
     */
    void heartbeatThreadFunc();

    /**
     * @brief 故障检测线程函数
     */
    void failureDetectionThreadFunc();

    /**
     * @brief 检测故障节点
     */
    void detectFailedNodes();

    /**
     * @brief 处理节点故障
     * @param node_id 故障节点ID
     */
    void handleNodeFailure(const std::string& node_id);

    /**
     * @brief 处理节点恢复
     * @param node_id 恢复节点ID
     */
    void handleNodeRecovery(const std::string& node_id);

    /**
     * @brief 更新节点心跳时间
     */
    void updateNodeHeartbeatTime(const std::string& node_id);

    Config config_;                             // 配置
    ConsistentHash* consistent_hash_;           // 一致性哈希环
    
    std::unordered_map<std::string, ClusterNode> nodes_;  // 集群节点映射
    mutable std::mutex nodes_mutex_;             // 节点互斥锁
    
    std::thread heartbeat_thread_;              // 心跳线程
    std::thread failure_detection_thread_;       // 故障检测线程
    std::atomic<bool> running_;                 // 是否正在运行
    
    std::function<void(const std::string&)> node_failure_callback_;  // 节点故障回调
    std::function<void(const std::string&)> node_recovery_callback_; // 节点恢复回调
    
    int64_t last_failure_detection_time_;       // 最后故障检测时间
};

} // namespace cache

#endif // CACHE_CLUSTER_HEARTBEAT_H
