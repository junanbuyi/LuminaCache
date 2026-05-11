#include "common/config.h"
#include "common/logger.h"
#include "storage/store.h"
#include "network/tcp_server.h"
#include "persistence/aof.h"
#include "persistence/rdb.h"
#include "cluster/consistent_hash.h"
#include "cluster/replication.h"
#include "cluster/heartbeat.h"

#include <iostream>
#include <memory>
#include <csignal>
#include <cstdlib>

// 全局变量
std::unique_ptr<cache::Store> g_store;
std::unique_ptr<cache::TcpServer> g_server;
std::unique_ptr<cache::AOF> g_aof;
std::unique_ptr<cache::RDB> g_rdb;
std::unique_ptr<cache::ConsistentHash> g_consistent_hash;
std::unique_ptr<cache::Replication> g_replication;
std::unique_ptr<cache::Heartbeat> g_heartbeat;

bool g_running = true;

// 信号处理函数
void signalHandler(int signal) {
    std::cout << "Received signal " << signal << ", shutting down..." << std::endl;
    g_running = false;
    
    if (g_server) {
        g_server->stop();
    }
}

// 打印使用帮助
void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -p, --port <port>           Server port (default: 6379)" << std::endl;
    std::cout << "  -c, --config <file>         Config file path" << std::endl;
    std::cout << "  -m, --maxmemory <bytes>    Max memory limit" << std::endl;
    std::cout << "  -h, --help                  Print this help message" << std::endl;
}

int main(int argc, char* argv[]) {
    // 初始化日志
    cache::Logger::getInstance().init("", cache::LogLevel::INFO);
    
    std::cout << "========================================" << std::endl;
    std::cout << "   Distributed Cache Server v1.0.0" << std::endl;
    std::cout << "========================================" << std::endl;
    
    // 解析命令行参数
    cache::Config config;
    if (!config.loadFromArgs(argc, argv)) {
        std::cerr << "Failed to parse command line arguments" << std::endl;
        return 1;
    }
    
    // 加载配置文件
    // config.loadFromFile("config/redis.conf");
    
    std::cout << "Starting server on port " << config.getPort() << std::endl;
    std::cout << "Max memory: " << config.getMaxMemory() << " bytes" << std::endl;
    std::cout << "Eviction policy: " << config.getEvictionPolicy() << std::endl;
    
    // 创建存储引擎
    g_store = std::make_unique<cache::Store>(config.getMaxMemory(), config.getEvictionPolicy());
    if (!g_store) {
        std::cerr << "Failed to create store" << std::endl;
        return 1;
    }
    
    std::cout << "Store created" << std::endl;
    
    // 创建AOF持久化
    if (config.isAofEnabled()) {
        g_aof = std::make_unique<cache::AOF>(g_store.get(), config);
        if (!g_aof->start()) {
            std::cerr << "Failed to start AOF" << std::endl;
        } else {
            std::cout << "AOF started" << std::endl;
        }
    }
    
    // 创建RDB持久化
    if (config.isRdbEnabled()) {
        g_rdb = std::make_unique<cache::RDB>(g_store.get(), config);
        if (!g_rdb->start()) {
            std::cerr << "Failed to start RDB" << std::endl;
        } else {
            std::cout << "RDB started" << std::endl;
        }
        
        // 加载RDB文件
        int64_t rdb_count = g_rdb->load();
        std::cout << "RDB loaded, " << rdb_count << " keys restored" << std::endl;
    }
    
    // 创建一致性哈希
    g_consistent_hash = std::make_unique<cache::ConsistentHash>();
    if (!g_consistent_hash) {
        std::cerr << "Failed to create consistent hash" << std::endl;
    } else {
        std::cout << "Consistent hash created" << std::endl;
    }
    
    // 创建主从复制
    g_replication = std::make_unique<cache::Replication>(g_store.get(), config);
    if (!g_replication->start()) {
        std::cerr << "Failed to start replication" << std::endl;
    } else {
        std::cout << "Replication started" << std::endl;
    }
    
    // 创建心跳检测
    g_heartbeat = std::make_unique<cache::Heartbeat>(config, g_consistent_hash.get());
    if (!g_heartbeat->start()) {
        std::cerr << "Failed to start heartbeat" << std::endl;
    } else {
        std::cout << "Heartbeat started" << std::endl;
    }
    
    // 创建TCP服务器
    g_server = std::make_unique<cache::TcpServer>(config);
    if (!g_server->start()) {
        std::cerr << "Failed to start server" << std::endl;
        return 1;
    }
    
    std::cout << "Server started successfully" << std::endl;
    std::cout << "Listening on port " << config.getPort() << std::endl;
    
    // 注册信号处理
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    
    // 主循环
    while (g_running) {
        // 定期清理过期键
        uint64_t current_time = cache::Utils::getCurrentTimeMillis();
        size_t expired_count = g_store->cleanExpiredKeys(current_time);
        if (expired_count > 0) {
            LOG_INFO("Cleaned " << expired_count << " expired keys");
        }
        
        // 等待一段时间
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    std::cout << "Shutting down..." << std::endl;
    
    // 停止服务器
    if (g_server) {
        g_server->stop();
    }
    
    // 停止心跳
    if (g_heartbeat) {
        g_heartbeat->stop();
    }
    
    // 停止复制
    if (g_replication) {
        g_replication->stop();
    }
    
    // 停止RDB
    if (g_rdb) {
        g_rdb->stop();
    }
    
    // 停止AOF
    if (g_aof) {
        g_aof->stop();
    }
    
    std::cout << "Server stopped" << std::endl;
    
    return 0;
}
