#include "../ThreadCache.h"
#include "../ConcurrenPool.h"
#include <chrono>
#include <vector>
#include <gtest/gtest.h>
#include <thread>

struct TreeNode
{
    TreeNode()
        :_val(0)
        ,_left(nullptr)
        ,_right(nullptr)
    {  }

    int _val;
    TreeNode* _left;
    TreeNode* _right;
};


TEST(ThreadCache, DISABLED_Multithread)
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

TEST(ALLOCATE, DISABLED_Allocate)
{
    pThreadCache = new ThreadCache;
    pThreadCache->Allocate(1);
    pThreadCache->Allocate(2);
    int* int_ptr = (int*)pThreadCache->Allocate(sizeof(int));
    *int_ptr = 0x3f3f3f3f;
    ASSERT_TRUE(int_ptr);
    ASSERT_EQ(*int_ptr, 0x3f3f3f3f);

    TreeNode* node_ptr = (TreeNode*)pThreadCache->Allocate(sizeof(TreeNode));
    ASSERT_TRUE(node_ptr);
    ASSERT_EQ(node_ptr->_val, 0);
    ASSERT_EQ(node_ptr->_left, nullptr);
    ASSERT_EQ(node_ptr->_right, nullptr);
}

TEST(DEALLOCATE, DiSABLED_Deallocate)
{
    pThreadCache = new ThreadCache;
    void* ptr1 = pThreadCache->Allocate(6);
    void* ptr2 = pThreadCache->Allocate(6);
    void* ptr3 = pThreadCache->Allocate(6);
    void* ptr4 = pThreadCache->Allocate(6);
    void* ptr5 = pThreadCache->Allocate(6);
    void* ptr6 = pThreadCache->Allocate(6);
    void* ptr7 = pThreadCache->Allocate(6);
    void* ptr8 = pThreadCache->Allocate(6);

    pThreadCache->Deallocate(ptr1, 6);
    pThreadCache->Deallocate(ptr2, 6);
    pThreadCache->Deallocate(ptr3, 6);
    pThreadCache->Deallocate(ptr4, 6);
    pThreadCache->Deallocate(ptr5, 6);
    pThreadCache->Deallocate(ptr6, 6);
    pThreadCache->Deallocate(ptr7, 6);
    pThreadCache->Deallocate(ptr8, 6);

}



void func()
{
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    std::vector<void*> v;
    for(int i = 0; i < 100; ++i)
    {
        v.push_back(Allocate(i + 1));
    }
    for(int i = 0; i < 100; ++i)
    {
        DeAllocate(v[i]);
    }
}
TEST(POLL, ConcurrentPool)
{
    func();
}

TEST(POLL, MultiThread)
{
    std::thread t1(func);
    std::thread t2(func);
    std::thread t3(func);

    t1.join();
    t2.join();
    t3.join();
}

TEST(POLL, BigMemory)
{
    Allocate(31 << PAGE_SHIFT);
    Allocate(32 << PAGE_SHIFT);
    Allocate(33 << PAGE_SHIFT);
    Allocate(128 << PAGE_SHIFT);
    Allocate(129 << PAGE_SHIFT);
}

int main(int argc, char* argv[])
{
    testing::InitGoogleTest();
    return RUN_ALL_TESTS();
}
