# 编译器
CC = gcc

# 编译选项
CFLAGS = -Wall -Wextra -std=c11 -I./ -O2

# 源文件
SRCS = bn.c homework_sm2.c

# 目标文件存放目录
OBJ_DIR = output

# 目标文件（带路径）
OBJS = $(patsubst %.c, $(OBJ_DIR)/%.o, $(SRCS))

# 可执行文件
TARGET = sm2_signature.exe

# 默认目标
all: $(OBJ_DIR) $(TARGET)

# 创建output目录（如果不存在）
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# 链接生成可执行文件
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

# 编译源文件到output目录
$(OBJ_DIR)/%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# 清理编译产物
clean:
	rm -rf $(OBJ_DIR) $(TARGET)
	# Windows系统使用: 
	# rmdir /s /q $(OBJ_DIR)
	# del /q $(TARGET)

# 运行程序
run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run $(OBJ_DIR)