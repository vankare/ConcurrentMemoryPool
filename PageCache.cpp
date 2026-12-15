#include "PageCache.h"
#include "Common.h"
#include <algorithm>
#include <mutex>
std::mutex PageCache::_mtx;
PageCache PageCache::_sInist;

Span* PageCache::NewSpan(size_t k)
{
    if(k > N_PAGE_LIST - 1)
    {
        void* ptr = SystemAlloc(k << PAGE_SHIFT);

        Span* span = _spanPool.New();
        span->_isUse = true;
        
        span->_pageId = (PAGE_ID)ptr >> PAGE_SHIFT;
        span->_n = k;
        
        pageToSpan[span->_pageId] = span;
        return span;
    }

    // 检查有没有直接可用的span
    if(!_spanList[k].Empty())
    {
        return _spanList[k].PopFront();
    }

    // 从 k + 1 往后找, 检查是否有可用的Span
    for(int i = k + 1; i < N_PAGE_LIST; ++i)
    {
        // 找到非空SpanList了
        if(!_spanList[i].Empty())
        {
            // 拆分成 k_span(k个页) 和 n_span(剩下的页, i - k)
            Span* k_span = _spanPool.New();
            Span* n_span = _spanList[i].PopFront();

            k_span->_n = k;
            k_span->_pageId = n_span->_pageId;

            n_span->_n = i - k;
            n_span->_pageId = k_span->_pageId + k;

            // 将 n_span 挂到对应的桶
            _spanList[i - k].PushFront(n_span);

            // 加入映射
            pageToSpan[k_span->_pageId] = k_span;
            pageToSpan[n_span->_pageId] = n_span;
            // span最后一个page也加入映射关系，方便合并查找
            pageToSpan[k_span->_pageId + k_span->_n - 1] = k_span;
            pageToSpan[n_span->_pageId + n_span->_n - 1] = n_span;

            return k_span;
        }
    }

    // 一定没有一个可用大Span
    Span* span = _spanPool.New();
    void * ptr = SystemAlloc((N_PAGE_LIST - 1) << PAGE_SHIFT);
    // 将 ptr 指向的内存
    span->_pageId = (size_t)ptr >> PAGE_SHIFT;
    span->_n = N_PAGE_LIST - 1;
    _spanList[N_PAGE_LIST - 1].PushFront(span);

    return NewSpan(k);
}


/*
 * 从central cache中释放内存给page cache
 */
void PageCache::ReleaseSpanToPageCache(Span *span)
{
    // 大于128页的直接还给系统
    if(span->_objSize > ((N_PAGE_LIST - 1) << PAGE_SHIFT))
    {
        void* ptr = (void*)(span->_pageId << PAGE_SHIFT);
        SystemFree(ptr, span->_objSize);
        _spanPool.Delete(span);

        return;
    }

    MergeForward(span);
    MergeBackward(span);
    _spanList[span->_n].PushFront(span);
}

bool PageCache::MergeForward(Span*& span)
{
    // 找到上一个页号的span
    PAGE_ID preId = span->_pageId - 1;

    // 是否满足合并条件(存在 连续 未使用 小于128page)
    auto iter = pageToSpan.find(preId);
    if(iter == pageToSpan.end()) return false;
    Span* prePage = iter->second;
    if(prePage->_isUse) return false;  
    if(prePage->_n + span->_n > N_PAGE_LIST) return false;


    // 清理映射关系
    pageToSpan.erase(span->_pageId);
    pageToSpan.erase(prePage->_pageId + prePage->_n);

    // 向前合并
    span->_pageId = prePage->_pageId;
    span->_n += prePage->_n;
    _spanList[prePage->_n].Erase(prePage);
    _spanPool.Delete(prePage);

    // 重新映射
    pageToSpan[span->_pageId] = span;
    
    return MergeForward(span);
}

bool PageCache::MergeBackward(Span*& span)
{
    // 找到下一个页号的span
    PAGE_ID nextId = span->_pageId + span->_n;

    // 是否满足合并条件(存在 连续 未使用 小于128page)
    auto iter = pageToSpan.find(nextId);
    if(iter == pageToSpan.end()) return false;
    Span* nextPage = iter->second;
    if(nextPage->_isUse) return false;  
    if(nextPage->_n + span->_n > N_PAGE_LIST) return false;


    // 清理映射关系
    pageToSpan.erase(span->_pageId + span->_n - 1);
    pageToSpan.erase(nextPage->_pageId);

    // 向后合并
    span->_n += nextPage->_n;
    _spanList[nextPage->_n].Erase(nextPage);
    _spanPool.Delete(nextPage);

    // 重新映射
    pageToSpan[span->_pageId + span->_n - 1] = span;
    
    return MergeBackward(span);
}

Span* PageCache::MapObjToSpan(void *obj)
{
    PAGE_ID id = (size_t)obj >> PAGE_SHIFT;
    std::unique_lock<std::mutex> lockpage(_mtx);

    auto iter = pageToSpan.find(id);
    if(iter == pageToSpan.end())
    {
        assert(false);
        return nullptr;
    }

    return iter->second;
}
