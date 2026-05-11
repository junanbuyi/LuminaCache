#include "storage/memory_pool.h"
#include <iostream>
#include <cstring>

namespace cache {

MemoryPool& MemoryPool::getInstance() {
    static MemoryPool instance;
    return instance;
}

MemoryPool::MemoryPool() : initialized_(false) {
}

MemoryPool::~MemoryPool() {
    destroy();
}

bool MemoryPool::init(const std::vector<size_t>& block_sizes, size_t blocks_per_size) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    if (initialized_) {
        return false;  // 已经初始化
    }
    
    block_sizes_ = block_sizes;
    free_lists_.resize(block_sizes_.size(), nullptr);
    allocated_counts_.resize(block_sizes_.size(), 0);
    
    // 预分配内存块
    for (size_t i = 0; i < block_sizes_.size(); i++) {
        for (size_t j = 0; j < blocks_per_size; j++) {
            MemoryBlock* block = allocateBlock(static_cast<int>(i));
            if (block) {
                block->next = free_lists_[i];
                free_lists_[i] = block;
            }
        }
    }
    
    initialized_ = true;
    return true;
}

void* MemoryPool::allocate(size_t size) {
    if (!initialized_) {
        return malloc(size);  // 未初始化，使用系统分配
    }
    
    int pool_index = findPoolIndex(size);
    if (pool_index == -1) {
        return malloc(size);  // 不支持的大小，使用系统分配
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 从空闲链表获取块
    if (free_lists_[pool_index]) {
        MemoryBlock* block = free_lists_[pool_index];
        free_lists_[pool_index] = block->next;
        block->used = true;
        return block->data;
    }
    
    // 空闲链表为空，分配新块
    MemoryBlock* block = allocateBlock(pool_index);
    if (!block) {
        return nullptr;
    }
    
    block->used = true;
    return block->data;
}

void MemoryPool::deallocate(void* ptr, size_t size) {
    if (!ptr) return;
    
    if (!initialized_) {
        free(ptr);
        return;
    }
    
    int pool_index = findPoolIndex(size);
    if (pool_index == -1) {
        free(ptr);
        return;
    }
    
    // 获取内存块头
    MemoryBlock* block = reinterpret_cast<MemoryBlock*>(
        static_cast<char*>(ptr) - offsetof(MemoryBlock, data));
    
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 归还到空闲链表
    block->used = false;
    block->next = free_lists_[pool_index];
    free_lists_[pool_index] = block;
}

void MemoryPool::getStats(size_t& total_allocated, size_t& total_used, size_t& block_count) {
    std::unique_lock<std::mutex> lock(mutex_);
    
    total_allocated = 0;
    total_used = 0;
    block_count = 0;
    
    for (size_t i = 0; i < block_sizes_.size(); i++) {
        size_t allocated = allocated_counts_[i] * (sizeof(MemoryBlock) + block_sizes_[i]);
        total_allocated += allocated;
        total_used += allocated;  // 简化：假设所有块都在使用
        block_count += allocated_counts_[i];
    }
}

void MemoryPool::destroy() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    for (size_t i = 0; i < free_lists_.size(); i++) {
        MemoryBlock* block = free_lists_[i];
        while (block) {
            MemoryBlock* next = block->next;
            free(block);
            block = next;
        }
        free_lists_[i] = nullptr;
    }
    
    initialized_ = false;
}

int MemoryPool::findPoolIndex(size_t size) {
    for (size_t i = 0; i < block_sizes_.size(); i++) {
        if (block_sizes_[i] >= size) {
            return static_cast<int>(i);
        }
    }
    return -1;  // 不支持的大小
}

MemoryBlock* MemoryPool::allocateBlock(int pool_index) {
    size_t block_size = sizeof(MemoryBlock) + block_sizes_[pool_index];
    MemoryBlock* block = static_cast<MemoryBlock*>(malloc(block_size));
    if (!block) {
        return nullptr;
    }
    
    block->size = block_sizes_[pool_index];
    block->used = false;
    block->next = nullptr;
    
    allocated_counts_[pool_index]++;
    return block;
}

} // namespace cache
