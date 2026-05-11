#ifndef CACHE_STORAGE_MEMORY_POOL_H
#define CACHE_STORAGE_MEMORY_POOL_H

#include <vector>
#include <mutex>
#include <cstdint>
#include <cstddef>

namespace cache {

/**
 * @brief 内存块
 */
struct MemoryBlock {
    size_t size;              // 块大小
    bool used;                // 是否正在使用
    MemoryBlock* next;        // 下一个块
    char data[0];            // 数据区（柔性数组）
};

/**
 * @brief 内存池
 * 
 * 对小对象使用内存池以减少频繁分配带来的性能开销
 */
class MemoryPool {
public:
    /**
     * @brief 获取单例实例
     */
    static MemoryPool& getInstance();

    /**
     * @brief 初始化内存池
     * @param block_sizes 支持的块大小数组
     * @param blocks_per_size 每种大小预分配的块数量
     * @return 是否初始化成功
     */
    bool init(const std::vector<size_t>& block_sizes, size_t blocks_per_size);

    /**
     * @brief 分配内存
     * @param size 需要分配的内存大小
     * @return 分配的内存指针，失败返回 nullptr
     */
    void* allocate(size_t size);

    /**
     * @brief 释放内存
     * @param ptr 要释放的内存指针
     * @param size 内存大小（用于找到对应的池）
     */
    void deallocate(void* ptr, size_t size);

    /**
     * @brief 获取内存池统计信息
     * @param total_allocated 输出参数，总分配内存
     * @param total_used 输出参数，总使用内存
     * @param block_count 输出参数，块数量
     */
    void getStats(size_t& total_allocated, size_t& total_used, size_t& block_count);

    /**
     * @brief 销毁内存池
     */
    void destroy();

    // 禁止拷贝和赋值
    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;

private:
    MemoryPool();
    ~MemoryPool();

    /**
     * @brief 找到合适大小的池索引
     * @param size 需要的大小
     * @return 池索引，-1表示不支持该大小
     */
    int findPoolIndex(size_t size);

    /**
     * @brief 分配新的内存块
     * @param pool_index 池索引
     * @return 分配的内存块
     */
    MemoryBlock* allocateBlock(int pool_index);

    std::vector<size_t> block_sizes_;                     // 支持的块大小
    std::vector<MemoryBlock*> free_lists_;                 // 空闲链表数组
    std::vector<size_t> allocated_counts_;                 // 已分配块数量
    mutable std::mutex mutex_;                             // 互斥锁
    bool initialized_ = false;                             // 是否已初始化
};

/**
 * @brief 内存池分配器（用于 STL 容器）
 */
template<typename T>
class MemoryPoolAllocator {
public:
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

    template<typename U>
    struct rebind {
        using other = MemoryPoolAllocator<U>;
    };

    MemoryPoolAllocator() = default;
    template<typename U>
    MemoryPoolAllocator(const MemoryPoolAllocator<U>&) {}

    pointer allocate(size_type n) {
        size_t size = n * sizeof(T);
        void* ptr = MemoryPool::getInstance().allocate(size);
        if (!ptr) throw std::bad_alloc();
        return static_cast<pointer>(ptr);
    }

    void deallocate(pointer p, size_type n) {
        size_t size = n * sizeof(T);
        MemoryPool::getInstance().deallocate(p, size);
    }

    template<typename U, typename... Args>
    void construct(U* p, Args&&... args) {
        new(p) U(std::forward<Args>(args)...);
    }

    template<typename U>
    void destroy(U* p) {
        p->~U();
    }
};

} // namespace cache

#endif // CACHE_STORAGE_MEMORY_POOL_H
