#include "storage/store.h"
#include "../common/utils.h"
#include <iostream>

namespace cache {

Store::Store(size_t max_memory, const std::string& eviction_policy)
    : max_memory_(max_memory), eviction_policy_(eviction_policy), hash_table_(nullptr),
      skip_list_(nullptr), min_heap_(nullptr), lru_cache_(nullptr), lfu_cache_(nullptr) {
    
    // 创建存储组件
    hash_table_ = new HashTable();
    skip_list_ = new SkipList();
    min_heap_ = new MinHeap();
    
    if (eviction_policy_ == "lru") {
        lru_cache_ = new LRUCache(max_memory);
    } else if (eviction_policy_ == "lfu") {
        lfu_cache_ = new LFUCache(max_memory);
    }
}

Store::~Store() {
    if (hash_table_) {
        delete hash_table_;
    }
    if (skip_list_) {
        delete skip_list_;
    }
    if (min_heap_) {
        delete min_heap_;
    }
    if (lru_cache_) {
        delete lru_cache_;
    }
    if (lfu_cache_) {
        delete lfu_cache_;
    }
}

bool Store::set(const std::string& key, const std::string& value, uint64_t expire_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 检查内存是否充足
    if (!checkMemory(key.size() + value.size())) {
        return false;
    }
    
    // 设置键值对
    if (!hash_table_->set(key, value, expire_time)) {
        return false;
    }
    
    // 更新过期时间堆
    if (expire_time > 0) {
        min_heap_->push(key, expire_time);
    }
    
    return true;
}

bool Store::get(const std::string& key, std::string& value) {
    std::shared_lock<std::mutex> lock(mutex_);
    return hash_table_->get(key, value);
}

bool Store::append(const std::string& key, const std::string& value) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    std::string current_value;
    if (hash_table_->get(key, current_value)) {
        current_value += value;
        return hash_table_->set(key, current_value);
    } else {
        return hash_table_->set(key, value);
    }
}

int64_t Store::strlen(const std::string& key) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    std::string value;
    if (hash_table_->get(key, value)) {
        return static_cast<int64_t>(value.size());
    }
    return 0;
}

bool Store::mset(const std::vector<std::pair<std::string, std::string>>& kvs) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    for (const auto& kv : kvs) {
        if (!hash_table_->set(kv.first, kv.second)) {
            return false;
        }
    }
    return true;
}

bool Store::mget(const std::vector<std::string>& keys, std::vector<std::string>& values) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    values.clear();
    for (const auto& key : keys) {
        std::string value;
        if (hash_table_->get(key, value)) {
            values.push_back(value);
        } else {
            values.push_back("");
        }
    }
    return true;
}

bool Store::del(const std::string& key) {
    std::unique_lock<std::mutex> lock(mutex_);
    return hash_table_->del(key);
}

bool Store::exists(const std::string& key) {
    std::shared_lock<std::mutex> lock(mutex_);
    return hash_table_->exists(key);
}

bool Store::expire(const std::string& key, uint64_t expire_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (!hash_table_->expire(key, expire_time)) {
        return false;
    }
    
    if (expire_time > 0) {
        min_heap_->update(key, expire_time);
    } else {
        min_heap_->remove(key);
    }
    
    return true;
}

int64_t Store::ttl(const std::string& key) {
    std::shared_lock<std::mutex> lock(mutex_);
    return hash_table_->getExpire(key);
}

std::string Store::type(const std::string& key) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    // 简化实现：只检查字符串类型
    std::string value;
    if (hash_table_->get(key, value)) {
        return "string";
    }
    return "none";
}

void Store::keys(const std::string& pattern, std::vector<std::string>& result) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    result.clear();
    hash_table_->foreach([&result, &pattern](const std::string& key, const std::string& value) {
        // 简化：不匹配模式，返回所有键
        result.push_back(key);
    });
}

bool Store::flushall() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    hash_table_->clear();
    min_heap_->clear();
    
    return true;
}

size_t Store::dbsize() {
    std::shared_lock<std::mutex> lock(mutex_);
    return hash_table_->size();
}

bool Store::zadd(const std::string& key, const std::string& member, uint64_t score) {
    std::unique_lock<std::mutex> lock(mutex_);
    return skip_list_->set(member, key, score);  // 简化：使用skip_list存储有序集合
}

bool Store::zscore(const std::string& key, const std::string& member, uint64_t& score) {
    std::shared_lock<std::mutex> lock(mutex_);
    std::string value;
    return skip_list_->get(member, value, score);
}

int64_t Store::zrank(const std::string& key, const std::string& member) {
    std::shared_lock<std::mutex> lock(mutex_);
    return skip_list_->rank(member);
}

bool Store::zrange(const std::string& key, int64_t start, int64_t stop,
                     std::vector<std::pair<std::string, uint64_t>>& result) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    result.clear();
    // 简化实现
    return true;
}

bool Store::zrangebyscore(const std::string& key, uint64_t min, uint64_t max,
                            std::vector<std::pair<std::string, uint64_t>>& result) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    result.clear();
    skip_list_->getByScoreRange(min, max, 
        [&result](const std::string& k, const std::string& v, uint64_t s) {
            result.push_back({k, s});
        });
    return true;
}

bool Store::zrem(const std::string& key, const std::string& member) {
    std::unique_lock<std::mutex> lock(mutex_);
    return skip_list_->del(member);
}

size_t Store::zcard(const std::string& key) {
    std::shared_lock<std::mutex> lock(mutex_);
    return skip_list_->size();
}

size_t Store::cleanExpiredKeys(uint64_t current_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    std::vector<std::string> expired_keys;
    min_heap_->getExpiredKeys(current_time, expired_keys);
    
    for (const auto& key : expired_keys) {
        hash_table_->del(key);
    }
    
    return expired_keys.size();
}

size_t Store::getExpiredKeyCount() {
    std::shared_lock<std::mutex> lock(mutex_);
    return min_heap_->size();
}

size_t Store::getMemoryUsage() {
    std::shared_lock<std::mutex> lock(mutex_);
    
    // 简化：返回哈希表大小
    return hash_table_->size() * 100;  // 估算
}

bool Store::checkMemory(size_t required_size) {
    if (max_memory_ == 0) {
        return true;  // 不限制内存
    }
    
    size_t current_usage = getMemoryUsage();
    if (current_usage + required_size <= max_memory_) {
        return true;
    }
    
    // 需要淘汰内存
    return evictMemory(required_size);
}

bool Store::evictMemory(size_t required_size) {
    if (eviction_policy_ == "lru" && lru_cache_) {
        return evictLRU(required_size);
    } else if (eviction_policy_ == "lfu" && lfu_cache_) {
        return evictLFU(required_size);
    }
    
    return false;  // 不淘汰或淘汰失败
}

bool Store::evictLRU(size_t required_size) {
    // 简化实现
    return false;
}

bool Store::evictLFU(size_t required_size) {
    // 简化实现
    return false;
}

void Store::foreach(std::function<void(const std::string&, const std::string&)> callback) {
    std::shared_lock<std::mutex> lock(mutex_);
    hash_table_->foreach(callback);
}

void Store::foreachExpired(std::function<void(const std::string&, uint64_t)> callback) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    // 遍历小根堆中的过期键
    // 简化实现
}

} // namespace cache
