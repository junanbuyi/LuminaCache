#include "storage/lfu.h"
#include "../common/utils.h"
#include <iostream>

namespace cache {

LFUCache::LFUCache(size_t capacity) 
    : capacity_(capacity), memory_usage_(0) {
}

bool LFUCache::set(const std::string& key, const std::string& value, uint64_t expire_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    size_t new_size = calculateSize(key, value);
    
    // 检查内存是否充足
    if (capacity_ > 0 && memory_usage_ + new_size > capacity_) {
        // 需要淘汰旧数据
        while (memory_usage_ + new_size > capacity_ && !cache_.empty()) {
            // 找到访问频率最低的键
            std::string lfu_key;
            uint64_t min_freq = UINT64_MAX;
            
            for (const auto& pair : cache_) {
                if (pair.second.frequency < min_freq) {
                    min_freq = pair.second.frequency;
                    lfu_key = pair.first;
                }
            }
            
            if (lfu_key.empty()) break;
            
            auto it = cache_.find(lfu_key);
            if (it != cache_.end()) {
                memory_usage_ -= calculateSize(lfu_key, it->second.value);
                
                // 从频率链表中移除
                auto freq_it = freq_map_.find(it->second.frequency);
                if (freq_it != freq_map_.end()) {
                    freq_it->second.erase(iter_map_[lfu_key]);
                    if (freq_it->second.empty()) {
                        freq_map_.erase(freq_it);
                    }
                }
                iter_map_.erase(lfu_key);
                
                cache_.erase(it);
            }
        }
        
        if (memory_usage_ + new_size > capacity_) {
            return false;  // 仍然内存不足
        }
    }
    
    // 检查是否已存在
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        // 更新值和频率
        memory_usage_ -= calculateSize(key, it->second.value);
        it->second.value = value;
        it->second.expire_time = expire_time;
        updateFrequency(key);
    } else {
        // 插入新节点
        cache_[key] = LFUNode(key, value, expire_time);
        
        // 添加到频率链表
        freq_map_[1].push_front(key);
        iter_map_[key] = freq_map_[1].begin();
    }
    
    memory_usage_ += new_size;
    return true;
}

bool LFUCache::get(const std::string& key, std::string& value) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return false;  // 未找到
    }
    
    if (isExpired(it->second)) {
        return false;  // 已过期
    }
    
    // 更新频率
    const_cast<LFUCache*>(this)->updateFrequency(key);
    
    value = it->second.value;
    return true;
}

bool LFUCache::del(const std::string& key) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return false;  // 未找到
    }
    
    // 从频率链表中移除
    auto freq_it = freq_map_.find(it->second.frequency);
    if (freq_it != freq_map_.end()) {
        freq_it->second.erase(iter_map_[key]);
        if (freq_it->second.empty()) {
            freq_map_.erase(freq_it);
        }
    }
    iter_map_.erase(key);
    
    // 从缓存中移除
    memory_usage_ -= calculateSize(key, it->second.value);
    cache_.erase(it);
    
    return true;
}

bool LFUCache::exists(const std::string& key) {
    std::string value;
    return get(key, value);
}

bool LFUCache::expire(const std::string& key, uint64_t expire_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return false;  // 未找到
    }
    
    it->second.expire_time = expire_time;
    return true;
}

int64_t LFUCache::getExpire(const std::string& key) {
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

void LFUCache::clear() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    cache_.clear();
    freq_map_.clear();
    iter_map_.clear();
    memory_usage_ = 0;
}

bool LFUCache::popLeastFrequentlyUsed(std::string& key, std::string& value) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (cache_.empty()) {
        return false;  // 没有可淘汰的键
    }
    
    // 找到访问频率最低的键
    for (const auto& freq_pair : freq_map_) {
        if (!freq_pair.second.empty()) {
            key = freq_pair.second.front();
            auto it = cache_.find(key);
            if (it != cache_.end()) {
                value = it->second.value;
                memory_usage_ -= calculateSize(key, value);
                
                // 从频率链表中移除
                freq_pair.second.pop_front();
                if (freq_pair.second.empty()) {
                    freq_map_.erase(freq_pair.first);
                }
                iter_map_.erase(key);
                
                cache_.erase(it);
                return true;
            }
        }
    }
    
    return false;
}

void LFUCache::foreach(std::function<void(const std::string&, const std::string&)> callback) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    for (const auto& pair : cache_) {
        if (!isExpired(pair.second)) {
            callback(pair.first, pair.second.value);
        }
    }
}

void LFUCache::updateFrequency(const std::string& key) {
    auto it = cache_.find(key);
    if (it == cache_.end()) return;
    
    uint64_t old_freq = it->second.frequency;
    uint64_t new_freq = old_freq + 1;
    
    // 从旧频率链表中移除
    auto old_freq_it = freq_map_.find(old_freq);
    if (old_freq_it != freq_map_.end()) {
        old_freq_it->second.erase(iter_map_[key]);
        if (old_freq_it->second.empty()) {
            freq_map_.erase(old_freq_it);
        }
    }
    
    // 添加到新频率链表
    freq_map_[new_freq].push_front(key);
    iter_map_[key] = freq_map_[new_freq].begin();
    
    // 更新频率
    it->second.frequency = new_freq;
    it->second.last_access = Utils::getCurrentTimeMillis();
}

size_t LFUCache::calculateSize(const std::string& key, const std::string& value) {
    return key.size() + value.size() + sizeof(LFUNode);
}

bool LFUCache::isExpired(const LFUNode& node) const {
    if (node.expire_time == 0) {
        return false;  // 永不过期
    }
    int64_t current_time = Utils::getCurrentTimeMillis();
    return node.expire_time <= static_cast<uint64_t>(current_time);
}

} // namespace cache
