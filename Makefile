# Makefile - 放在项目根目录
CXX := g++
CXXFLAGS := -std=c++17 -O2 -g -Wall -Wextra
INCLUDES := -I. -Itest

# 源文件
COMMON_SRCS := CentralCache.cpp Common.cpp ConcurrenPool.cpp PageCache.cpp ThreadCache.cpp
BENCHMARK_SRC := test/Benchmark.cc

# 目标可执行文件
TARGET := test/BenchmarkTest

# 目标文件
OBJS := $(COMMON_SRCS:.cpp=.o) $(BENCHMARK_SRC:.cc=.o)

# 头文件依赖（所有 .h/.hpp 变更都会触发重新编译）
HEADERS := $(wildcard *.h *.hpp)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

# .cpp 编译规则
%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# .cc 编译规则（test 目录下）
%.o: %.cc $(HEADERS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

test: $(TARGET)
	./$(TARGET)
