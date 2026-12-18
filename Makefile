# 编译器与编译选项
CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -I./src
AR       := ar
ARFLAGS  := rcs

# 输出目录
OUT_DIR      := output
OUT_LIB_DIR  := $(OUT_DIR)/lib
OUT_INC_DIR  := $(OUT_DIR)/include

# 静态库名称
TARGET   := $(OUT_LIB_DIR)/libmempool.a

# 源文件与目标文件
SRCS := \
    src/CentralCache.cpp \
    src/Common.cpp \
    src/ConcurrenPool.cpp \
    src/PageCache.cpp \
    src/ThreadCache.cpp

OBJS := $(SRCS:.cpp=.o)

# 头文件
HEADERS := $(wildcard src/*.h src/*.hpp)

# 默认目标
all: dirs $(TARGET) headers

# 创建输出目录
dirs:
	mkdir -p $(OUT_LIB_DIR) $(OUT_INC_DIR)

# 链接静态库
$(TARGET): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

# 编译每个 .cpp 为 .o
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 拷贝头文件到 output/include
headers: dirs
	cp -f $(HEADERS) $(OUT_INC_DIR)/

# 清理编译产物
clean:
	rm -f $(OBJS) $(TARGET)
	rm -rf $(OUT_DIR)

.PHONY: all clean dirs headers
