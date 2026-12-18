#include "../Common.h"
#include <ctime>
#include <iostream>
#include "../ConcurrenPool.h"
#include "cstdlib"
#include <thread>
#include <atomic>
#include <cstdio>

void BenchmarkMalloc(size_t ntimes, size_t nworks, size_t rounds)
{
    std::vector<std::thread> vthread(nworks);
    std::atomic<size_t> malloc_costtime = 0;
    std::atomic<size_t> free_costtime = 0;
    for (size_t k = 0; k < nworks; ++k)
    {
        vthread[k] = std::thread([&, k] (){
                std::vector<void*> v;
                v.reserve(ntimes);
                for (size_t j = 0; j < rounds; ++j)
                {
                    size_t begin1 = clock();
                    for (size_t i = 0; i < ntimes; i++)
                    {
                        v.push_back(malloc(16 + i));
                        //v.push_back(malloc((16 + i) % 8192 + 1));
                    }
                    size_t end1 = clock();
                    size_t begin2 = clock();
                    for (size_t i = 0; i < ntimes; i++)
                    {
                        free(v[i]);
                    }
                    size_t end2 = clock();
                    v.clear();
                    malloc_costtime += (double)(end1 - begin1) * 1000.0 / CLOCKS_PER_SEC;
                    free_costtime += (double)(end2 - begin2) * 1000.0 / CLOCKS_PER_SEC;
                }
        });
    }
    for (auto& t : vthread)
    {
        t.join();
    }
    printf("%zu个线程并发执行%zu轮次，每轮次malloc %zu次: 花费：%zu ms\n",
            nworks, rounds, ntimes, malloc_costtime.load());
    printf("%zu个线程并发执行%zu轮次，每轮次free %zu次: 花费：%zu ms\n",
            nworks, rounds, ntimes, free_costtime.load());
    printf("%zu个线程并发malloc&free %zu次，总计花费：%zu ms\n",
            nworks, nworks*rounds*ntimes, malloc_costtime + free_costtime.load());
}
// 单轮次申请释放次数 线程数 轮次​
void BenchmarkConcurrentMalloc(size_t ntimes, size_t nworks, size_t rounds)
{
    std::vector<std::thread> vthread(nworks);
    std::atomic<size_t> malloc_costtime = 0;
    std::atomic<size_t> free_costtime = 0;
    for (size_t k = 0; k < nworks; ++k)
    {
        vthread[k] = std::thread([&](){
                std::vector<void*> v;
                v.reserve(ntimes);
                for (size_t j = 0; j < rounds; ++j)
                {
                    size_t begin1 = clock();
                    for (size_t i = 0; i < ntimes; i++)
                    {
                        v.push_back(Allocate(16 + i));
                        //v.push_back(ConcurrentAlloc((16 + i) % 8192 + 1));
                    }
                    size_t end1 = clock();
                    size_t begin2 = clock();
                    for (size_t i = 0; i < ntimes; i++)
                    {
                        DeAllocate(v[i]);
                    }
                    size_t end2 = clock();
                    v.clear();
                    malloc_costtime += (double)(end1 - begin1) * 1000.0 / CLOCKS_PER_SEC;
                    free_costtime += (double)(end2 - begin2) * 1000.0 / CLOCKS_PER_SEC;
                }
        });
    }
    for (auto& t : vthread)
    {
        t.join();
    }
    printf("%zu个线程并发执行%zu轮次，每轮次concurrent alloc %zu次: 花费：%zu ms\n",
            nworks, rounds, ntimes, malloc_costtime.load());
    printf("%zu个线程并发执行%zu轮次，每轮次concurrent dealloc %zu次: 花费：%zu ms\n",
            nworks, rounds, ntimes, free_costtime.load());
    printf("%zu个线程并发concurrent alloc&dealloc %zu次，总计花费：%zu ms\n",
            nworks, nworks*rounds*ntimes, malloc_costtime.load() + free_costtime.load());
}
int main()
{
    size_t n = 10000;
    size_t nworks = 4;
    std::cout << "==========================================================" <<
        std::endl;
    BenchmarkConcurrentMalloc(n, nworks, 10);
    std::cout << std::endl << std::endl;
    BenchmarkMalloc(n, nworks, 10);
    std::cout << "==========================================================" <<
        std::endl;
    return 0;
}
