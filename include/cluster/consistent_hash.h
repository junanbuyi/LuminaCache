#ifndef CACHE_CLUSTER_CONSISTENT_HASH_H
#define CACHE_CLUSTER_CONSISTENT_HASH_H

#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <functional>
#include <cstdint>

namespace cache {

/**
 * @brief 虚拟节点
 */
struct VirtualNode {
    std::string node_id;          // 节点ID
    std::string virtual_id;        // 虚拟节点ID
    uint32_t hash_value;           // 哈希值
    
    bool operator<(const VirtualNode& other) const {
        return hash_value < other.hash_value;
    }
};

/**
 * @brief 物理节点
 */
struct PhysicalNode {
    std::string node_id;          // 节点ID
    std::string address;           // 节点地址
    uint16_t port;                // 节点端口
    bool is_alive;                // 是否存活
    int64_t last_heartbeat;       // 最后心跳时间
    
    PhysicalNode(const std::string& id, const std::string& addr, uint16_t p)
        : node_id(id), address(addr), port(p), is_alive(true), last_heartbeat(0) {}
};

/**
 * @brief 一致性哈希环
 * 
 * 用于数据分区
 */
class ConsistentHash {
public:
    /**
     * @brief 构造函数
     * @param virtual_nodes_per_node 每个物理节点的虚拟节点数量
     */
    ConsistentHash(int virtual_nodes_per_node = 100);
    ~ConsistentHash() = default;

    /**
     * @brief 添加物理节点
     * @param node_id 节点ID
     * @param address 节点地址
     * @param port 节点端口
     * @return 是否成功
     */
    bool addNode(const std::string& node_id, const std::string& address, uint16_t port);

    /**
     * @brief 删除物理节点
     * @param node_id 节点ID
     * @return 是否成功
     */
    bool removeNode(const std::string& node_id);

    /**
     * @brief 获取键应该存储的节点
     * @param key 键
     * @return 节点ID，空字符串表示未找到
     */
    std::string getNode(const std::string& key);

    /**
     * @brief 获取键应该存储的节点（包含备份节点）
     * @param key 键
     * @param replica_count 备份数量
     * @return 节点ID数组
     */
    std::vector<std::string> getNodes(const std::string& key, int replica_count = 1);

    /**
     * @brief 获取所有物理节点
     */
    std::vector<PhysicalNode> getAllNodes();

    /**
     * @brief 获取物理节点数量
     */
    size_t getNodeCount() const { return nodes_.size(); }

    /**
     * @brief 获取虚拟节点数量
     */
    size_t getVirtualNodeCount() const { return hash_ring_.size(); }

    /**
     * @brief 清空哈希环
     */
    void clear();

    /**
     * @brief 打印哈希环信息（调试用）
     */
    void printRingInfo();

private:
    /**
     * @brief 计算哈希值
     */
    uint32_t hash(const std::string& str);

    /**
     * @brief 创建虚拟节点
     */
    std::string createVirtualNodeId(const std::string& node_id, int index);

    /**
     * @brief 获取虚拟节点对应的物理节点ID
     */
    std::string getPhysicalNodeId(const std::string& virtual_id);

    int virtual_nodes_per_node_;                  // 每个物理节点的虚拟节点数量
    std::map<uint32_t, VirtualNode> hash_ring_;   // 哈希环（排序的虚拟节点）
    std::map<std::string, PhysicalNode> nodes_;   // 物理节点映射
    mutable std::mutex mutex_;                    // 互斥锁
};

} // namespace cache

#endif // CACHE_CLUSTER_CONSISTENT_HASH_H
