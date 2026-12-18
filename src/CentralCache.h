#pragma once
#include "Common.h"


class CentralCache
{
public:
    // 获取单利模式对象
    static CentralCache* GetInStance() { return &_sInist; }
    // 获取一个小对象为size的span
    Span* GetOneSpan(SpanList& spanList, size_t size);
    // 从centralcache获取一定数量的对象给threadcache
    size_t FetchRangeObj(void*& start, void*& end, size_t batchNum, size_t size);
    // 释放内存对象到central cache
    void ReleaseObjToSpan(void* ptr, size_t size);
private:
    CentralCache() {};
    CentralCache(const CentralCache&) = delete;

    SpanList _spanList[N_FREE_LIST];
    static CentralCache _sInist;

    std::mutex _mtx;
};
