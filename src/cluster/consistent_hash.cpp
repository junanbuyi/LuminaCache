#include "cluster/consistent_hash.h"
#include <iostream>
#include <algorithm>
#include <cstring>

namespace cache {

ConsistentHash::ConsistentHash(int virtual_nodes_per_node)
    : virtual_nodes_per_node_(virtual_nodes_per_node) {
}

bool ConsistentHash::addNode(const std::string& node_id, const std::string& address, uint16_t port) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 检查节点是否已存在
    if (nodes_.find(node_id) != nodes_.end()) {
        return false;  // 节点已存在
    }
    
    // 创建物理节点
    nodes_[node_id] = PhysicalNode(node_id, address, port);
    
    // 创建虚拟节点
    for (int i = 0; i < virtual_nodes_per_node_; i++) {
        std::string virtual_id = createVirtualNodeId(node_id, i);
        uint32_t hash_value = hash(virtual_id);
        
        VirtualNode vnode;
        vnode.node_id = node_id;
        vnode.virtual_id = virtual_id;
        vnode.hash_value = hash_value;
        
        hash_ring_[hash_value] = vnode;
    }
    
    return true;
}

bool ConsistentHash::removeNode(const std::string& node_id) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 检查节点是否存在
    if (nodes_.find(node_id) == nodes_.end()) {
        return false;  // 节点不存在
    }
    
    // 删除虚拟节点
    for (int i = 0; i < virtual_nodes_per_node_; i++) {
        std::string virtual_id = createVirtualNodeId(node_id, i);
        uint32_t hash_value = hash(virtual_id);
        
        hash_ring_.erase(hash_value);
    }
    
    // 删除物理节点
    nodes_.erase(node_id);
    
    return true;
}

std::string ConsistentHash::getNode(const std::string& key) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    if (hash_ring_.empty()) {
        return "";  // 没有节点
    }
    
    uint32_t key_hash = hash(key);
    
    // 在哈希环上查找第一个大于等于key_hash的节点
    auto it = hash_ring_.lower_bound(key_hash);
    
    if (it == hash_ring_.end()) {
        // 回绕到第一个节点
        it = hash_ring_.begin();
    }
    
    return it->second.node_id;
}

std::vector<std::string> ConsistentHash::getNodes(const std::string& key, int replica_count) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    std::vector<std::string> result;
    std::string first_node = getNode(key);
    
    if (first_node.empty()) {
        return result;
    }
    
    result.push_back(first_node);
    
    // 简化：返回后续节点作为备份
    // 实际应该按哈希环顺序查找
    for (int i = 1; i < replica_count; i++) {
        // 这里简化处理
        break;
    }
    
    return result;
}

std::vector<PhysicalNode> ConsistentHash::getAllNodes() {
    std::shared_lock<std::mutex> lock(mutex_);
    
    std::vector<PhysicalNode> result;
    for (const auto& pair : nodes_) {
        result.push_back(pair.second);
    }
    
    return result;
}

void ConsistentHash::clear() {
    std::unique_lock<std::mutex> lock(mutex_);
    hash_ring_.clear();
    nodes_.clear();
}

void ConsistentHash::printRingInfo() {
    std::shared_lock<std::mutex> lock(mutex_);
    
    std::cout << "Consistent Hash Ring Info:" << std::endl;
    std::cout << "  Physical Nodes: " << nodes_.size() << std::endl;
    std::cout << "  Virtual Nodes: " << hash_ring_.size() << std::endl;
    
    for (const auto& pair : hash_ring_) {
        std::cout << "    Hash: " << pair.first << ", Node: " << pair.second.node_id 
                  << ", Virtual: " << pair.second.virtual_id << std::endl;
    }
}

uint32_t ConsistentHash::hash(const std::string& str) {
    // 使用简单的哈希函数
    uint32_t hash = 2166136261u;
    for (char c : str) {
        hash = (hash ^ static_cast<uint32_t>(c)) * 16777619u;
    }
    return hash;
}

std::string ConsistentHash::createVirtualNodeId(const std::string& node_id, int index) {
    return node_id + "#" + std::to_string(index);
}

std::string ConsistentHash::getPhysicalNodeId(const std::string& virtual_id) {
    size_t pos = virtual_id.find('#');
    if (pos != std::string::npos) {
        return virtual_id.substr(0, pos);
    }
    return virtual_id;
}

} // namespace cache
