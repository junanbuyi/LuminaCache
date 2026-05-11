#ifndef CACHE_STORAGE_SKIP_LIST_H
#define CACHE_STORAGE_SKIP_LIST_H

#include <string>
#include <vector>
#include <mutex>
#include <random>
#include <cstdint>

namespace cache {

/**
 * @brief 跳表节点
 */
struct SkipListNode {
    std::string key;                   // 键
    std::string value;                 // 值
    uint64_t score;                    // 分数（用于排序）
    std::vector<SkipListNode*> forward; // 前进指针
    int level;                         // 节点层数
    
    SkipListNode(const std::string& k, const std::string& v, uint64_t s, int l)
        : key(k), value(v), score(s), level(l) {
        forward.resize(l + 1, nullptr);
    }
};

/**
 * @brief 跳表
 * 
 * 支持有序集合操作，平均时间复杂度 O(log n)
 */
class SkipList {
public:
    /**
     * @brief 构造函数
     * @param max_level 最大层数
     * @param probability 节点晋升概率
     */
    SkipList(int max_level = 32, double probability = 0.25);
    ~SkipList();

    /**
     * @brief 插入或更新键值对
     * @param key 键
     * @param value 值
     * @param score 分数
     * @return 是否成功
     */
    bool set(const std::string& key, const std::string& value, uint64_t score);

    /**
     * @brief 获取值
     * @param key 键
     * @param value 输出参数，存储获取到的值
     * @param score 输出参数，存储分数
     * @return 是否成功
     */
    bool get(const std::string& key, std::string& value, uint64_t& score);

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
     * @brief 获取排名（从0开始）
     * @param key 键
     * @return 排名，-1表示不存在
     */
    int64_t rank(const std::string& key);

    /**
     * @brief 根据排名获取键值对
     * @param rank 排名（从0开始）
     * @param key 输出参数，存储键
     * @param value 输出参数，存储值
     * @param score 输出参数，存储分数
     * @return 是否成功
     */
    bool getByRank(int64_t rank, std::string& key, std::string& value, uint64_t& score);

    /**
     * @brief 获取范围内的键值对
     * @param min_score 最小分数
     * @param max_score 最大分数
     * @param callback 回调函数
     */
    void getByScoreRange(uint64_t min_score, uint64_t max_score,
                        std::function<void(const std::string&, const std::string&, uint64_t)> callback);

    /**
     * @brief 获取键值对数量
     */
    size_t size() const { return size_; }

    /**
     * @brief 清空跳表
     */
    void clear();

    /**
     * @brief 遍历所有键值对
     * @param callback 回调函数
     */
    void foreach(std::function<void(const std::string&, const std::string&, uint64_t)> callback);

private:
    /**
     * @brief 随机生成节点层数
     */
    int randomLevel();

    /**
     * @brief 创建节点
     */
    SkipListNode* createNode(const std::string& key, const std::string& value, uint64_t score, int level);

    /**
     * @brief 删除节点
     */
    void deleteNode(SkipListNode* node);

    int max_level_;                      // 最大层数
    double probability_;                 // 节点晋升概率
    SkipListNode* head_;                 // 头节点
    SkipListNode* tail_;                 // 尾节点
    size_t size_;                        // 元素数量
    mutable std::mutex mutex_;           // 互斥锁
    std::mt19937 rng_;                   // 随机数生成器
};

} // namespace cache

#endif // CACHE_STORAGE_SKIP_LIST_H
