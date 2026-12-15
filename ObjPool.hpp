#pragma once
#include "Common.h"
#include <cmath>
#include <cstdlib>
#include <new>

const unsigned int poolsize = 1024 * 128;

template<class T>
class ObjPool 
{
public:
    ObjPool()
        :_memory(nullptr)
        ,_remain(0)
        ,_freelist(nullptr)
    {  }

    template <class ...Args>
    T* New(Args ...args)
    {
        void* obj = nullptr;
        // 1. 如果自由链表非空, 取自由链表头结点, 头删
        if(_freelist)
        {
            obj = _freelist;
            _freelist = *(char**)_freelist;
        }
        else
        {
            // 2. 大块内存用完了, 向系统申请
            size_t sz = std::max(sizeof(T), sizeof(void*));
            if(_remain < sz)
            {
                // _memory = (char*)malloc(poolsize);
                _memory = (char*)SystemAlloc(poolsize);
                if(!_memory)
                {
                    throw std::bad_alloc();
                }
                _remain = poolsize;
            }
            // 3. 取大块内存
            obj = _memory;
            _memory += sz;
            _remain -= sz;
        }

        return new(obj)T(args...);
    }

    void Delete(T* addr)
    {
        // 头插进自由链表
        addr->~T();
        *(void**)addr = _freelist;
        _freelist = (char*)addr;
    }
    

private:
    char* _memory;        // 指向大块内存
    size_t _remain;          // 大块内存剩下可用字节
    char* _freelist;         // 指向还回来的链表
};
