#include "storage/lru.h"
#include "../common/utils.h"
#include <iostream>

namespace cache {

LRUCache::LRUCache(size_t capacity) 
    : capacity_(capacity), memory_usage_(0) {
}

bool LRUCache::set(const std::string& key, const std::string& value, uint64_t expire_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    size_t new_size = calculateSize(key, value);
    
    // 检查内存是否充足
    if (capacity_ > 0 && memory_usage_ + new_size > capacity_) {
        // 需要淘汰旧数据
        while (memory_usage_ + new_size > capacity_ && !access_order_.empty()) {
            std::string lru_key = access_order_.back();
            auto it = cache_.find(lru_key);
            if (it != cache_.end()) {
                memory_usage_ -= calculateSize(lru_key, it->second.value);
                cache_.erase(it);
                access_order_.pop_back();
                iter_map_.erase(lru_key);
            }
        }
        
        if (memory_usage_ + new_size > capacity_) {
            return false;  // 仍然内存不足
        }
    }
    
    // 检查是否已存在
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        // 更新值和访问顺序
        memory_usage_ -= calculateSize(key, it->second.value);
        it->second.value = value;
        it->second.expire_time = expire_time;
        moveToFront(key);
    } else {
        // 插入新节点
        cache_[key] = LRUNode(key, value, expire_time);
        access_order_.push_front(key);
        iter_map_[key] = access_order_.begin();
    }
    
    memory_usage_ += new_size;
    return true;
}

bool LRUCache::get(const std::string& key, std::string& value) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return false;  // 未找到
    }
    
    if (isExpired(it->second)) {
        return false;  // 已过期
    }
    
    // 移动到前面（表示最近访问）
    const_cast<LRUCache*>(this)->moveToFront(key);
    
    value = it->second.value;
    return true;
}

bool LRUCache::del(const std::string& key) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return false;  // 未找到
    }
    
    // 从链表中移除
    removeFromList(key);
    
    // 从缓存中移除
    memory_usage_ -= calculateSize(key, it->second.value);
    cache_.erase(it);
    
    return true;
}

bool LRUCache::exists(const std::string& key) {
    std::string value;
    return get(key, value);
}

bool LRUCache::expire(const std::string& key, uint64_t expire_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return false;  // 未找到
    }
    
    it->second.expire_time = expire_time;
    return true;
}

int64_t LRUCache::getExpire(const std::string& key) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return -2;  // 键不存在
    }
    
    if (it->second.expire_time == 0) {
        return -1;  // 永不过期
    }
    
    return it->second.expire_time;
}

void LRUCache::clear() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    cache_.clear();
    access_order_.clear();
    iter_map_.clear();
    memory_usage_ = 0;
}

bool LRUCache::popLeastRecentlyUsed(std::string& key, std::string& value) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (access_order_.empty()) {
        return false;  // 没有可淘汰的键
    }
    
    key = access_order_.back();
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        value = it->second.value;
        memory_usage_ -= calculateSize(key, value);
        cache_.erase(it);
        access_order_.pop_back();
        iter_map_.erase(key);
        return true;
    }
    
    return false;
}

void LRUCache::foreach(std::function<void(const std::string&, const std::string&)> callback) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    for (const auto& key : access_order_) {
        auto it = cache_.find(key);
        if (it != cache_.end() && !isExpired(it->second)) {
            callback(key, it->second.value);
        }
    }
}

void LRUCache::moveToFront(const std::string& key) {
    removeFromList(key);
    access_order_.push_front(key);
    iter_map_[key] = access_order_.begin();
}

void LRUCache::removeFromList(const std::string& key) {
    auto it = iter_map_.find(key);
    if (it != iter_map_.end()) {
        access_order_.erase(it->second);
        iter_map_.erase(it);
    }
}

size_t LRUCache::calculateSize(const std::string& key, const std::string& value) {
    return key.size() + value.size() + sizeof(LRUNode);
}

bool LRUCache::isExpired(const LRUNode& node) const {
    if (node.expire_time == 0) {
        return false;  // 永不过期
    }
    int64_t current_time = Utils::getCurrentTimeMillis();
    return node.expire_time <= static_cast<uint64_t>(current_time);
}

} // namespace cache
