#include "storage/skip_list.h"
#include <iostream>
#include <cmath>
#include <random>

namespace cache {

SkipList::SkipList(int max_level, double probability) 
    : max_level_(max_level), probability_(probability), size_(0), rng_(std::random_device{}()) {
    head_ = createNode("", "", 0, max_level);
    tail_ = nullptr;
}

SkipList::~SkipList() {
    clear();
    deleteNode(head_);
}

bool SkipList::set(const std::string& key, const std::string& value, uint64_t score) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 查找插入位置
    SkipListNode* update[max_level_ + 1];
    SkipListNode* node = head_;
    
    for (int i = max_level_ - 1; i >= 0; i--) {
        while (node->forward[i] != nullptr && 
               (node->forward[i]->score < score || 
                (node->forward[i]->score == score && node->forward[i]->key < key))) {
            node = node->forward[i];
        }
        update[i] = node;
    }
    
    node = node->forward[0];
    
    // 检查是否已存在
    if (node != nullptr && node->score == score && node->key == key) {
        // 更新值
        node->value = value;
        return true;
    }
    
    // 插入新节点
    int new_level = randomLevel();
    SkipListNode* new_node = createNode(key, value, score, new_level);
    
    for (int i = 0; i < new_level; i++) {
        new_node->forward[i] = update[i]->forward[i];
        update[i]->forward[i] = new_node;
    }
    
    // 更新前向和后向指针
    if (new_node->forward[0] != nullptr) {
        // 有后继节点
    } else {
        tail_ = new_node;
    }
    
    size_++;
    return true;
}

bool SkipList::get(const std::string& key, std::string& value, uint64_t& score) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    // 查找节点
    SkipListNode* node = head_;
    
    for (int i = max_level_ - 1; i >= 0; i--) {
        while (node->forward[i] != nullptr && 
               (node->forward[i]->score < score || 
                (node->forward[i]->score == score && node->forward[i]->key < key))) {
            node = node->forward[i];
        }
    }
    
    node = node->forward[0];
    
    if (node != nullptr && node->key == key) {
        value = node->value;
        score = node->score;
        return true;
    }
    
    return false;
}

bool SkipList::del(const std::string& key) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 查找要删除的节点
    SkipListNode* update[max_level_ + 1];
    SkipListNode* node = head_;
    
    for (int i = max_level_ - 1; i >= 0; i--) {
        while (node->forward[i] != nullptr && node->forward[i]->key < key) {
            node = node->forward[i];
        }
        update[i] = node;
    }
    
    node = node->forward[0];
    
    if (node == nullptr || node->key != key) {
        return false;  // 未找到
    }
    
    // 删除节点
    for (int i = 0; i < node->level; i++) {
        if (update[i]->forward[i] != node) break;
        update[i]->forward[i] = node->forward[i];
    }
    
    deleteNode(node);
    size_--;
    return true;
}

bool SkipList::exists(const std::string& key) {
    std::string value;
    uint64_t score;
    return get(key, value, score);
}

int64_t SkipList::rank(const std::string& key) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    // 查找节点并计算结果排名
    SkipListNode* node = head_;
    int64_t rank = 0;
    
    for (int i = max_level_ - 1; i >= 0; i--) {
        while (node->forward[i] != nullptr && node->forward[i]->key < key) {
            rank += 1;  // 简化：实际应该遍历
            node = node->forward[i];
        }
    }
    
    node = node->forward[0];
    
    if (node != nullptr && node->key == key) {
        return rank;
    }
    
    return -1;  // 未找到
}

bool SkipList::getByRank(int64_t rank, std::string& key, std::string& value, uint64_t& score) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    if (rank < 0 || rank >= static_cast<int64_t>(size_)) {
        return false;
    }
    
    // 遍历到指定排名
    SkipListNode* node = head_->forward[0];
    int64_t current_rank = 0;
    
    while (node != nullptr && current_rank < rank) {
        node = node->forward[0];
        current_rank++;
    }
    
    if (node != nullptr) {
        key = node->key;
        value = node->value;
        score = node->score;
        return true;
    }
    
    return false;
}

void SkipList::getByScoreRange(uint64_t min_score, uint64_t max_score,
                               std::function<void(const std::string&, const std::string&, uint64_t)> callback) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    // 找到第一个大于等于 min_score 的节点
    SkipListNode* node = head_;
    for (int i = max_level_ - 1; i >= 0; i--) {
        while (node->forward[i] != nullptr && node->forward[i]->score < min_score) {
            node = node->forward[i];
        }
    }
    
    node = node->forward[0];
    
    // 遍历范围内的节点
    while (node != nullptr && node->score <= max_score) {
        callback(node->key, node->value, node->score);
        node = node->forward[0];
    }
}

void SkipList::clear() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    SkipListNode* node = head_->forward[0];
    while (node != nullptr) {
        SkipListNode* next = node->forward[0];
        deleteNode(node);
        node = next;
    }
    
    // 重置头节点
    for (int i = 0; i < max_level_; i++) {
        head_->forward[i] = nullptr;
    }
    
    tail_ = nullptr;
    size_ = 0;
}

void SkipList::foreach(std::function<void(const std::string&, const std::string&, uint64_t)> callback) {
    std::shared_lock<std::mutex> lock(mutex_);
    
    SkipListNode* node = head_->forward[0];
    while (node != nullptr) {
        callback(node->key, node->value, node->score);
        node = node->forward[0];
    }
}

int SkipList::randomLevel() {
    int level = 1;
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    while (dist(rng_) < probability_ && level < max_level_) {
        level++;
    }
    return level;
}

SkipListNode* SkipList::createNode(const std::string& key, const std::string& value, uint64_t score, int level) {
    return new SkipListNode(key, value, score, level);
}

void SkipList::deleteNode(SkipListNode* node) {
    delete node;
}

} // namespace cache
