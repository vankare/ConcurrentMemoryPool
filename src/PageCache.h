#pragma once
#include "Common.h"
#include "ObjPool.hpp"
#include "PageMap.h"

class PageCache
{
public:
    // 获取单利模式对象
    static PageCache* GetInStance() { return &_sInist; }
    // 从pagecache中获取k个页的span对象
    Span* NewSpan(size_t k);
    // 将一个span还给page cache
    void ReleaseSpanToPageCache(Span* span);
    // 页号到span的映射
    // std::unordered_map<PAGE_ID, Span*> pageToSpan;
    PageMap pageToSpan;
    // 映射地址到span
    Span* MapObjToSpan(void* obj);

private:
    // 向前合并span
    void MergeForward(Span*& span);
    // 向后合并span
    void MergeBackward(Span*& span);

private:
    PageCache() {};
    PageCache(const PageCache&) = delete;
    static PageCache _sInist;

    SpanList _spanList[N_PAGE_LIST];

    ObjPool<Span> _spanPool;
public:
    static std::mutex _mtx;
};
