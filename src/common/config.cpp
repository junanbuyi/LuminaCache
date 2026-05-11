#include "common/config.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

namespace cache {

Config::Config() {
    // 使用默认配置
}

bool Config::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open config file: " << filename << std::endl;
        return false;
    }
    
    std::string line;
    int line_num = 0;
    while (std::getline(file, line)) {
        line_num++;
        if (!parseLine(line)) {
            std::cerr << "Failed to parse config line " << line_num << ": " << line << std::endl;
        }
    }
    
    file.close();
    return true;
}

bool Config::loadFromArgs(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-p" || arg == "--port") {
            if (i + 1 < argc) {
                port_ = static_cast<uint16_t>(std::stoi(argv[++i]));
            }
        } else if (arg == "-c" || arg == "--config") {
            if (i + 1 < argc) {
                loadFromFile(argv[++i]);
            }
        } else if (arg == "-m" || arg == "--maxmemory") {
            if (i + 1 < argc) {
                max_memory_ = static_cast<size_t>(std::stoull(argv[++i]));
            }
        }
    }
    return true;
}

bool Config::parseLine(const std::string& line) {
    std::string trimmed = line;
    // 去除首尾空白
    trimmed.erase(0, trimmed.find_first_not_of(" \t\r\n"));
    trimmed.erase(trimmed.find_last_not_of(" \t\r\n") + 1);
    
    // 跳过空行和注释
    if (trimmed.empty() || trimmed[0] == '#') {
        return true;
    }
    
    // 查找等号
    size_t pos = trimmed.find('=');
    if (pos == std::string::npos) {
        return false;
    }
    
    std::string key = trimmed.substr(0, pos);
    std::string value = trimmed.substr(pos + 1);
    
    // 去除键值首尾空白
    key.erase(0, key.find_first_not_of(" \t"));
    key.erase(key.find_last_not_of(" \t") + 1);
    value.erase(0, value.find_first_not_of(" \t"));
    value.erase(value.find_last_not_of(" \t") + 1);
    
    return setValue(key, value);
}

bool Config::setValue(const std::string& key, const std::string& value) {
    if (key == "port") {
        port_ = static_cast<uint16_t>(std::stoi(value));
    } else if (key == "maxclients") {
        max_clients_ = std::stoi(value);
    } else if (key == "timeout") {
        timeout_ = std::stoi(value);
    } else if (key == "databases") {
        database_count_ = std::stoi(value);
    } else if (key == "maxmemory") {
        max_memory_ = static_cast<size_t>(std::stoull(value));
    } else if (key == "maxmemory-policy") {
        eviction_policy_ = value;
    } else if (key == "appendonly") {
        aof_enabled_ = (value == "yes");
    } else if (key == "appendfilename") {
        aof_filename_ = value;
    } else if (key == "appendfsync") {
        if (value == "always") aof_fsync_policy_ = 0;
        else if (value == "everysec") aof_fsync_policy_ = 1;
        else if (value == "no") aof_fsync_policy_ = 2;
    } else if (key == "dbfilename") {
        rdb_filename_ = value;
    } else if (key == "save") {
        rdb_enabled_ = true;
    } else if (key == "cluster-enabled") {
        cluster_enabled_ = value;
    } else {
        // 未知配置项，忽略
        return false;
    }
    return true;
}

} // namespace cache
