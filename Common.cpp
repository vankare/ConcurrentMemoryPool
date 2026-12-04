#include "Common.h"


inline void*& NextObj(void* obj)
{
    return *(void**)obj;
}

void* FreeList::Pop()
{
    assert(_freelist);

    // 头删
    void* ret = _freelist;
    _freelist = NextObj(_freelist);

    _size--;

    return ret;
}

void FreeList::Push(void* obj)
{
    assert(_freelist);

    // 头插
    NextObj(obj) = _freelist;
    _freelist = obj;

    _size++;
}

bool FreeList::Empty()
{
    return _freelist == nullptr;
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
        return _Index(bytes - 1024, 4) + group_array[1];
    }
    else if(bytes <= 8 * 1024)
    {
        return _Index(bytes - 8 * 1024, 7) + group_array[2];
    }
    else if(bytes <= 64 * 1024)
    {
        return _Index(bytes - 64 * 1024, 10) + group_array[3];
    }
    else if(bytes <= 256 * 1024)
    {
        return _Index(bytes - 256 * 1024, 13) + group_array[4];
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
        assert(false);
    }
}
