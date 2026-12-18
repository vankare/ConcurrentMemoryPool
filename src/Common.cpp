#include "Common.h"



void* FreeList::Pop()
{
    assert(_freeList);

    // 头删
    void* ret = _freeList;
    _freeList = NextObj(_freeList);

    _size--;
    return ret;
}

void FreeList::Push(void* obj)
{
    // 头插
    NextObj(obj) = _freeList;
    _freeList = obj;

    _size++;
}

bool FreeList::Empty()
{
    return _freeList == nullptr;
}

void FreeList::PushRange(void* start, void* end, size_t size)
{
    assert(start);
    assert(end);

    if(_freeList)
        NextObj(end) = _freeList;
        
    _freeList = start;

    _size += size;
}

void FreeList::PopRange(void*& start, void*& end, size_t n)
{
    start = _freeList;
    end = start;
    for(size_t i = 0; i < n - 1; ++i)
    {
        end = NextObj(end);
    }

    _freeList = NextObj(end);
    NextObj(end) = nullptr;

    _size -= n;
}


inline size_t _Index(size_t bytes, size_t align_shift)
{
    return ((bytes + (1 << align_shift) - 1) >> align_shift) - 1;
}

size_t SizeClass::Index(size_t bytes)
{
    if(bytes <= 128)
    {
        return _Index(bytes - 0, 3) + group_array[0];
    }
    else if(bytes <= 1024)
    {
        return _Index(bytes - 128, 4) + group_array[1];
    }
    else if(bytes <= 8 * 1024)
    {
        return _Index(bytes - 1024, 7) + group_array[2];
    }
    else if(bytes <= 64 * 1024)
    {
        return _Index(bytes - 8 * 1024, 10) + group_array[3];
    }
    else if(bytes <= 256 * 1024)
    {
        return _Index(bytes - 64 * 1024, 13) + group_array[4];
    }
    else
    {
        assert(false);
    }

}

inline size_t _AlignSize(size_t size, size_t alignNum)
{
    return (size + alignNum - 1) & ~(alignNum - 1);
}

size_t SizeClass::AlignSize(size_t size)
{
    if(size <= 128)
    {
        return _AlignSize(size, 8);
    }
    else if(size <= 1024)
    {
        return _AlignSize(size, 16);
    }
    else if(size <= 8 * 1024)
    {
        return _AlignSize(size, 128);
    }
    else if(size <= 64 * 1024)
    {
        return _AlignSize(size, 1024);
    }
    else if(size <= 256 * 1024)
    {
        return _AlignSize(size, 8 * 1024);
    }
    else
    {
        return _AlignSize(size, 1 << PAGE_SHIFT);
    }
}

size_t SizeClass::NumMovePage(size_t size)
{
    size_t num = SizeClass::NumMoveSize(size);

    size_t npage = num * size;

    npage >>= PAGE_SHIFT;
    if(npage == 0)
    {
        npage = 1;
    }

    return npage;
}

void SpanList::Insert(Span* pos, Span* newSpan)
{
    assert(pos);
    assert(newSpan);

    Span* prev = pos;
    Span* next = pos->_next;

    newSpan->_next = next;
    next->_prev = newSpan;

    newSpan->_prev = prev;
    prev->_next = newSpan;
}

void SpanList::PushFront(Span* span)
{
    Insert(Begin(), span);
}

void SpanList::Erase(Span* pos)
{
    assert(pos);
    assert(pos != _head);

    Span* prev = pos->_prev;
    Span* next = pos->_next;

    prev->_next = next;
    next->_prev = prev;
}

bool SpanList::Empty() 
{
    return _head->_next == _head;
}

Span* SpanList::Front()
{
    return _head->_next;
}

Span* SpanList::PopFront()
{
    Span* span = Begin(); 
    Erase(span);
    return span;
}


size_t SizeClass::NumMoveSize(size_t size)
{
    assert(size < MAX_BYTES);
    size_t sz = MAX_BYTES / size;
    
    // 上下限
    if(sz < 2)
    {
        sz = 2;
    }
    else if(sz > 512)
    {
        sz = 512;
    }

    return sz;
}
