#ifndef CACHE_STORAGE_STORE_H
#define CACHE_STORAGE_STORE_H

#include "hash_table.h"
#include "skip_list.h"
#include "min_heap.h"
#include "lru.h"
#include "lfu.h"
#include "memory_pool.h"

#include <string>
#include <vector>
#include <functional>
#include <mutex>
#include <memory>
#include <cstdint>

namespace cache {

/**
 * @brief 值类型
 */
enum class ValueType {
    STRING,     // 字符串
    LIST,       // 列表
    HASH,       // 哈希表
    SET,        // 集合
    ZSET        // 有序集合
};

/**
 * @brief 存储引擎
 * 
 * 存储层的主类，提供统一的键值存储接口
 * 支持多种数据结构：字符串、列表、哈希表、集合、有序集合
 */
class Store {
public:
    /**
     * @brief 构造函数
     * @param max_memory 最大内存限制（字节），0表示不限制
     * @param eviction_policy 内存淘汰策略："noeviction", "lru", "lfu"
     */
    Store(size_t max_memory = 0, const std::string& eviction_policy = "noeviction");
    ~Store();

    // ========== 字符串操作 ==========
    
    /**
     * @brief 设置字符串值
     * @param key 键
     * @param value 值
     * @param expire_time 过期时间（毫秒），0表示不过期
     * @return 是否成功
     */
    bool set(const std::string& key, const std::string& value, uint64_t expire_time = 0);

    /**
     * @brief 获取字符串值
     * @param key 键
     * @param value 输出参数，存储获取到的值
     * @return 是否成功
     */
    bool get(const std::string& key, std::string& value);

    /**
     * @brief 追加字符串值
     */
    bool append(const std::string& key, const std::string& value);

    /**
     * @brief 获取字符串长度
     */
    int64_t strlen(const std::string& key);

    /**
     * @brief 设置多个字符串值
     */
    bool mset(const std::vector<std::pair<std::string, std::string>>& kvs);

    /**
     * @brief 获取多个字符串值
     */
    bool mget(const std::vector<std::string>& keys, std::vector<std::string>& values);

    // ========== 键操作 ==========
    
    /**
     * @brief 删除键
     */
    bool del(const std::string& key);

    /**
     * @brief 检查键是否存在
     */
    bool exists(const std::string& key);

    /**
     * @brief 设置过期时间
     */
    bool expire(const std::string& key, uint64_t expire_time);

    /**
     * @brief 获取过期时间
     */
    int64_t ttl(const std::string& key);

    /**
     * @brief 获取键的类型
     */
    std::string type(const std::string& key);

    /**
     * @brief 获取所有键
     */
    void keys(const std::string& pattern, std::vector<std::string>& result);

    /**
     * @brief 清空所有数据
     */
    bool flushall();

    /**
     * @brief 获取数据库大小
     */
    size_t dbsize();

    // ========== 有序集合操作 ==========
    
    /**
     * @brief 添加有序集合成员
     */
    bool zadd(const std::string& key, const std::string& member, uint64_t score);

    /**
     * @brief 获取有序集合成员分数
     */
    bool zscore(const std::string& key, const std::string& member, uint64_t& score);

    /**
     * @brief 获取有序集合成员排名
     */
    int64_t zrank(const std::string& key, const std::string& member);

    /**
     * @brief 获取有序集合指定范围的成员
     */
    bool zrange(const std::string& key, int64_t start, int64_t stop, 
                std::vector<std::pair<std::string, uint64_t>>& result);

    /**
     * @brief 获取有序集合指定分数范围的成员
     */
    bool zrangebyscore(const std::string& key, uint64_t min, uint64_t max,
                       std::vector<std::pair<std::string, uint64_t>>& result);

    /**
     * @brief 删除有序集合成员
     */
    bool zrem(const std::string& key, const std::string& member);

    /**
     * @brief 获取有序集合大小
     */
    size_t zcard(const std::string& key);

    // ========== TTL 管理 ==========
    
    /**
     * @brief 清理过期键
     * @param current_time 当前时间（毫秒）
     * @return 清理的键数量
     */
    size_t cleanExpiredKeys(uint64_t current_time);

    /**
     * @brief 获取过期键数量
     */
    size_t getExpiredKeyCount();

    // ========== 内存管理 ==========
    
    /**
     * @brief 获取当前内存使用量
     */
    size_t getMemoryUsage();

    /**
     * @brief 获取最大内存限制
     */
    size_t getMaxMemory() const { return max_memory_; }

    /**
     * @brief 设置最大内存限制
     */
    void setMaxMemory(size_t max_memory) { max_memory_ = max_memory; }

    /**
     * @brief 获取内存淘汰策略
     */
    std::string getEvictionPolicy() const { return eviction_policy_; }

    /**
     * @brief 设置内存淘汰策略
     */
    void setEvictionPolicy(const std::string& policy) { eviction_policy_ = policy; }

    /**
     * @brief 执行内存淘汰
     * @param required_size 需要释放的内存大小
     * @return 是否成功释放足够内存
     */
    bool evictMemory(size_t required_size);

    // ========== 遍历操作 ==========
    
    /**
     * @brief 遍历所有键值对
     */
    void foreach(std::function<void(const std::string&, const std::string&)> callback);

    /**
     * @brief 遍历所有过期键
     */
    void foreachExpired(std::function<void(const std::string&, uint64_t)> callback);

private:
    /**
     * @brief 检查内存是否充足
     */
    bool checkMemory(size_t required_size);

    /**
     * @brief 执行 LRU 淘汰
     */
    bool evictLRU(size_t required_size);

    /**
     * @brief 执行 LFU 淘汰
     */
    bool evictLFU(size_t required_size);

    size_t max_memory_;                          // 最大内存限制
    std::string eviction_policy_;                // 内存淘汰策略
    HashTable* hash_table_;                      // 哈希表（主存储）
    SkipList* skip_list_;                        // 跳表（有序集合）
    MinHeap* min_heap_;                          // 小根堆（TTL管理）
    LRUCache* lru_cache_;                        // LRU缓存（淘汰策略）
    LFUCache* lfu_cache_;                        // LFU缓存（淘汰策略）
    mutable std::mutex mutex_;                   // 互斥锁
};

} // namespace cache

#endif // CACHE_STORAGE_STORE_H
