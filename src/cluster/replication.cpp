#include "cluster/replication.h"
#include "../common/utils.h"
#include <iostream>
#include <thread>
#include <chrono>

namespace cache {

Replication::Replication(Store* store, const Config& config)
    : store_(store), config_(config), state_(ReplicationState::MASTER),
      master_port_(0), master_offset_(0), slave_offset_(0), running_(false) {
}

Replication::~Replication() {
    stop();
}

bool Replication::start() {
    running_ = true;
    return true;
}

void Replication::stop() {
    running_ = false;
    
    if (replication_thread_.joinable()) {
        replication_thread_.join();
    }
}

bool Replication::becomeSlave(const std::string& master_address, uint16_t master_port) {
    state_ = ReplicationState::CONNECTING;
    master_address_ = master_address;
    master_port_ = master_port;
    
    // 启动复制线程
    replication_thread_ = std::thread([this]() {
        replicationThreadFunc();
    });
    
    return true;
}

bool Replication::becomeMaster() {
    state_ = ReplicationState::MASTER;
    master_address_.clear();
    master_port_ = 0;
    return true;
}

bool Replication::addSlave(std::shared_ptr<Connection> slave_conn) {
    std::unique_lock<std::mutex> lock(mutex_);
    slave_conns_.push_back(slave_conn);
    return true;
}

bool Replication::removeSlave(std::shared_ptr<Connection> slave_conn) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    for (auto it = slave_conns_.begin(); it != slave_conns_.end(); ++it) {
        if (*it == slave_conn) {
            slave_conns_.erase(it);
            return true;
        }
    }
    
    return false;
}

int Replication::propagate(const std::string& command) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    int count = 0;
    for (auto& slave_conn : slave_conns_) {
        if (slave_conn->getState() == ConnectionState::CONNECTED) {
            slave_conn->send(command);
            count++;
        }
    }
    
    return count;
}

bool Replication::syncToSlave(std::shared_ptr<Connection> slave_conn) {
    // 简化：发送所有数据到从节点
    store_->foreach([&slave_conn](const std::string& key, const std::string& value) {
        std::string command = "SET " + key + " " + value + "\r\n";
        slave_conn->send(command);
    });
    
    return true;
}

bool Replication::handleSlaveSync(std::shared_ptr<Connection> slave_conn) {
    // 处理从节点同步请求
    return syncToSlave(slave_conn);
}

ReplicationOffset Replication::getOffset() const {
    ReplicationOffset offset;
    offset.master_offset = master_offset_;
    offset.slave_offset = slave_offset_;
    return offset;
}

std::vector<std::shared_ptr<Connection>> Replication::getSlaves() const {
    std::shared_lock<std::mutex> lock(mutex_);
    return slave_conns_;
}

void Replication::replicationThreadFunc() {
    if (state_ != ReplicationState::SLAVE && state_ != ReplicationState::CONNECTING) {
        return;
    }
    
    // 连接到主节点
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        std::cerr << "Failed to create socket" << std::endl;
        state_ = ReplicationState::DISCONNECTED;
        return;
    }
    
    struct sockaddr_in master_addr;
    memset(&master_addr, 0, sizeof(master_addr));
    master_addr.sin_family = AF_INET;
    master_addr.sin_port = htons(master_port_);
    
    if (inet_pton(AF_INET, master_address_.c_str(), &master_addr.sin_addr) <= 0) {
        std::cerr << "Invalid master address" << std::endl;
        close(sockfd);
        state_ = ReplicationState::DISCONNECTED;
        return;
    }
    
    if (connect(sockfd, (struct sockaddr*)&master_addr, sizeof(master_addr)) < 0) {
        std::cerr << "Failed to connect to master" << std::endl;
        close(sockfd);
        state_ = ReplicationState::DISCONNECTED;
        return;
    }
    
    // 创建主节点连接
    EventLoop* event_loop = new EventLoop();
    event_loop->create();
    
    master_conn_ = std::make_shared<Connection>(sockfd, event_loop);
    state_ = ReplicationState::CONNECTED;
    
    // 发送同步请求
    sendSyncRequest();
    
    // 接收主节点数据
    receiveMasterData();
    
    // 清理
    delete event_loop;
    state_ = ReplicationState::DISCONNECTED;
}

bool Replication::sendSyncRequest() {
    if (!master_conn_) {
        return false;
    }
    
    std::string sync_cmd = "SYNC\r\n";
    return master_conn_->send(sync_cmd) > 0;
}

bool Replication::receiveMasterData() {
    if (!master_conn_) {
        return false;
    }
    
    // 简化：接收数据并处理
    char buffer[4096];
    while (running_) {
        ssize_t n = master_conn_->read(std::vector<char>(std::begin(buffer), std::end(buffer)));
        if (n <= 0) {
            break;
        }
        
        // 处理接收到的数据
        // 简化：不实际处理
    }
    
    return true;
}

bool Replication::sendHeartbeat() {
    if (!master_conn_) {
        return false;
    }
    
    std::string heartbeat_cmd = "PING\r\n";
    return master_conn_->send(heartbeat_cmd) > 0;
}

} // namespace cache
