#include "ThreadCache.h"
#include "CentralCache.h"
#include "Common.h"
#include <algorithm>

/*
 * index: 哈希桶位置
 * size: 小内存块大小
 */
void* ThreadCache::FetchFromCentralCache(size_t index, size_t size)
{
    /*
     * NumMoveSize 设置范围为 [2, 512]
     * 如果没有达到上限, 每次缓慢增长
     */
    size_t batchNum = std::min(_freeList[index].MaxSize(), SizeClass::NumMoveSize(size));

    if(batchNum == _freeList[index].MaxSize())
    {
        _freeList[index].MaxSize() += 1;
        batchNum += 1;
    }

    void* start = nullptr;
    void* end   = nullptr;
    size_t actualNum = CentralCache::GetInStance()->FetchRangeObj(start, end, batchNum, size);
    assert(actualNum > 0);


    if(actualNum > 1)
    {
        // 只申请到多个个内存对象
        _freeList[index].PushRange(NextObj(start), end);
    }

    return start;
}

void* ThreadCache::Allocate(size_t size)
{
    size_t bytes = SizeClass::AlignSize(size);
    size_t index = SizeClass::Index(bytes);

    if(_freeList[index].Empty())
    {
        return FetchFromCentralCache(index, bytes);
    }

    return _freeList[index].Pop();

}

void ThreadCache::Deallocate(void* ptr, size_t size)
{
    assert(ptr);
    size_t bytes = SizeClass::AlignSize(size);
    size_t index = SizeClass::Index(bytes);

    _freeList[index].Push(ptr);
}
