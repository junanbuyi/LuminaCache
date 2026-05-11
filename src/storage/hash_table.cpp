#include "storage/hash_table.h"
#include "../common/utils.h"
#include <iostream>
#include <cmath>

namespace cache {

HashTable::HashTable(size_t segment_count, size_t initial_capacity) 
    : segment_count_(segment_count), capacity_(initial_capacity), size_(0) {
    // 初始化桶数组
    buckets_.resize(segment_count_);
    for (auto& bucket : buckets_) {
        bucket.resize((initial_capacity + segment_count - 1) / segment_count);
    }
    
    // 初始化互斥锁
    mutexes_.resize(segment_count_);
}

HashTable::~HashTable() {
    clear();
}

bool HashTable::set(const std::string& key, const std::string& value, uint64_t expire_time) {
    size_t segment_index = getSegmentIndex(key);
    std::unique_lock<std::shared_mutex> lock(mutexes_[segment_index]);
    
    size_t bucket_index = hash(key) % buckets_[segment_index].size();
    auto& bucket = buckets_[segment_index][bucket_index];
    
    // 查找是否已存在
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if ((*it)->key == key) {
            // 更新值
            delete *it;
            *it = new HashNode(key, value, expire_time);
            return true;
        }
    }
    
    // 插入新节点
    bucket.push_back(new HashNode(key, value, expire_time));
    size_++;
    
    // 检查是否需要扩容
    if (loadFactor() > 0.75) {
        lock.unlock();
        resize(capacity_ * 2);
    }
    
    return true;
}

bool HashTable::get(const std::string& key, std::string& value) {
    size_t segment_index = getSegmentIndex(key);
    std::shared_lock<std::shared_mutex> lock(mutexes_[segment_index]);
    
    size_t bucket_index = hash(key) % buckets_[segment_index].size();
    auto& bucket = buckets_[segment_index][bucket_index];
    
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if ((*it)->key == key) {
            if (isExpired(*it)) {
                return false;  // 已过期
            }
            value = (*it)->value;
            return true;
        }
    }
    
    return false;  // 未找到
}

bool HashTable::del(const std::string& key) {
    size_t segment_index = getSegmentIndex(key);
    std::unique_lock<std::shared_mutex> lock(mutexes_[segment_index]);
    
    size_t bucket_index = hash(key) % buckets_[segment_index].size();
    auto& bucket = buckets_[segment_index][bucket_index];
    
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if ((*it)->key == key) {
            delete *it;
            bucket.erase(it);
            size_--;
            return true;
        }
    }
    
    return false;
}

bool HashTable::exists(const std::string& key) {
    std::string value;
    return get(key, value);
}

bool HashTable::expire(const std::string& key, uint64_t expire_time) {
    size_t segment_index = getSegmentIndex(key);
    std::unique_lock<std::shared_mutex> lock(mutexes_[segment_index]);
    
    size_t bucket_index = hash(key) % buckets_[segment_index].size();
    auto& bucket = buckets_[segment_index][bucket_index];
    
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if ((*it)->key == key) {
            (*it)->expire_time = expire_time;
            return true;
        }
    }
    
    return false;
}

int64_t HashTable::getExpire(const std::string& key) {
    size_t segment_index = getSegmentIndex(key);
    std::shared_lock<std::shared_mutex> lock(mutexes_[segment_index]);
    
    size_t bucket_index = hash(key) % buckets_[segment_index].size();
    auto& bucket = buckets_[segment_index][bucket_index];
    
    for (auto it = bucket.begin(); it != bucket.end(); ++it) {
        if ((*it)->key == key) {
            if ((*it)->expire_time == 0) {
                return -1;  // 永不过期
            }
            return (*it)->expire_time;
        }
    }
    
    return -2;  // 键不存在
}

size_t HashTable::size() const {
    return size_;
}

void HashTable::clear() {
    for (size_t i = 0; i < segment_count_; i++) {
        std::unique_lock<std::shared_mutex> lock(mutexes_[i]);
        for (auto& bucket : buckets_[i]) {
            for (auto node : bucket) {
                delete node;
            }
            bucket.clear();
        }
    }
    size_ = 0;
}

void HashTable::foreach(std::function<void(const std::string&, const std::string&)> callback) {
    for (size_t i = 0; i < segment_count_; i++) {
        std::shared_lock<std::shared_mutex> lock(mutexes_[i]);
        for (auto& bucket : buckets_[i]) {
            for (auto node : bucket) {
                if (!isExpired(node)) {
                    callback(node->key, node->value);
                }
            }
        }
    }
}

double HashTable::loadFactor() const {
    return static_cast<double>(size_) / capacity_;
}

bool HashTable::resize(size_t new_capacity) {
    // 简化实现：实际应该重新哈希所有元素
    // 这里只更新容量，不实际重新哈希
    capacity_ = new_capacity;
    return true;
}

size_t HashTable::hash(const std::string& key) const {
    return std::hash<std::string>{}(key);
}

size_t HashTable::getSegmentIndex(const std::string& key) const {
    return hash(key) % segment_count_;
}

std::shared_mutex& HashTable::getSegmentMutex(const std::string& key) const {
    return mutexes_[getSegmentIndex(key)];
}

bool HashTable::isExpired(HashNode* node) const {
    if (node->expire_time == 0) {
        return false;  // 永不过期
    }
    int64_t current_time = Utils::getCurrentTimeMillis();
    return node->expire_time <= static_cast<uint64_t>(current_time);
}

} // namespace cache
