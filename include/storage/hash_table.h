#ifndef CACHE_STORAGE_HASH_TABLE_H
#define CACHE_STORAGE_HASH_TABLE_H

#include <vector>
#include <list>
#include <mutex>
#include <shared_mutex>
#include <functional>
#include <cstdint>

namespace cache {

/**
 * @brief 哈希表节点
 */
struct HashNode {
    std::string key;           // 键
    std::string value;         // 值
    uint64_t expire_time;      // 过期时间（毫秒），0表示不过期
    HashNode* next;            // 下一个节点（拉链法）
    
    HashNode(const std::string& k, const std::string& v, uint64_t expire = 0)
        : key(k), value(v), expire_time(expire), next(nullptr) {}
};

/**
 * @brief 分段哈希表
 * 
 * 使用分段锁减少锁竞争，每个段独立加锁
 */
class HashTable {
public:
    /**
     * @brief 构造函数
     * @param segment_count 分段数量
     * @param initial_capacity 初始容量
     */
    HashTable(size_t segment_count = 16, size_t initial_capacity = 1024);
    ~HashTable();

    /**
     * @brief 插入或更新键值对
     * @param key 键
     * @param value 值
     * @param expire_time 过期时间（毫秒），0表示不过期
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
     * @param key 键
     * @return 是否存在
     */
    bool exists(const std::string& key);

    /**
     * @brief 设置过期时间
     * @param key 键
     * @param expire_time 过期时间（毫秒）
     * @return 是否成功
     */
    bool expire(const std::string& key, uint64_t expire_time);

    /**
     * @brief 获取过期时间
     * @param key 键
     * @return 过期时间（毫秒），-1表示永不过期，-2表示键不存在
     */
    int64_t getExpire(const std::string& key);

    /**
     * @brief 获取键值对数量
     */
    size_t size() const;

    /**
     * @brief 清空哈希表
     */
    void clear();

    /**
     * @brief 遍历所有键值对
     * @param callback 回调函数
     */
    void foreach(std::function<void(const std::string&, const std::string&)> callback);

    /**
     * @brief 获取负载因子
     */
    double loadFactor() const;

    /**
     * @brief 扩容
     * @param new_capacity 新容量
     * @return 是否成功
     */
    bool resize(size_t new_capacity);

private:
    /**
     * @brief 计算哈希值
     */
    size_t hash(const std::string& key) const;

    /**
     * @brief 获取键所在的段索引
     */
    size_t getSegmentIndex(const std::string& key) const;

    /**
     * @brief 获取段对应的互斥锁
     */
    std::shared_mutex& getSegmentMutex(const std::string& key) const;

    /**
     * @brief 检查键是否过期
     */
    bool isExpired(HashNode* node) const;

    size_t segment_count_;                          // 分段数量
    size_t capacity_;                               // 总容量
    std::vector<std::list<HashNode*>> buckets_;      // 桶数组
    mutable std::vector<std::shared_mutex> mutexes_; // 分段互斥锁
    size_t size_;                                   // 元素数量
};

} // namespace cache

#endif // CACHE_STORAGE_HASH_TABLE_H
