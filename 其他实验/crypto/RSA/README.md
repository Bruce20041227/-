# RSA加密解密程序

基于OpenSSL库实现的RSA公钥加密/私钥解密演示程序。

## 功能特性

- ✅ 生成2048位RSA密钥对（使用大素数）
- ✅ 显示完整的密钥信息（模数n、公钥指数e、私钥指数d）
- ✅ 保存公钥和私钥到PEM格式文件
- ✅ 使用公钥加密明文消息 "plaintext"
- ✅ 使用私钥解密密文
- ✅ 验证加解密的正确性

## 编译说明

### 方法1: 使用批处理脚本（推荐）
```bash
compile.bat
```

### 方法2: 手动编译
```bash
gcc -Wall -o RSA.exe RSA.c -lssl -lcrypto -lws2_32 -lgdi32 -lcrypt32
```

### 方法3: 使用Makefile
```bash
make
make run
```

## 运行程序

编译成功后，直接运行：
```bash
.\RSA.exe
```

## 输出文件

程序运行后会生成：
- `public_key.pem` - RSA公钥文件
- `private_key.pem` - RSA私钥文件

## 依赖要求

- GCC编译器（MinGW或MSYS2）
- OpenSSL库（libssl, libcrypto）

### 安装OpenSSL（如果尚未安装）

#### 使用Chocolatey
```powershell
choco install openssl
```

#### 使用MSYS2
```bash
pacman -S mingw-w64-x86_64-openssl
```

#### 手动下载
访问 https://slproweb.com/products/Win32OpenSSL.html 下载预编译版本

## 程序输出示例

```
========================================
  RSA加密解密演示程序
========================================

=== 开始生成RSA密钥对 ===
密钥长度: 2048 bits
正在生成大素数并构建RSA密钥...
密钥对生成成功！

=== RSA密钥信息 ===
模数 n: [大素数...]
公钥指数 e: 10001
私钥指数 d: [私钥...]

公钥已保存到: public_key.pem
私钥已保存到: private_key.pem

=== 加密过程 ===
明文消息: "plaintext"
明文长度: 9 bytes
加密成功！
密文 (256 bytes): [十六进制数据...]

=== 解密过程 ===
解密成功！
解密后的明文: "plaintext"
解密后长度: 9 bytes

=== 验证结果 ===
✓ 验证成功：解密后的明文与原始明文一致！

========================================
  程序执行完毕
========================================
```

## 技术说明

- **密钥长度**: 2048位（满足当前安全标准）
- **填充方案**: RSA_PKCS1_OAEP_PADDING（最优非对称加密填充）
- **公钥指数**: 65537（常用的Fermat素数F4）
- **加密算法**: RSA公钥加密
- **解密算法**: RSA私钥解密

## 代码结构

- `generate_rsa_keypair()` - 生成RSA密钥对
- `print_rsa_key_info()` - 显示密钥信息
- `rsa_public_encrypt()` - 公钥加密
- `rsa_private_decrypt()` - 私钥解密
- `save_keys_to_files()` - 保存密钥到文件
- `print_hex()` - 十六进制格式化输出
