#pragma once
#include "ThreadCache.h"

void* ThreadCache::FetchFromCentralCache(size_t index, size_t size)
{
    return nullptr;
}

void* ThreadCache::Allocate(size_t size)
{
    size_t bytes = SizeClass::AlignSize(size);
    size_t index = SizeClass::Index(bytes);

    if(_freelist[index].Empty())
    {
        FetchFromCentralCache(index, size);
    }

    return _freelist[index].Pop();

}

void ThreadCache::Deallocate(void* ptr, size_t size)
{
    assert(ptr);
    size_t bytes = SizeClass::AlignSize(size);
    size_t index = SizeClass::Index(bytes);

    _freelist[index].Push(ptr);
}
