#include "Common.h"
#include "ObjPool.hpp"
#include "ThreadCache.h"
#include "PageCache.h"

void* Allocate(size_t size);

void DeAllocate(void* ptr);
