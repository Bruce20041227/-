# SM2 数字签名系统

基于国密SM2算法的数字签名与验签系统。

## 编译

使用 mingw32-make 编译：

```bash
# 编译测试程序
mingw32-make test

# 编译GUI程序
mingw32-make gui

# 编译所有程序
mingw32-make all

# 清理编译文件
mingw32-make clean
```

## 运行

测试程序：
```bash
.\output\sm2_test.exe
```

GUI程序：
```bash
.\output\sm2_gui.exe
```

## 测试说明

程序会读取docs目录下的文件进行测试：

1. 程序从 doc_to_sign.txt 读取消息并生成签名，保存到 sig1.dat
2. 程序从 doc_to_ver.txt 读取待验证消息
3. 用户选择使用哪个签名文件（sig1.dat 或 sig2.dat）
4. 程序验证签名并显示结果

### docs目录文件

- doc_to_sign.txt - 待签名的原始消息
- doc_to_ver.txt - 用于验证的消息（与doc_to_sign.txt内容相同时验证会成功）
- sig1.dat - 程序自动生成的签名文件
- sig2.dat - 预设的签名文件（用于测试不匹配情况）

### 测试方式

选择1（sig1.dat）：如果两个txt文件内容相同，验证成功；内容不同，验证失败
选择2（sig2.dat）：使用预设签名验证，通常会失败（签名不匹配）

## 修改测试

修改 src/test_sm2.c 可以自定义测试流程。修改 docs 目录下的txt文件可以测试不同的消息内容。
