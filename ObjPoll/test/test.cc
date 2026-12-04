#include "../ObjPool.hpp"
#include <vector>

#include <chrono>
#include <gtest/gtest.h>

struct TreeNode
{
    int val;
    TreeNode* left;
    TreeNode* right;
};

TEST(ObjPoll, Once_New_Delete)
{
    ObjPool<TreeNode> pool;
    auto ptr = pool.New();
    pool.Delete(ptr);
}

TEST(ObjPool, Many_New_Delete)
{
    ObjPool<TreeNode> pool;
    const int N = 1000;
    std::vector<TreeNode*> v;
    for(int i = 0; i < N; ++i)
        v.push_back(pool.New());
    for(int i = 0; i < N; ++i)
        pool.Delete(v[i]);
}

TEST(ObjPool, Speed)
{
    // 申请释放的轮次
    size_t Rounds = 3;
    // 每轮申请释放多少次
    const size_t N = 100000;
    auto begin1 = std::chrono::steady_clock::now();
    std::vector<TreeNode*> v1;
    v1.reserve(N);
    for (size_t j = 0; j < Rounds; ++j)
    {
        for (int i = 0; i < N; ++i)
        {
            v1.push_back(new TreeNode);
        }
        for (int i = 0; i < N; ++i)
        {
            delete v1[i];
        }
        v1.clear();
    }
    auto end1 = std::chrono::steady_clock::now();


    ObjPool<TreeNode> TNPool;
    std::vector<TreeNode*> v2;
    auto begin2 = std::chrono::steady_clock::now();
    v2.reserve(N);
    for (size_t j = 0; j < Rounds; ++j)
    {
        for (int i = 0; i < N; ++i)
        {
            v2.push_back(TNPool.New());
        }
        for (int i = 0; i < 100000; ++i)
        {
            TNPool.Delete(v2[i]);
        }
        v2.clear();
    }
    auto end2 = std::chrono::steady_clock::now();
    std::cout <<"new cost time:" << std::chrono::duration_cast<std::chrono::microseconds>(end1 - begin1).count() << std::endl;
    std::cout <<"object pool cost time:" << std::chrono::duration_cast<std::chrono::microseconds>(end2 - begin2).count() << std::endl;
}

int main(int argc, char* argv[])
{
    testing::InitGoogleTest();
    return RUN_ALL_TESTS();
}
