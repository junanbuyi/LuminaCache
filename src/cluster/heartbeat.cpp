#include "cluster/heartbeat.h"
#include "../common/utils.h"
#include <iostream>
#include <thread>
#include <chrono>

namespace cache {

Heartbeat::Heartbeat(const Config& config, ConsistentHash* consistent_hash)
    : config_(config), consistent_hash_(consistent_hash), running_(false),
      last_failure_detection_time_(0) {
}

Heartbeat::~Heartbeat() {
    stop();
}

bool Heartbeat::start() {
    running_ = true;
    
    // 启动心跳线程
    heartbeat_thread_ = std::thread([this]() {
        heartbeatThreadFunc();
    });
    
    // 启动故障检测线程
    failure_detection_thread_ = std::thread([this]() {
        failureDetectionThreadFunc();
    });
    
    return true;
}

void Heartbeat::stop() {
    running_ = false;
    
    if (heartbeat_thread_.joinable()) {
        heartbeat_thread_.join();
    }
    
    if (failure_detection_thread_.joinable()) {
        failure_detection_thread_.join();
    }
}

bool Heartbeat::joinCluster(const std::string& node_id, const std::string& address, uint16_t port) {
    std::unique_lock<std::mutex> lock(nodes_mutex_);
    
    // 检查节点是否已存在
    if (nodes_.find(node_id) != nodes_.end()) {
        return false;  // 节点已存在
    }
    
    // 创建集群节点
    ClusterNode node(node_id, address, port);
    node.join_time = Utils::getCurrentTimeMillis();
    node.last_heartbeat_time = node.join_time;
    
    nodes_[node_id] = node;
    
    // 添加到一致性哈希环
    if (consistent_hash_) {
        consistent_hash_->addNode(node_id, address, port);
    }
    
    std::cout << "Node joined cluster: " << node_id << " (" << address << ":" << port << ")" << std::endl;
    
    return true;
}

bool Heartbeat::leaveCluster(const std::string& node_id) {
    std::unique_lock<std::mutex> lock(nodes_mutex_);
    
    // 检查节点是否存在
    if (nodes_.find(node_id) == nodes_.end()) {
        return false;  // 节点不存在
    }
    
    // 从集群中移除
    nodes_.erase(node_id);
    
    // 从一致性哈希环移除
    if (consistent_hash_) {
        consistent_hash_->removeNode(node_id);
    }
    
    std::cout << "Node left cluster: " << node_id << std::endl;
    
    return true;
}

bool Heartbeat::sendHeartbeat(const std::string& target_node_id) {
    std::shared_lock<std::mutex> lock(nodes_mutex_);
    
    // 检查目标节点是否存在
    if (nodes_.find(target_node_id) == nodes_.end()) {
        return false;  // 目标节点不存在
    }
    
    // 发送心跳消息（简化：只打印日志）
    std::cout << "Sending heartbeat to node: " << target_node_id << std::endl;
    
    return true;
}

bool Heartbeat::handleHeartbeatMessage(const HeartbeatMessage& message) {
    std::unique_lock<std::mutex> lock(nodes_mutex_);
    
    // 更新节点心跳时间
    auto it = nodes_.find(message.from_node_id);
    if (it != nodes_.end()) {
        it->second.last_heartbeat_time = Utils::getCurrentTimeMillis();
        
        // 如果节点之前是故障状态，现在恢复
        if (it->second.status == NodeStatus::SUSPECT || it->second.status == NodeStatus::DEAD) {
            it->second.status = NodeStatus::ALIVE;
            
            // 调用恢复回调
            if (node_recovery_callback_) {
                node_recovery_callback_(message.from_node_id);
            }
        }
    }
    
    return true;
}

bool Heartbeat::isNodeAlive(const std::string& node_id) {
    std::shared_lock<std::mutex> lock(nodes_mutex_);
    
    auto it = nodes_.find(node_id);
    if (it == nodes_.end()) {
        return false;  // 节点不存在
    }
    
    return it->second.status == NodeStatus::ALIVE;
}

NodeStatus Heartbeat::getNodeStatus(const std::string& node_id) {
    std::shared_lock<std::mutex> lock(nodes_mutex_);
    
    auto it = nodes_.find(node_id);
    if (it == nodes_.end()) {
        return NodeStatus::LEFT;  // 节点不存在或已离开
    }
    
    return it->second.status;
}

std::vector<ClusterNode> Heartbeat::getAllNodes() {
    std::shared_lock<std::mutex> lock(nodes_mutex_);
    
    std::vector<ClusterNode> result;
    for (const auto& pair : nodes_) {
        result.push_back(pair.second);
    }
    
    return result;
}

std::vector<ClusterNode> Heartbeat::getAliveNodes() {
    std::shared_lock<std::mutex> lock(nodes_mutex_);
    
    std::vector<ClusterNode> result;
    for (const auto& pair : nodes_) {
        if (pair.second.status == NodeStatus::ALIVE) {
            result.push_back(pair.second);
        }
    }
    
    return result;
}

void Heartbeat::heartbeatThreadFunc() {
    while (running_) {
        // 向所有节点发送心跳
        std::shared_lock<std::mutex> lock(nodes_mutex_);
        for (auto& pair : nodes_) {
            sendHeartbeat(pair.first);
        }
        lock.unlock();
        
        // 等待一段时间
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

void Heartbeat::failureDetectionThreadFunc() {
    while (running_) {
        int64_t current_time = Utils::getCurrentTimeMillis();
        
        // 检查是否需要执行故障检测
        if (current_time - last_failure_detection_time_ >= config_.getClusterNodeTimeout()) {
            detectFailedNodes();
            last_failure_detection_time_ = current_time;
        }
        
        // 等待一段时间
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void Heartbeat::detectFailedNodes() {
    int64_t current_time = Utils::getCurrentTimeMillis();
    int64_t timeout = config_.getClusterNodeTimeout();
    
    std::vector<std::string> failed_nodes;
    std::vector<std::string> recovered_nodes;
    
    {
        std::shared_lock<std::mutex> lock(nodes_mutex_);
        
        for (auto& pair : nodes_) {
            int64_t time_since_last_heartbeat = current_time - pair.second.last_heartbeat_time;
            
            if (time_since_last_heartbeat > timeout) {
                // 节点可能故障
                if (pair.second.status == NodeStatus::ALIVE) {
                    pair.second.status = NodeStatus::SUSPECT;
                    failed_nodes.push_back(pair.first);
                } else if (pair.second.status == NodeStatus::SUSPECT) {
                    pair.second.status = NodeStatus::DEAD;
                    failed_nodes.push_back(pair.first);
                }
            } else {
                // 节点正常
                if (pair.second.status != NodeStatus::ALIVE) {
                    pair.second.status = NodeStatus::ALIVE;
                    recovered_nodes.push_back(pair.first);
                }
            }
        }
    }
    
    // 处理故障节点
    for (const auto& node_id : failed_nodes) {
        handleNodeFailure(node_id);
    }
    
    // 处理恢复节点
    for (const auto& node_id : recovered_nodes) {
        handleNodeRecovery(node_id);
    }
}

void Heartbeat::handleNodeFailure(const std::string& node_id) {
    std::cout << "Node failed: " << node_id << std::endl;
    
    // 调用故障回调
    if (node_failure_callback_) {
        node_failure_callback_(node_id);
    }
}

void Heartbeat::handleNodeRecovery(const std::string& node_id) {
    std::cout << "Node recovered: " << node_id << std::endl;
    
    // 调用恢复回调
    if (node_recovery_callback_) {
        node_recovery_callback_(node_id);
    }
}

void Heartbeat::updateNodeHeartbeatTime(const std::string& node_id) {
    std::unique_lock<std::mutex> lock(nodes_mutex_);
    
    auto it = nodes_.find(node_id);
    if (it != nodes_.end()) {
        it->second.last_heartbeat_time = Utils::getCurrentTimeMillis();
    }
}

} // namespace cache
