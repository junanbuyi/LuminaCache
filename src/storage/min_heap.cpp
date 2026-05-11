#include "storage/min_heap.h"
#include <algorithm>
#include <iostream>

namespace cache {

MinHeap::MinHeap() {
}

void MinHeap::push(const std::string& key, uint64_t expire_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 检查是否已存在
    for (size_t i = 0; i < heap_.size(); i++) {
        if (heap_[i].key == key) {
            // 更新过期时间
            heap_[i].expire_time = expire_time;
            siftUp(i);
            siftDown(i);
            return;
        }
    }
    
    // 插入新节点
    heap_.push_back(HeapNode(key, expire_time));
    siftUp(heap_.size() - 1);
}

bool MinHeap::pop(std::string& key, uint64_t& expire_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (heap_.empty()) {
        return false;
    }
    
    key = heap_[0].key;
    expire_time = heap_[0].expire_time;
    
    // 将最后一个元素移到堆顶，然后下沉
    heap_[0] = heap_.back();
    heap_.pop_back();
    
    if (!heap_.empty()) {
        siftDown(0);
    }
    
    return true;
}

uint64_t MinHeap::peek() const {
    std::shared_lock<std::mutex> lock(mutex_);
    
    if (heap_.empty()) {
        return 0;
    }
    
    return heap_[0].expire_time;
}

bool MinHeap::remove(const std::string& key) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    for (size_t i = 0; i < heap_.size(); i++) {
        if (heap_[i].key == key) {
            // 将最后一个元素移到当前位置，然后调整
            heap_[i] = heap_.back();
            heap_.pop_back();
            
            if (i < heap_.size()) {
                siftUp(i);
                siftDown(i);
            }
            
            return true;
        }
    }
    
    return false;
}

bool MinHeap::update(const std::string& key, uint64_t new_expire_time) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    for (size_t i = 0; i < heap_.size(); i++) {
        if (heap_[i].key == key) {
            heap_[i].expire_time = new_expire_time;
            siftUp(i);
            siftDown(i);
            return true;
        }
    }
    
    return false;
}

void MinHeap::clear() {
    std::unique_lock<std::mutex> lock(mutex_);
    heap_.clear();
}

void MinHeap::getExpiredKeys(uint64_t current_time, std::vector<std::string>& expired_keys) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    while (!heap_.empty() && heap_[0].expire_time <= current_time) {
        expired_keys.push_back(heap_[0].key);
        
        // 弹出堆顶元素
        heap_[0] = heap_.back();
        heap_.pop_back();
        
        if (!heap_.empty()) {
            siftDown(0);
        }
    }
}

void MinHeap::siftUp(size_t index) {
    while (index > 0) {
        size_t parent = (index - 1) / 2;
        
        if (heap_[index].expire_time >= heap_[parent].expire_time) {
            break;
        }
        
        swap(index, parent);
        index = parent;
    }
}

void MinHeap::siftDown(size_t index) {
    size_t left_child = 2 * index + 1;
    
    while (left_child < heap_.size()) {
        size_t min_child = left_child;
        size_t right_child = left_child + 1;
        
        if (right_child < heap_.size() && 
            heap_[right_child].expire_time < heap_[min_child].expire_time) {
            min_child = right_child;
        }
        
        if (heap_[index].expire_time <= heap_[min_child].expire_time) {
            break;
        }
        
        swap(index, min_child);
        index = min_child;
        left_child = 2 * index + 1;
    }
}

void MinHeap::swap(size_t i, size_t j) {
    HeapNode temp = heap_[i];
    heap_[i] = heap_[j];
    heap_[j] = temp;
}

} // namespace cache
