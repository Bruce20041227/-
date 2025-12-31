@echo off
REM 编译RSA程序的批处理脚本

echo ========================================
echo   编译RSA加密解密程序
echo ========================================
echo.

REM 方法1: 如果已安装系统级OpenSSL
echo 尝试使用系统OpenSSL库编译...
gcc -Wall -o RSA.exe RSA.c -lssl -lcrypto -lws2_32 -lgdi32 -lcrypt32

if %ERRORLEVEL% EQU 0 (
    echo.
    echo 编译成功！
    echo 运行程序...
    echo.
    RSA.exe
) else (
    echo.
    echo 编译失败。请确保：
    echo 1. 已安装MinGW或GCC编译器
    echo 2. 已安装OpenSSL库（可以通过以下方式安装）：
    echo    - 下载预编译的OpenSSL for Windows
    echo    - 或使用包管理器: choco install openssl
    echo    - 或使用MSYS2: pacman -S mingw-w64-x86_64-openssl
    echo.
)

pause
