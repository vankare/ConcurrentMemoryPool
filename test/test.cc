#include "../ThreadCache.h"
#include <gtest/gtest.h>
#include <thread>

struct TreeNode
{
    TreeNode()
        :_val(0)
        ,_left(nullptr)
        ,_right(nullptr)
    {  }

    TreeNode* _left;
    TreeNode* _right;
    int _val;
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

TEST(ALLOCATE, test1)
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

int main(int argc, char* argv[])
{
    testing::InitGoogleTest();
    return RUN_ALL_TESTS();
}
