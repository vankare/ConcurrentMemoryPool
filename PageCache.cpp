#include "PageCache.h"
#include "Common.h"
std::mutex PageCache::_mtx;
PageCache PageCache::_sInist;

Span* PageCache::NewSpan(size_t k)
{
    assert(k > 0 && k < N_PAGE_LIST);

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
            Span* k_span = new Span;
            Span* n_span = _spanList[i].PopFront();

            k_span->_n = k;
            k_span->_pageId = n_span->_pageId;

            n_span->_n = i - k;
            n_span->_pageId = k_span->_pageId + k;

            // 将 n_span 挂到对应的桶
            _spanList[i - k].PushFront(n_span);

            return k_span;
        }
    }

    // 一定没有一个可用大Span
    Span* span = new Span;
    void * ptr = SystemAlloc((N_PAGE_LIST - 1) << PAGE_SHIFT);
    // 将 ptr 指向的内存
    span->_pageId = (size_t)ptr >> PAGE_SHIFT;
    span->_n = N_PAGE_LIST - 1;
    _spanList[N_PAGE_LIST - 1].PushFront(span);

    return NewSpan(k);
}
