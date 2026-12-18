#include "CentralCache.h"
#include "PageCache.h"
#include "Common.h"
#include <mutex>

CentralCache CentralCache::_sInist;

/*
 * 获取一个span, 其小对象大小为size
 */
Span* CentralCache::GetOneSpan(SpanList& spanList, size_t size)
{
    assert(size <= MAX_BYTES);

    // 遍历spanList, 找一个非空Span
    Span* it = spanList.Begin();
    while(it != spanList.End())
    {
        if(it->_freeList)
        {
            it->_isUse = true;
            return it;
        }
        else
        {
            it = it->_next;
        }
    }

    // 没有非空Span
    Span* span = nullptr;

    {    
        std::unique_lock<std::mutex> lockPage(PageCache::_mtx);
        _mtx.unlock();
        span = PageCache::GetInStance()->NewSpan(SizeClass::NumMovePage(size));
        spanList.PushFront(span);
        span->_isUse = true;
        span->_objSize = size;
        _mtx.lock();
    }

    // 将span下的内存切割成链表
    char* start = (char*)(span->_pageId << PAGE_SHIFT);
    size_t bytes = span->_n << PAGE_SHIFT;
    span->_freeList = start;
    void* end = start + bytes;

    char* tail = start;
    start += size;
    while(start < end)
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

    std::unique_lock<std::mutex> lock(_spanList[index]._mtx);
    // 获取一个span 对象
    Span* spanObj = GetOneSpan(_spanList[index], size);

    assert(spanObj);
    assert(spanObj->_freeList);

    start = spanObj->_freeList;
    end = start;
    size_t i = 0;
    while(i < batchNum - 1 && NextObj(end) != nullptr)
    {
        i++;
        end = NextObj(end);
    }
    spanObj->_freeList = NextObj(end);
    NextObj(end) = nullptr;

    int actualNum = i + 1;

    // 测试获取内存个数
    #ifdef DEBUG_TEST
    void* ptr1 = start;
    int num = ptr1 == nullptr ? 0 : 1;
    while(NextObj(ptr1) != nullptr)
    {
        ptr1 = NextObj(ptr1);
        num++;
    }
    if(num != actualNum)
    {
        int x = 0;
    }
    #endif

    // span 中使用计数加actualNum
    spanObj->_useCount += actualNum;
    return actualNum;
}

// 释放
void CentralCache::ReleaseObjToSpan(void *ptr, size_t size)
{
    size_t index = SizeClass::Index(size);
    std::unique_lock<std::mutex> lock(_spanList[index]._mtx);
    while(ptr)
    {
        void* next = NextObj(ptr);
        Span* span = PageCache::GetInStance()->MapObjToSpan(ptr);
        
        // 将ptr头插进span的freeList
        NextObj(ptr) = span->_freeList;
        span->_freeList = ptr;
        span->_useCount--;

        if(span->_useCount == 0)
        {
            _spanList[index].Erase(span);
            span->_freeList = nullptr;
            span->_next = nullptr;
            span->_prev = nullptr;

            lock.unlock();
            {
                std::unique_lock<std::mutex> lockpage(PageCache::GetInStance()->_mtx);
                span->_isUse = false;
                PageCache::GetInStance()->ReleaseSpanToPageCache(span);
            }
            lock.lock();
        }

        ptr = next;
    }
}
