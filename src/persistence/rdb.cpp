#include "persistence/rdb.h"
#include "../common/utils.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cstring>

namespace cache {

RDB::RDB(Store* store, const Config& config)
    : store_(store), config_(config), rdb_filename_(config.getRdbFilename()),
      running_(false), saving_(false), last_save_time_(0), save_progress_(0) {
}

RDB::~RDB() {
    stop();
}

bool RDB::start() {
    running_ = true;
    return true;
}

void RDB::stop() {
    running_ = false;
    
    if (save_thread_.joinable()) {
        save_thread_.join();
    }
}

bool RDB::save() {
    if (saving_) {
        return false;  // 正在保存
    }
    
    saving_ = true;
    
    // 启动后台保存线程
    save_thread_ = std::thread([this]() {
        saveThreadFunc();
    });
    
    return true;
}

bool RDB::saveSync() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    std::ofstream file(rdb_filename_, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open RDB file for writing: " << rdb_filename_ << std::endl;
        return false;
    }
    
    // 写入文件头
    if (!writeHeader(file)) {
        file.close();
        return false;
    }
    
    // 写入数据库
    if (!writeDatabase(file, 0)) {
        file.close();
        return false;
    }
    
    // 写入文件尾
    int64_t checksum = 0;  // 简化：校验和
    if (!writeFooter(file, checksum)) {
        file.close();
        return false;
    }
    
    file.close();
    last_save_time_ = Utils::getCurrentTimeSeconds();
    save_progress_ = 100;
    
    return true;
}

int64_t RDB::load() {
    std::ifstream file(rdb_filename_, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open RDB file: " << rdb_filename_ << std::endl;
        return 0;
    }
    
    // 读取文件头
    if (!readHeader(file)) {
        file.close();
        return 0;
    }
    
    // 读取数据库
    int db_index = 0;
    if (!readDatabase(file, db_index)) {
        file.close();
        return 0;
    }
    
    // 读取文件尾
    int64_t checksum = 0;
    if (!readFooter(file, checksum)) {
        file.close();
        return 0;
    }
    
    file.close();
    return 0;  // 简化：返回加载的键值对数量
}

size_t RDB::getFileSize() const {
    // 简化实现
    return 0;
}

void RDB::saveThreadFunc() {
    saveSync();
    saving_ = false;
}

bool RDB::writeHeader(std::ofstream& file) {
    // RDB文件头: "REDIS0011\n"
    const char* header = "REDIS0011\n";
    file.write(header, strlen(header));
    return file.good();
}

bool RDB::writeDatabase(std::ofstream& file, int db_index) {
    // 遍历存储，写入所有键值对
    store_->foreach([&file](const std::string& key, const std::string& value) {
        // 简化：只写入键和值，不写入过期时间
        uint64_t expire_time = 0;
        if (!writeKeyValue(file, key, value, expire_time)) {
            return;
        }
    });
    return true;
}

bool RDB::writeKeyValue(std::ofstream& file, const std::string& key, const std::string& value, uint64_t expire_time) {
    // 简化：写入键和值的长度和内容
    uint32_t key_len = static_cast<uint32_t>(key.size());
    uint32_t value_len = static_cast<uint32_t>(value.size());
    
    file.write(reinterpret_cast<const char*>(&key_len), sizeof(key_len));
    file.write(key.c_str(), key.size());
    file.write(reinterpret_cast<const char*>(&value_len), sizeof(value_len));
    file.write(value.c_str(), value.size());
    
    return file.good();
}

bool RDB::writeFooter(std::ofstream& file, int64_t checksum) {
    // 写入校验和
    file.write(reinterpret_cast<const char*>(&checksum), sizeof(checksum));
    return file.good();
}

bool RDB::readHeader(std::ifstream& file) {
    char header[10];
    file.read(header, 9);
    header[9] = '\0';
    
    if (strcmp(header, "REDIS0011") != 0) {
        std::cerr << "Invalid RDB header" << std::endl;
        return false;
    }
    
    // 读取换行符
    char newline;
    file.read(&newline, 1);
    
    return true;
}

bool RDB::readDatabase(std::ifstream& file, int db_index) {
    // 简化：读取所有键值对
    while (file.peek() != EOF) {
        std::string key, value;
        uint64_t expire_time;
        
        if (!readKeyValue(file, key, value, expire_time)) {
            break;
        }
        
        // 存储键值对
        store_->set(key, value, expire_time);
    }
    
    return true;
}

bool RDB::readKeyValue(std::ifstream& file, std::string& key, std::string& value, uint64_t& expire_time) {
    // 简化：读取键和值
    uint32_t key_len, value_len;
    
    if (!file.read(reinterpret_cast<char*>(&key_len), sizeof(key_len))) {
        return false;
    }
    
    key.resize(key_len);
    if (!file.read(&key[0], key_len)) {
        return false;
    }
    
    if (!file.read(reinterpret_cast<char*>(&value_len), sizeof(value_len))) {
        return false;
    }
    
    value.resize(value_len);
    if (!file.read(&value[0], value_len)) {
        return false;
    }
    
    expire_time = 0;  // 简化：不读取过期时间
    return true;
}

bool RDB::readFooter(std::ifstream& file, int64_t& checksum) {
    // 读取校验和
    return file.read(reinterpret_cast<char*>(&checksum), sizeof(checksum)).good();
}

int64_t RDB::calculateChecksum(const std::string& data) {
    // 简化：返回0
    return 0;
}

} // namespace cache
