#include "../ThreadCache.h"
#include <gtest/gtest.h>
#include <thread>


TEST(ThreadCache, Multithread)
{
    std::thread t1([]()
            {
            pThreadCache = new ThreadCache;
            std::cout << "t1:" << pThreadCache << std::endl;
            });
    std::thread t2([]()
            {
            std::cout << "t2(before):" << pThreadCache << std::endl;
            pThreadCache = new ThreadCache;
            std::cout << "t2(after):" << pThreadCache << std::endl;
            });

    t1.join();
    t2.join();
}

int main(int argc, char* argv[])
{
    testing::InitGoogleTest();
    return RUN_ALL_TESTS();
}
