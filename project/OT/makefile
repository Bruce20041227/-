# 编译器
CC = gcc

# 编译选项
CFLAGS = -Wall -Wextra -std=c11 -I./include -O2
CFLAGS_GUI = -Wall -Wextra -std=c11 -I./include -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8

# 链接库
LDFLAGS = -ladvapi32
LDFLAGS_GUI = -lgdi32 -ladvapi32 -lcomdlg32

# 源文件目录
SRC_DIR = src

# 源文件
SRCS_OT = $(SRC_DIR)/bn.c $(SRC_DIR)/EC.c $(SRC_DIR)/random.c $(SRC_DIR)/sm3.c $(SRC_DIR)/sm4.c $(SRC_DIR)/ot.c $(SRC_DIR)/ot_tests.c $(SRC_DIR)/main_ot.c
SRCS_GUI = $(SRC_DIR)/bn.c $(SRC_DIR)/EC.c $(SRC_DIR)/random.c $(SRC_DIR)/sm3.c $(SRC_DIR)/sm4.c $(SRC_DIR)/ot.c $(SRC_DIR)/ot_gui.c

# 输出目录
OUTPUT_DIR = output

# 可执行文件
TARGET_TEST_FIXED = $(OUTPUT_DIR)/test_fixed.exe
TARGET_TEST_INTERACTIVE = $(OUTPUT_DIR)/test_interactive.exe
TARGET_GUI = $(OUTPUT_DIR)/ot_gui.exe

# 默认目标：编译所有程序
all: $(OUTPUT_DIR) $(TARGET_TEST_FIXED) $(TARGET_TEST_INTERACTIVE) $(TARGET_GUI)

# 创建输出目录
$(OUTPUT_DIR):
	if not exist $(OUTPUT_DIR) mkdir $(OUTPUT_DIR)

# 编译固定测试程序 (自动测试choice=0和choice=1)
test_fixed: $(OUTPUT_DIR) $(TARGET_TEST_FIXED)

$(TARGET_TEST_FIXED): $(SRCS_OT)
	$(CC) $(CFLAGS) -DTEST_MODE -o $(TARGET_TEST_FIXED) $(SRCS_OT) $(LDFLAGS)

# 编译交互式测试程序 (用户输入选择)
test_interactive: $(OUTPUT_DIR) $(TARGET_TEST_INTERACTIVE)

$(TARGET_TEST_INTERACTIVE): $(SRCS_OT)
	$(CC) $(CFLAGS) -o $(TARGET_TEST_INTERACTIVE) $(SRCS_OT) $(LDFLAGS)

# 编译GUI程序
gui: $(OUTPUT_DIR) $(TARGET_GUI)

$(TARGET_GUI): $(SRCS_GUI)
	$(CC) $(CFLAGS_GUI) -mwindows -o $(TARGET_GUI) $(SRCS_GUI) $(LDFLAGS_GUI)

# 清理编译产物
clean:
	if exist $(OUTPUT_DIR) rmdir /s /q $(OUTPUT_DIR)
	if exist sender rmdir /s /q sender
	if exist receiver rmdir /s /q receiver

# 运行测试
run_fixed: $(TARGET_TEST_FIXED)
	@$(TARGET_TEST_FIXED)

run_interactive: $(TARGET_TEST_INTERACTIVE)
	@$(TARGET_TEST_INTERACTIVE)

run_gui: $(TARGET_GUI)
	@cmd /c start "" "$(TARGET_GUI)"

.PHONY: all test_fixed test_interactive gui clean run_fixed run_interactive run_gui
