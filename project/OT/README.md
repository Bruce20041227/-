# 基于SM2和SM4的1-out-of-2不经意传输协议

## 编译说明

### 编译所有程序
```bash
mingw32-make all
```

### 分别编译
```bash
mingw32-make test_fixed         # 编译固定测试程序
mingw32-make test_interactive   # 编译交互式测试程序
mingw32-make gui                # 编译GUI程序
```

### 清理
```bash
mingw32-make clean
```

## 运行说明

所有可执行文件都在 `output/` 目录下。

### 1. 固定测试模式 (output/test_fixed.exe)
自动运行两个预设测试：选择0和选择1

**运行方式：**
```bash
mingw32-make run_fixed
# 或直接运行
.\output\test_fixed.exe
```

**特点：**
- 自动测试选择0和选择1两种情况
- 使用内置消息进行测试
- 完整显示协议过程和验证结果
- 适合快速验证协议正确性

### 2. 交互式测试模式 (output/test_interactive.exe)
用户手动输入选择，使用文件中的消息

**运行方式：**
```bash
mingw32-make run_interactive
# 或直接运行
.\output\test_interactive.exe
# 或使用管道
echo 0 | .\output\test_interactive.exe
echo 1 | .\output\test_interactive.exe
```

**特点：**
- 从 sender/message0.txt 和 sender/message1.txt 读取消息
- 用户手动输入选择(0或1)
- 显示完整的协议执行步骤
- 所有数据通过sender/和receiver/文件夹交换
- 适合理解协议实际运行过程

**文件说明：**
- sender/message0.txt - 消息0
- sender/message1.txt - 消息1
- sender/pubkey_A.dat - 发送方公钥A
- sender/encrypted_messages.dat - 加密后的消息
- receiver/pubkey_B.dat - 接收方公钥B
- receiver/received_message.txt - 接收到的消息

### 3. GUI界面模式 (output/ot_gui.exe)
图形化界面，选择文件并执行协议

**运行方式：**
```bash
mingw32-make run_gui
# 或直接运行
.\output\ot_gui.exe
```

**使用步骤：**
1. 点击"浏览..."按钮选择消息0文件
2. 点击"浏览..."按钮选择消息1文件
3. 在"接收方选择"框中输入0或1
4. 点击"运行协议"按钮
5. 查看下方日志区域的协议执行过程

**特点：**
- 友好的图形界面
- 可选择任意文本文件作为消息
- 实时显示协议执行日志
- 一键完成整个OT协议
- 中文正常显示

## 协议说明

### 算法原理
本协议基于椭圆曲线Diffie-Hellman密钥交换实现1-out-of-2不经意传输：

1. **发送方**持有两个消息 m0 和 m1
2. **接收方**有选择位 c ∈ {0, 1}
3. **目标**：接收方获得 m_c，但发送方不知道c的值

### 协议步骤
1. 发送方生成密钥对 (a, A=a·G)
2. 接收方计算 B = b·G + c·A
3. 发送方计算 K0=a·B, K1=a·(B-A)，加密得到 E0, E1
4. 接收方用 K=b·A 解密 E_c

### 安全特性
- ✓ **接收方隐私**：发送方无法知道接收方的选择c
- ✓ **发送方安全**：接收方只能解密一个消息
- ✓ **国密算法**：使用SM2椭圆曲线、SM4对称加密、SM3哈希

### 使用的国密算法
- **SM2**：256位椭圆曲线，用于密钥交换
- **SM4**：128位分组密码，用于消息加密
- **SM3**：256位哈希函数，用于密钥派生

## 项目结构
```
OT/
├── output/          # 可执行文件目录
│   ├── test_fixed.exe
│   ├── test_interactive.exe
│   └── ot_gui.exe
├── src/             # 源文件目录
│   ├── bn.c         # 大数运算
│   ├── EC.c         # 椭圆曲线运算
│   ├── ot.c         # OT协议实现
│   ├── ot_tests.c   # 测试函数
│   ├── ot_gui.c     # GUI界面
│   ├── main_ot.c    # 命令行程序入口
│   ├── random.c     # 随机数生成
│   ├── sm3.c        # SM3哈希
│   └── sm4.c        # SM4加密
├── include/         # 头文件
│   ├── bn.h
│   ├── EC.h
│   ├── ot.h
│   ├── random.h
│   ├── sm2.h
│   ├── sm3.h
│   └── sm4.h
├── sender/          # 发送方数据
│   ├── message0.txt
│   └── message1.txt
├── receiver/        # 接收方数据
└── makefile         # 编译配置
```

## 示例输出

### 固定测试模式输出示例
```
╔═══════════════════════════════════════════════════════════════╗
║  基于SM2和SM4的1-out-of-2不经意传输协议 (OT Protocol)        ║
╚═══════════════════════════════════════════════════════════════╝

========== 测试1: 接收方选择消息0 ==========
原始消息 0: m0: Fu Chengyang : 2024302182027
原始消息 1: m1: Fu Chengyang : 2024302182027
接收方选择: 0 (想要获取消息0)
...
✓ 接收方成功获取消息0!
```

### 交互式测试模式输出示例
```
╔═══════════════════════════════════════════════════════════════╗
║  基于SM2和SM4的1-out-of-2不经意传输协议                      ║
╚═══════════════════════════════════════════════════════════════╝

===== 步骤1: 发送方读取消息文件 =====
[发送方持有] 消息0: 消息0: Fu Chengyang的密钥是2024302182027
[发送方持有] 消息1: 消息1: Fu Chengyang的密码是XYZ789

===== 步骤4: 接收方输入选择 =====
请输入您的选择 (0 或 1): 1
...
✓ 验证成功! 接收方正确获取了消息1
```

## 开发者信息
- 课程：密码学实验
- 学生：Fu Chengyang
- 学号：2024302182027
- 实现：1-out-of-2不经意传输协议（基于国密算法）
