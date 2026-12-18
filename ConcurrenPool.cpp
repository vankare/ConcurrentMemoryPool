#pragma once
#include "ConcurrenPool.h"
#include "Common.h"

void* Allocate(size_t size)
{
    if(size <= MAX_BYTES)
    {
        if(pThreadCache == nullptr)
        {
            static ObjPool<ThreadCache> tc;
            pThreadCache = tc.New();
        }

        return pThreadCache->Allocate(size);
    }
    else 
    {
        // 大于256KB的直接找PageCache要
        size_t alignSize = SizeClass::AlignSize(size);
        size_t kPage = alignSize >> PAGE_SHIFT; // 整页对齐

        Span* span = nullptr;
        {
            std::unique_lock<std::mutex> lock(PageCache::GetInStance()->_mtx);
            span = PageCache::GetInStance()->NewSpan(kPage);
            assert(span);
        }
        span->_objSize = alignSize;
        span->_isUse = true;
        
        void* ptr = (void*)(span->_pageId << PAGE_SHIFT);
        return ptr;
    }
}

void DeAllocate(void* ptr)
{
    // 指针 -> 页号 -> span -> objSize
    Span* span = PageCache::GetInStance()->MapObjToSpan(ptr);
    size_t size = 0;
    {
        std::unique_lock<std::mutex> lock(PageCache::GetInStance()->_mtx);
        size = span->_objSize;

        // 大于256KB还给page cache
        if(size > MAX_BYTES)
        {
            span->_isUse = false;
            PageCache::GetInStance()->ReleaseSpanToPageCache(span);
            return;
        }
    }
    pThreadCache->Deallocate(ptr, size);
}
