#ifndef CACHE_STORAGE_MIN_HEAP_H
#define CACHE_STORAGE_MIN_HEAP_H

#include <vector>
#include <mutex>
#include <functional>
#include <cstdint>

namespace cache {

/**
 * @brief 堆节点
 */
struct HeapNode {
    std::string key;           // 键
    uint64_t expire_time;      // 过期时间（毫秒）
    
    HeapNode(const std::string& k, uint64_t t) : key(k), expire_time(t) {}
    
    bool operator<(const HeapNode& other) const {
        return expire_time < other.expire_time;
    }
    
    bool operator>(const HeapNode& other) const {
        return expire_time > other.expire_time;
    }
};

/**
 * @brief 小根堆
 * 
 * 用于管理 TTL，实现过期数据的惰性删除与定期扫描
 */
class MinHeap {
public:
    /**
     * @brief 构造函数
     */
    MinHeap();
    ~MinHeap() = default;

    /**
     * @brief 插入节点
     * @param key 键
     * @param expire_time 过期时间（毫秒）
     */
    void push(const std::string& key, uint64_t expire_time);

    /**
     * @brief 弹出最小节点
     * @param key 输出参数，存储键
     * @param expire_time 输出参数，存储过期时间
     * @return 是否成功
     */
    bool pop(std::string& key, uint64_t& expire_time);

    /**
     * @brief 获取最小节点的过期时间
     * @return 过期时间，0表示堆为空
     */
    uint64_t peek() const;

    /**
     * @brief 删除指定键的节点
     * @param key 键
     * @return 是否成功
     */
    bool remove(const std::string& key);

    /**
     * @brief 更新节点的过期时间
     * @param key 键
     * @param new_expire_time 新的过期时间
     * @return 是否成功
     */
    bool update(const std::string& key, uint64_t new_expire_time);

    /**
     * @brief 获取堆大小
     */
    size_t size() const { return heap_.size(); }

    /**
     * @brief 堆是否为空
     */
    bool empty() const { return heap_.empty(); }

    /**
     * @brief 清空堆
     */
    void clear();

    /**
     * @brief 获取所有过期的键
     * @param current_time 当前时间（毫秒）
     * @param expired_keys 输出参数，存储过期的键
     */
    void getExpiredKeys(uint64_t current_time, std::vector<std::string>& expired_keys);

private:
    /**
     * @brief 上浮操作
     * @param index 节点索引
     */
    void siftUp(size_t index);

    /**
     * @brief 下沉操作
     * @param index 节点索引
     */
    void siftDown(size_t index);

    /**
     * @brief 交换两个节点
     */
    void swap(size_t i, size_t j);

    std::vector<HeapNode> heap_;                    // 堆数组
    std::vector<size_t> key_to_index_;              // 键到索引的映射
    mutable std::mutex mutex_;                       // 互斥锁
};

} // namespace cache

#endif // CACHE_STORAGE_MIN_HEAP_H
