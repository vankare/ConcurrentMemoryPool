#include "PageCache.h"
#include "Common.h"
std::mutex PageCache::_mtx;
PageCache PageCache::_sInist;

Span* PageCache::NewSpan(size_t k)
{
    // 大块内存
    if(k > N_PAGE_LIST - 1)
    {
        void* ptr = SystemAlloc(k << PAGE_SHIFT);
        assert(ptr);

        Span* span = _spanPool.New();
        span->_isUse = true;
        
        span->_pageId = (size_t)ptr >> PAGE_SHIFT;
        span->_n = k;
        
        // 不需要合并, 只加入首页映射就行了
        // pageToSpan[span->_pageId] = span;
        pageToSpan.set(span->_pageId, span);
        return span;
    }

    // 检查有没有直接可用的span
    if(!_spanList[k].Empty())
    {
        Span* span = _spanList[k].PopFront();

        for(size_t i = 0; i < span->_n; ++i)
        {
            pageToSpan.set(span->_pageId + i, span);
        }
        return span;
    }

    // 从 k + 1 往后找, 检查是否有可用的Span
    for(int i = k + 1; i < N_PAGE_LIST; ++i)
    {
        // 找到非空SpanList了
        if(!_spanList[i].Empty())
        {
            Span* k_span = _spanPool.New();
            Span* n_span = _spanList[i].PopFront();

            // 拆分成 k_span(k个页) 和 n_span(剩下的页, i - k)
            k_span->_n = k;
            k_span->_pageId = n_span->_pageId;

            n_span->_n = i - k;
            n_span->_pageId = k_span->_pageId + k;


            // 将 n_span 挂到对应的桶
#ifdef DEBUG_TEST
            if((n_span->_pageId << 12) > 0x7fffffffffff)
            {
                std::cout << "bad pageid: " << n_span->_pageId << std::endl;
            }
#endif
            _spanList[i - k].PushFront(n_span);

            // 页加入映射
            pageToSpan.set(n_span->_pageId, n_span);
            pageToSpan.set(n_span->_pageId + n_span->_n - 1, n_span);
            
            // 正在使用的span中间页需要加入映射
            for(size_t i = 0; i < k_span->_n; ++i)
            {
                // pageToSpan[k_span->_pageId + i] = k_span;
                pageToSpan.set(k_span->_pageId + i, k_span);
            }

            return k_span;
        }
    }

    // 一定没有一个可用大Span
    Span* span = _spanPool.New();
    void * ptr = SystemAlloc((N_PAGE_LIST - 1) << PAGE_SHIFT);
    assert(ptr);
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
        // pageToSpan.erase(span->_pageId);
        pageToSpan.set(span->_pageId, nullptr);

        _spanPool.Delete(span);
        return;
    }

    MergeForward(span);
    MergeBackward(span);
    // 重新映射
    pageToSpan.set(span->_pageId, span);
    pageToSpan.set(span->_pageId + span->_n - 1, span);

    _spanList[span->_n].PushFront(span);
}

void PageCache::MergeForward(Span*& span)
{
    while(true)
    {
        // 找到上一个页号的span
        PAGE_ID preId = span->_pageId - 1;

        // 是否满足合并条件(存在 连续 未使用 小于128page)
        // auto iter = pageToSpan.find(preId);
        auto iter = pageToSpan.get(preId);
        // if(iter == pageToSpan.end()) return;
        if(iter == nullptr) break;
        Span* prePage = (Span*)iter;
        if(prePage->_isUse) break;  
        if(prePage->_n + span->_n > N_PAGE_LIST - 1) break;

        // 向前合并
        span->_pageId = prePage->_pageId;
        span->_n += prePage->_n;
        _spanList[prePage->_n].Erase(prePage);

        _spanPool.Delete(prePage);
    }
}

void PageCache::MergeBackward(Span*& span)
{
    while(true)
    {
        // 找到下一个页号的span
        PAGE_ID nextId = span->_pageId + span->_n;

        // 是否满足合并条件(存在 连续 未使用 小于128page)
        // auto iter = pageToSpan.find(nextId);
        auto iter = pageToSpan.get(nextId);
        // if(iter == pageToSpan.end()) return;
        if(iter == nullptr) break;
        // Span* nextPage = iter->second;
        Span* nextPage = (Span*)iter;
        if(nextPage->_isUse) break;  
        if(nextPage->_n + span->_n > N_PAGE_LIST - 1) break;

        // 向后合并
        span->_n += nextPage->_n;
        _spanList[nextPage->_n].Erase(nextPage);

        _spanPool.Delete(nextPage);
    }
}

Span* PageCache::MapObjToSpan(void *obj)
{
    // PAGE_ID id = (size_t)obj >> PAGE_SHIFT;
    // std::unique_lock<std::mutex> lockpage(_mtx);

    // auto iter = pageToSpan.find(id);
    //if(iter == pageToSpan.end())
    // {
    //     assert(false);
    //     return nullptr;
    // }

    // return iter->second;

    PAGE_ID id = (size_t)obj >> PAGE_SHIFT;
    // 基数树不用加锁
    auto iter = pageToSpan.get(id);
    if(iter == nullptr)
    {
        assert(false);
        return nullptr;
    }

    return (Span*)iter;
}
