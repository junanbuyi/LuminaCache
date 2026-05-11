#ifndef CACHE_STORAGE_LRU_H
#define CACHE_STORAGE_LRU_H

#include <unordered_map>
#include <list>
#include <mutex>
#include <cstdint>

namespace cache {

/**
 * @brief LRU 节点
 */
struct LRUNode {
    std::string key;           // 键
    std::string value;         // 值
    uint64_t expire_time;      // 过期时间（毫秒）
    
    LRUNode(const std::string& k, const std::string& v, uint64_t t = 0)
        : key(k), value(v), expire_time(t) {}
};

/**
 * @brief LRU 缓存
 * 
 * 最近最少使用淘汰策略
 */
class LRUCache {
public:
    /**
     * @brief 构造函数
     * @param capacity 容量（字节）
     */
    LRUCache(size_t capacity);
    ~LRUCache() = default;

    /**
     * @brief 插入或更新键值对
     * @param key 键
     * @param value 值
     * @param expire_time 过期时间（毫秒）
     * @return 是否成功
     */
    bool set(const std::string& key, const std::string& value, uint64_t expire_time = 0);

    /**
     * @brief 获取值
     * @param key 键
     * @param value 输出参数，存储获取到的值
     * @return 是否成功
     */
    bool get(const std::string& key, std::string& value);

    /**
     * @brief 删除键值对
     * @param key 键
     * @return 是否成功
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
    int64_t getExpire(const std::string& key);

    /**
     * @brief 获取键值对数量
     */
    size_t size() const { return cache_.size(); }

    /**
     * @brief 获取当前占用内存
     */
    size_t memoryUsage() const { return memory_usage_; }

    /**
     * @brief 获取容量
     */
    size_t capacity() const { return capacity_; }

    /**
     * @brief 设置容量
     */
    void setCapacity(size_t capacity) { capacity_ = capacity; }

    /**
     * @brief 清空缓存
     */
    void clear();

    /**
     * @brief 获取并删除最久未使用的键
     * @param key 输出参数，存储被淘汰的键
     * @param value 输出参数，存储被淘汰的值
     * @return 是否成功
     */
    bool popLeastRecentlyUsed(std::string& key, std::string& value);

    /**
     * @brief 遍历所有键值对
     */
    void foreach(std::function<void(const std::string&, const std::string&)> callback);

private:
    /**
     * @brief 移动到链表头部（表示最近使用）
     */
    void moveToFront(const std::string& key);

    /**
     * @brief 从链表中移除节点
     */
    void removeFromList(const std::string& key);

    /**
     * @brief 计算键值对占用的内存大小
     */
    size_t calculateSize(const std::string& key, const std::string& value);

    /**
     * @brief 检查键是否过期
     */
    bool isExpired(const LRUNode& node) const;

    size_t capacity_;                                      // 容量（字节）
    size_t memory_usage_;                                  // 当前内存使用量
    std::list<std::string> access_order_;                  // 访问顺序链表
    std::unordered_map<std::string, LRUNode> cache_;       // 缓存映射
    std::unordered_map<std::string, std::list<std::string>::iterator> iter_map_; // 迭代器映射
    mutable std::mutex mutex_;                             // 互斥锁
};

} // namespace cache

#endif // CACHE_STORAGE_LRU_H
