#pragma once
#include <mutex>
#include <thread>
#include <cassert>
#include <stddef.h>
#include <unordered_map>
#include <vector>
#include <iostream>
#include <cstring>

// 哈希桶数量
static const int N_FREE_LIST = 209;
// 最大可开128KB空间
static const int MAX_BYTES = 256 * 1024;
static const int PAGE_SHIFT = 12;
static const int N_PAGE_LIST = 129;
// 每一段对齐组哈希桶开始下标
static const size_t group_array[] = {
    0, 16, 72, 128, 184
};

#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || defined(_LP64)
    // 64 位平台
    #define SYS64
#else
    // 32 位平台
    #define SYS32
#endif

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <Windows.h>
#elif defined(__linux__)
    #include <sys/mman.h>
#else
    #error "Unsupported platform"
#endif

// 直接向系统申请内存
inline void* SystemAlloc(size_t size)
{
#ifdef _WIN32
    return VirtualAlloc(
        nullptr,
        size,
        MEM_COMMIT | MEM_RESERVE,
        PAGE_READWRITE
    );
#elif defined(__linux__)
    void* ptr = mmap(
        nullptr,
        size,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS,
        -1,
        0
    );
    return ptr == MAP_FAILED ? nullptr : ptr;
#endif
}

// 直接释放内存给系统
inline void SystemFree(void* ptr, size_t size)
{
    if (ptr == nullptr)
        return;
#ifdef _WIN32
    VirtualFree(ptr, 0, MEM_RELEASE);
#elif defined(__linux__)
    munmap(ptr, size);
#endif
}


/* 
 *  size                   AlignNum       
 * [1, 128]                   8
 * [128 + 1, 1KB]             16
 * [1KB + 1, 8KB]             128
 * [8KB + 1, 64KB]            1KB
 * [64KB + 1, 256KB]          8KB
 */

// 获取自由链表下一个节点
inline void*& NextObj(void* obj)
{
    return *(void**)obj;
}

class FreeList
{
public:
    FreeList()
        :_freeList(nullptr)
        ,_maxSize(0)
        ,_size(0)
    {  }
    void* Pop();
    void Push(void* obj);
    void PushRange(void* start, void* end, size_t size);
    void PopRange(void*& start, void*& end, size_t bytes);
    bool Empty();
    size_t& MaxSize() { return _maxSize; }   // 返回引用, 可修改
    size_t Size() const { return _size; }    
private:
    void* _freeList;     // 自由链表
    size_t _maxSize;     // 自由链表最多能有节点数量
    size_t _size;        // 自由节点数量
};

class SizeClass
{
public:
    // 给定一个大小, 返回向上对齐后的大小
    static size_t AlignSize(size_t size);
    // 给定一个字节数, 返回对于哈希桶下标
    static size_t Index(size_t bytes);
    // 小内存对象大小 --> 需求数量
    static size_t NumMoveSize(size_t size);
    // 小内存对象大小 --> 页数量
    static size_t NumMovePage(size_t size);
};

#ifdef _WIN64
    typedef long long unsigned int PAGE_ID; // 64位
#elif _WIN32
    typedef long unsigned int PAGE_ID;      // 32位
#elif __linux__
    #ifdef __x86_64__
        typedef long long unsigned int PAGE_ID; // 64位
    #elif __i386__
        typedef long unsigned int PAGE_ID;      // 32位
    #endif
#endif

struct Span
{
    PAGE_ID _pageId = 0;          // 页号开始
    size_t _n = 0;                // 占有_n页
    Span* _next = nullptr;
    Span* _prev = nullptr;        // 双向链表结构
    void* _freeList = nullptr;    // 空余对象链表头
    size_t _objSize = 0;          // 小对象大小
    size_t _useCount = 0;         // 使用数量
    bool _isUse = false;          // 是否正在使用
};

class SpanList
{
public:
    SpanList()
        :_head(new Span)
    {  
        _head->_next = _head;
        _head->_prev = _head;
    }

    Span* Begin() { return _head->_next; }
    Span* End() { return _head; }

    // 在pos位置之后插入newSpan
    void Insert(Span* pos, Span* newSpan);
    // 删除pos位置的节点
    void Erase(Span* pos);
    // 头插
    void PushFront(Span* span);
    // 头删
    Span* PopFront();
    // 判空
    bool Empty();
    // 返回链表头
    Span* Front();

private:
    Span* _head;
public:
    std::mutex _mtx;
};