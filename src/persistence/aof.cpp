#include "persistence/aof.h"
#include "../common/utils.h"
#include <iostream>
#include <thread>
#include <chrono>

namespace cache {

AOF::AOF(Store* store, const Config& config)
    : store_(store), config_(config), aof_filename_(config.getAofFilename()),
      running_(false), rewriting_(false), last_sync_time_(0), sync_offset_(0) {
}

AOF::~AOF() {
    stop();
}

bool AOF::start() {
    running_ = true;
    
    // 启动同步线程
    sync_thread_ = std::thread([this]() {
        while (running_) {
            std::unique_lock<std::mutex> lock(sync_mutex_);
            sync_cv_.wait_for(lock, std::chrono::seconds(1));
            
            if (!running_) break;
            
            // 执行fsync
            doFsync();
        }
    });
    
    return true;
}

void AOF::stop() {
    running_ = false;
    
    if (sync_thread_.joinable()) {
        sync_cv_.notify_all();
        sync_thread_.join();
    }
    
    if (rewrite_thread_.joinable()) {
        rewrite_thread_.join();
    }
    
    if (aof_stream_.is_open()) {
        aof_stream_.close();
    }
}

bool AOF::append(const std::string& command) {
    std::unique_lock<std::mutex> lock(buffer_mutex_);
    
    AofBufferEntry entry;
    entry.command = command;
    entry.timestamp = Utils::getCurrentTimeMillis();
    
    buffer_.push_back(entry);
    
    // 如果是always策略，立即同步
    if (config_.getAofFsyncPolicy() == 0) {
        lock.unlock();
        doFsync();
    }
    
    return true;
}

bool AOF::flush() {
    return doFsync();
}

bool AOF::rewrite() {
    if (rewriting_) {
        return false;  // 正在重写
    }
    
    rewriting_ = true;
    
    // 启动重写线程
    rewrite_thread_ = std::thread([this]() {
        rewriteThreadFunc();
    });
    
    return true;
}

int64_t AOF::load() {
    std::ifstream file(aof_filename_);
    if (!file.is_open()) {
        std::cerr << "Failed to open AOF file: " << aof_filename_ << std::endl;
        return 0;
    }
    
    int64_t count = 0;
    std::string line;
    
    while (std::getline(file, line)) {
        // 简化：解析并执行命令
        count++;
    }
    
    file.close();
    return count;
}

size_t AOF::getFileSize() const {
    // 简化实现
    return 0;
}

bool AOF::doFsync() {
    std::unique_lock<std::mutex> lock(buffer_mutex_);
    
    if (buffer_.empty()) {
        return true;
    }
    
    // 打开AOF文件
    if (!aof_stream_.is_open()) {
        aof_stream_.open(aof_filename_, std::ios::app);
        if (!aof_stream_.is_open()) {
            std::cerr << "Failed to open AOF file for writing" << std::endl;
            return false;
        }
    }
    
    // 写入缓冲区中的命令
    for (const auto& entry : buffer_) {
        aof_stream_ << entry.command << std::endl;
    }
    
    buffer_.clear();
    aof_stream_.flush();
    
    last_sync_time_ = Utils::getCurrentTimeMillis();
    return true;
}

void AOF::syncThreadFunc() {
    while (running_) {
        std::unique_lock<std::mutex> lock(sync_mutex_);
        
        if (config_.getAofFsyncPolicy() == 1) {
            // everysec策略
            sync_cv_.wait_for(lock, std::chrono::seconds(1));
        } else {
            sync_cv_.wait(lock);
        }
        
        if (!running_) break;
        
        lock.unlock();
        doFsync();
    }
}

void AOF::rewriteThreadFunc() {
    // 创建临时文件
    std::string temp_file = aof_filename_ + ".tmp";
    
    if (!createNewAofFile(temp_file)) {
        std::cerr << "Failed to create new AOF file" << std::endl;
        rewriting_ = false;
        return;
    }
    
    // 用临时文件替换原文件
    if (rename(temp_file.c_str(), aof_filename_.c_str()) != 0) {
        std::cerr << "Failed to rename AOF file" << std::endl;
        rewriting_ = false;
        return;
    }
    
    rewriting_ = false;
}

bool AOF::createNewAofFile(const std::string& temp_file) {
    std::ofstream file(temp_file);
    if (!file.is_open()) {
        return false;
    }
    
    // 遍历存储，写入所有键值对
    store_->foreach([&file](const std::string& key, const std::string& value) {
        file << "SET " << key << " " << value << std::endl;
    });
    
    file.close();
    return true;
}

} // namespace cache
