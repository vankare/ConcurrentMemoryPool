#pragma once
#include "Common.h"

class PageCache
{
public:
    // 获取单利模式对象
    static PageCache* GetInStance() { return &_sInist; }
    // 从pagecache中获取k个页的span对象
    Span* NewSpan(size_t k);
private:
    PageCache() {};
    PageCache(const PageCache&) = delete;
    static PageCache _sInist;

    SpanList _spanList[N_PAGE_LIST];
public:
    static std::mutex _mtx;
};
