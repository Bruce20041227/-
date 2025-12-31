#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <string.h>
#include "ot.h"

// 控件ID定义
#define IDC_EDIT_FILE0          1001
#define IDC_EDIT_FILE1          1002
#define IDC_BTN_BROWSE0         1003
#define IDC_BTN_BROWSE1         1004
#define IDC_EDIT_CHOICE         1005
#define IDC_BTN_RUN             1006
#define IDC_EDIT_LOG            1007

// 全局变量
HWND hWndMain;
HWND hEditFile0, hEditFile1, hEditChoice, hEditLog;
HWND hBtnBrowse0, hBtnBrowse1, hBtnRun;

wchar_t g_file0_path[MAX_PATH] = L"";
wchar_t g_file1_path[MAX_PATH] = L"";

// 函数声明
void write_data_to_file(const char* filename, const uint8_t* buffer, size_t len);
int read_data_from_file(const char* filename, uint8_t* buffer, size_t len);
void point_to_bytes(const Point* point, uint8_t* buffer);
Point* bytes_to_point(const uint8_t* buffer);
void AppendLog(const char* text);

// 日志输出函数
void AppendLog(const char* text) {
    // 转换UTF-8到宽字符
    int wlen = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    wchar_t* wtext = (wchar_t*)malloc(wlen * sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, text, -1, wtext, wlen);
    
    int len = GetWindowTextLengthW(hEditLog);
    SendMessageW(hEditLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageW(hEditLog, EM_REPLACESEL, 0, (LPARAM)wtext);
    SendMessageW(hEditLog, EM_REPLACESEL, 0, (LPARAM)L"\r\n");
    
    free(wtext);
}

// 浏览文件对话框
void BrowseFile(int fileIndex) {
    OPENFILENAMEW ofn = {0};
    wchar_t szFile[MAX_PATH] = L"";
    
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWndMain;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"文本文件\0*.txt\0所有文件\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    
    if (GetOpenFileNameW(&ofn)) {
        if (fileIndex == 0) {
            wcscpy(g_file0_path, szFile);
            SetWindowTextW(hEditFile0, szFile);
        } else {
            wcscpy(g_file1_path, szFile);
            SetWindowTextW(hEditFile1, szFile);
        }
    }
}

// 运行OT协议
void RunProtocol() {
    if (wcslen(g_file0_path) == 0 || wcslen(g_file1_path) == 0) {
        MessageBoxW(hWndMain, L"请选择两个消息文件!", L"错误", MB_OK | MB_ICONERROR);
        return;
    }
    
    wchar_t wChoice[10];
    GetWindowTextW(hEditChoice, wChoice, 10);
    char choiceStr[10];
    WideCharToMultiByte(CP_UTF8, 0, wChoice, -1, choiceStr, 10, NULL, NULL);
    
    int choice = atoi(choiceStr);
    if (choice != 0 && choice != 1) {
        MessageBoxW(hWndMain, L"选择必须是0或1!", L"错误", MB_OK | MB_ICONERROR);
        return;
    }
    
    SetWindowTextW(hEditLog, L"");
    AppendLog("========================================");
    AppendLog("开始执行1-out-of-2不经意传输协议");
    AppendLog("========================================");
    AppendLog("");
    
    random_init();
    
    AppendLog("步骤1: 读取消息文件");
    uint8_t m0[64] = {0};
    uint8_t m1[64] = {0};
    
    FILE* f0 = _wfopen(g_file0_path, L"rb");
    if (!f0) {
        AppendLog("[错误] 无法打开消息0文件");
        return;
    }
    size_t len0 = fread(m0, 1, 63, f0);
    m0[len0] = '\0';
    fclose(f0);
    
    FILE* f1 = _wfopen(g_file1_path, L"rb");
    if (!f1) {
        AppendLog("[错误] 无法打开消息1文件");
        return;
    }
    size_t len1 = fread(m1, 1, 63, f1);
    m1[len1] = '\0';
    fclose(f1);
    
    char log[256];
    sprintf(log, "  消息0: %s", m0);
    AppendLog(log);
    sprintf(log, "  消息1: %s", m1);
    AppendLog(log);
    sprintf(log, "  接收方选择: %d", choice);
    AppendLog(log);
    AppendLog("");
    
    AppendLog("步骤2: 初始化协议");
    OT_Sender* sender = ot_sender_init(m0, m1, 64);
    OT_Receiver* receiver = ot_receiver_init(choice);
    AppendLog("  发送方初始化完成");
    AppendLog("  接收方初始化完成");
    AppendLog("");
    
    AppendLog("步骤3: 发送方生成密钥对(a, A)");
    ot_sender_generate_keys(sender);
    AppendLog("  私钥a和公钥A已生成");
    AppendLog("");
    
    AppendLog("步骤4: 传输公钥A [发送方→接收方]");
    uint8_t buffer_A[64];
    point_to_bytes(sender->A, buffer_A);
    Point* received_A = bytes_to_point(buffer_A);
    AppendLog("  公钥A传输完成 (64字节)");
    AppendLog("");
    
    AppendLog("步骤5: 接收方生成密钥对(b, B)");
    ot_receiver_generate_keys(receiver, received_A);
    sprintf(log, "  B = b·G + %d·A (隐藏了选择信息)", choice);
    AppendLog(log);
    AppendLog("");
    
    AppendLog("步骤6: 传输公钥B [接收方→发送方]");
    uint8_t buffer_B[64];
    point_to_bytes(receiver->B, buffer_B);
    Point* received_B = bytes_to_point(buffer_B);
    AppendLog("  公钥B传输完成 (64字节)");
    AppendLog("");
    
    AppendLog("步骤7: 发送方加密消息");
    size_t encrypted_len = ((64 + 15) / 16) * 16;
    uint8_t* encrypted_m0 = (uint8_t*)malloc(encrypted_len);
    uint8_t* encrypted_m1 = (uint8_t*)malloc(encrypted_len);
    
    ot_sender_encrypt_messages(sender, received_B, encrypted_m0, encrypted_m1);
    AppendLog("  K0 = a·B");
    AppendLog("  K1 = a·(B-A)");
    AppendLog("  E0 = SM4_K0(消息0)");
    AppendLog("  E1 = SM4_K1(消息1)");
    AppendLog("");
    
    sprintf(log, "步骤8: 传输加密消息 [发送方→接收方] (%zu字节)", encrypted_len * 2);
    AppendLog(log);
    AppendLog("  (E0, E1)传输完成");
    AppendLog("");
    
    AppendLog("步骤9: 接收方解密");
    sprintf(log, "  K = b·A (只能解密消息%d)", choice);
    AppendLog(log);
    
    ot_receiver_decrypt_message(receiver, received_A, encrypted_m0, encrypted_m1);
    AppendLog("");
    
    AppendLog("========================================");
    AppendLog("协议执行完成!");
    AppendLog("========================================");
    sprintf(log, "接收到的消息: %s", receiver->received_msg);
    AppendLog(log);
    AppendLog("");
    
    uint8_t* expected = (choice == 0) ? m0 : m1;
    if (memcmp(receiver->received_msg, expected, 64) == 0) {
        AppendLog("✓ 验证成功!");
    } else {
        AppendLog("✗ 验证失败!");
    }
    AppendLog("");
    AppendLog("协议特性:");
    AppendLog("  ✓ 接收方隐私: 发送方不知道接收方的选择");
    AppendLog("  ✓ 发送方安全: 接收方只能获得一个消息");
    AppendLog("  ✓ 国密算法: SM2椭圆曲线 + SM4加密 + SM3哈希");
    
    free(encrypted_m0);
    free(encrypted_m1);
    destroy_point(received_A);
    destroy_point(received_B);
    ot_sender_destroy(sender);
    ot_receiver_destroy(receiver);
}

void point_to_bytes(const Point* point, uint8_t* buffer) {
    for (int i = 0; i < 32; i++) {
        buffer[i] = (point->x->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
        buffer[32 + i] = (point->y->data[7 - i/4] >> (8 * (3 - i%4))) & 0xFF;
    }
}

Point* bytes_to_point(const uint8_t* buffer) {
    Point* point = create_point();
    char hex[65];
    for (int i = 0; i < 32; i++) {
        sprintf(hex + i*2, "%02x", buffer[i]);
    }
    hex[64] = '\0';
    bn_set_hex(point->x, hex);
    
    for (int i = 0; i < 32; i++) {
        sprintf(hex + i*2, "%02x", buffer[32 + i]);
    }
    hex[64] = '\0';
    bn_set_hex(point->y, hex);
    return point;
}

void write_data_to_file(const char* filename, const uint8_t* buffer, size_t len) {
    FILE* f = fopen(filename, "wb");
    if (f) {
        fwrite(buffer, 1, len, f);
        fclose(f);
    }
}

int read_data_from_file(const char* filename, uint8_t* buffer, size_t len) {
    FILE* f = fopen(filename, "rb");
    if (!f) return -1;
    size_t read_len = fread(buffer, 1, len, f);
    fclose(f);
    return read_len;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // 创建字体
            HFONT hFont = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
            
            // 消息0文件
            CreateWindowW(L"STATIC", L"消息0文件:", WS_CHILD | WS_VISIBLE,
                10, 15, 100, 25, hwnd, NULL, NULL, NULL);
            
            hEditFile0 = CreateWindowW(L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_READONLY,
                120, 15, 500, 25, hwnd, (HMENU)IDC_EDIT_FILE0, NULL, NULL);
            SendMessage(hEditFile0, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            hBtnBrowse0 = CreateWindowW(L"BUTTON", L"浏览...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                630, 15, 80, 25, hwnd, (HMENU)IDC_BTN_BROWSE0, NULL, NULL);
            SendMessage(hBtnBrowse0, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            // 消息1文件
            CreateWindowW(L"STATIC", L"消息1文件:", WS_CHILD | WS_VISIBLE,
                10, 50, 100, 25, hwnd, NULL, NULL, NULL);
            
            hEditFile1 = CreateWindowW(L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_READONLY,
                120, 50, 500, 25, hwnd, (HMENU)IDC_EDIT_FILE1, NULL, NULL);
            SendMessage(hEditFile1, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            hBtnBrowse1 = CreateWindowW(L"BUTTON", L"浏览...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                630, 50, 80, 25, hwnd, (HMENU)IDC_BTN_BROWSE1, NULL, NULL);
            SendMessage(hBtnBrowse1, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            // 选择
            CreateWindowW(L"STATIC", L"接收方选择 (0或1):", WS_CHILD | WS_VISIBLE,
                10, 85, 150, 25, hwnd, NULL, NULL, NULL);
            
            hEditChoice = CreateWindowW(L"EDIT", L"0",
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                170, 85, 50, 25, hwnd, (HMENU)IDC_EDIT_CHOICE, NULL, NULL);
            SendMessage(hEditChoice, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            // 运行按钮
            hBtnRun = CreateWindowW(L"BUTTON", L"运行协议", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                240, 82, 120, 30, hwnd, (HMENU)IDC_BTN_RUN, NULL, NULL);
            SendMessage(hBtnRun, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            // 日志区域
            CreateWindowW(L"STATIC", L"执行日志:", WS_CHILD | WS_VISIBLE,
                10, 125, 100, 25, hwnd, NULL, NULL, NULL);
            
            hEditLog = CreateWindowW(L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                10, 150, 760, 390, hwnd, (HMENU)IDC_EDIT_LOG, NULL, NULL);
            SendMessage(hEditLog, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            AppendLog("欢迎使用1-out-of-2不经意传输协议演示程序");
            AppendLog("请选择两个消息文件，输入选择(0或1)，然后点击运行协议");
            break;
        }
        
        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            switch (wmId) {
                case IDC_BTN_BROWSE0:
                    BrowseFile(0);
                    break;
                case IDC_BTN_BROWSE1:
                    BrowseFile(1);
                    break;
                case IDC_BTN_RUN:
                    RunProtocol();
                    break;
            }
            break;
        }
        
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// 日志回调
int default_printf(const char* fmt, ...) {
    return 0;
}

int (*sm2_log_printf)(const char* fmt, ...) = default_printf;

// 程序入口
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"OTProtocolClass";
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    
    if (!RegisterClassExW(&wc)) {
        MessageBoxW(NULL, L"窗口注册失败!", L"错误", MB_ICONERROR | MB_OK);
        return 0;
    }
    
    hWndMain = CreateWindowExW(
        0,
        L"OTProtocolClass",
        L"基于SM2和SM4的1-out-of-2不经意传输协议",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
        NULL, NULL, hInstance, NULL);
    
    if (!hWndMain) {
        MessageBoxW(NULL, L"窗口创建失败!", L"错误", MB_ICONERROR | MB_OK);
        return 0;
    }
    
    ShowWindow(hWndMain, nCmdShow);
    UpdateWindow(hWndMain);
    
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return msg.wParam;
}
