# 编译器
CC = gcc

# 目录定义
SRC_DIR = src
INC_DIR = include
OUT_DIR = output

# 编译选项
CFLAGS = -Wall -Wextra -std=c11 -I$(INC_DIR) -O2
CFLAGS_UI = -Wall -Wextra -std=c11 -I$(INC_DIR) -municode -mwindows -O2

# 链接库
LDFLAGS_CMD = -ladvapi32
LDFLAGS_UI = -ladvapi32 -lgdi32 -lcomdlg32

# 源文件
SRCS_CMD = $(SRC_DIR)/bn.c $(SRC_DIR)/EC.c $(SRC_DIR)/sm2.c $(SRC_DIR)/random.c $(SRC_DIR)/sm3.c $(SRC_DIR)/sm2_file.c $(SRC_DIR)/test_sm2.c $(SRC_DIR)/main.c
SRCS_UI = $(SRC_DIR)/bn.c $(SRC_DIR)/EC.c $(SRC_DIR)/sm2.c $(SRC_DIR)/random.c $(SRC_DIR)/sm3.c $(SRC_DIR)/sm2_file.c $(SRC_DIR)/sm2_ui.c

# 可执行文件
TARGET_CMD = $(OUT_DIR)/sm2_test.exe
TARGET_UI = $(OUT_DIR)/sm2_gui.exe

# 默认目标：编译所有程序
all: $(TARGET_CMD) $(TARGET_UI)

# 编译运行测试程序（命令行）
test: $(TARGET_CMD)

$(TARGET_CMD): $(SRCS_CMD)
	@if not exist $(OUT_DIR) mkdir $(OUT_DIR)
	$(CC) $(CFLAGS) -o $@ $(SRCS_CMD) $(LDFLAGS_CMD)
	
# 编译GUI程序
gui: $(TARGET_UI)

$(TARGET_UI): $(SRCS_UI)
	@if not exist $(OUT_DIR) mkdir $(OUT_DIR)
	$(CC) $(CFLAGS_UI) -o $@ $(SRCS_UI) $(LDFLAGS_UI)
	

# 清理编译产物
clean:
	@if exist $(OUT_DIR)\*.exe del /q $(OUT_DIR)\*.exe
	@if exist $(OUT_DIR) rmdir /s /q $(OUT_DIR)
	

# 运行测试程序
run-test: $(TARGET_CMD)
	
	$(TARGET_CMD)

# 运行GUI程序
run-gui: $(TARGET_UI)
	
	start $(TARGET_UI)

.PHONY: all test gui clean run-test run-gui