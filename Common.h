#pragma once
#include <thread>
#include <cassert>
#include <stddef.h>

// 哈希桶数量
static const int N_FREE_LIST = 209;
// 最大可开128KB空间
static const int MAX_BYTES = 256 * 1024;
// 每一段对齐组哈希桶开始下标
static const size_t group_array[] = {
    0, 16, 72, 128, 184
};

/* 
 *  size                   AlignNum       
 * [1, 128]                   8
 * [128 + 1, 1KB]             16
 * [1KB + 1, 8KB]             128
 * [8KB + 1, 64KB]            1KB
 * [64KB + 1, 256KB]          8KB
 */

// 获取自由链表下一个节点
inline void*& NextObj(void* obj);

class FreeList
{
public:
    FreeList()
        :_freelist(nullptr)
    {  }
    void* Pop();
    void Push(void* obj);
    bool Empty();
private:
    void* _freelist;  // 自由链表
    size_t _size;     // 自由链表有几个节点
};

class SizeClass
{
public:
    // 给定一个大小, 返回向上对齐后的大小
    static size_t AlignSize(size_t size);
    // 给定一个字节数, 返回对于哈希桶下标
    static size_t Index(size_t bytes);
};
