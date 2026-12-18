#pragma once
#include "Common.h"

class ThreadCache
{
public:
    // 申请空间
    void* Allocate(size_t size);
    // 释放空间
    void Deallocate(void *ptr, size_t size);
    // 从中心缓存获取内存
    void* FetchFromCentralCache(size_t index, size_t size);
    // 处理自由链表过长
    void ListTooLong(FreeList& freeList, size_t bytes);
private:
    FreeList _freeList[N_FREE_LIST];   // 哈希桶
};

// 线程局部存储
extern thread_local ThreadCache* pThreadCache;
