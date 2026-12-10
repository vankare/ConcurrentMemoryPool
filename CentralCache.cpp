#include "CentralCache.h"
#include "PageCache.h"
#include "Common.h"
#include <mutex>

CentralCache CentralCache::_sInist;

Span* CentralCache::GetOneSpan(SpanList& spanList, size_t size)
{
    assert(size <= MAX_BYTES);

    // 遍历spanList, 找一个非空Span
    {
        std::unique_lock<std::mutex> lock(spanList._mtx);
        Span* it = spanList.Begin();
        while(it != spanList.End())
        {
            if(it->_freeList)
            {
                return it;
            }
            else
            {
                it = it->_next;
            }
        }
    }

    // 没有非空Span
    Span* span = nullptr;
    {    
        std::unique_lock<std::mutex> lockPage(PageCache::_mtx);
        span = PageCache::GetInStance()->NewSpan(SizeClass::NumMovePage(size));
    }

    // 将span下的内存切割成链表
    char* start = (char*)(span->_pageId << PAGE_SHIFT);
    size_t bytes = span->_n << PAGE_SHIFT;
    span->_freeList = start;
    void* end = start + bytes;

    start += size;
    char* tail = start;
    while(tail < end)
    {
        NextObj(tail) = start;
        tail = (char*)(NextObj(tail));
        start += size;
    }
    NextObj(tail) = nullptr;

    return span;
}


/*
 * 获取batchNum个小对象内存, 小对象大小为size
 * 返回真实获取对象个数
 */
size_t CentralCache::FetchRangeObj(void*& start, void*& end, size_t batchNum, size_t size)
{
    size_t index = SizeClass::Index(size);

    // 获取一个span 对象
    Span* spanObj = GetOneSpan(_spanList[index], size);
    assert(spanObj);
    assert(spanObj->_freeList);

    start = spanObj->_freeList;
    end = start;
    int i = 0;
    while(i < batchNum - 1 && NextObj(end) != nullptr)
    {
        i++;
        end = NextObj(end);
    }
    spanObj->_freeList = NextObj(end);
    NextObj(end) = nullptr;

    return i + 1;
}
