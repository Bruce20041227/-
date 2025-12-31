#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include "sm2.h"
#include "sm2_file.h"
#include "random.h"

#pragma comment(lib, "comctl32.lib")

// 控件ID定义
#define IDC_RADIO_SIGN 101
#define IDC_RADIO_VERIFY 102
#define IDC_EDIT_MESSAGE_FILE 103
#define IDC_EDIT_SIG_FILE 104
#define IDC_EDIT_USER_ID 105
#define IDC_BTN_BROWSE_MSG 106
#define IDC_BTN_BROWSE_SIG 107
#define IDC_BTN_EXECUTE 108
#define IDC_EDIT_LOG 109
#define IDC_BTN_CLEAR_LOG 110
#define IDC_STATIC_RESULT 111
#define IDC_EDIT_PRIVKEY_FILE 112
#define IDC_EDIT_PUBKEY_FILE 113
#define IDC_BTN_BROWSE_PRIVKEY 114
#define IDC_BTN_BROWSE_PUBKEY 115
#define IDC_BTN_REFRESH 116

// 全局变量
HWND hMainWnd;
HWND hRadioSign, hRadioVerify;
HWND hEditMessageFile, hEditSigFile, hEditUserId;
HWND hEditPrivkeyFile, hEditPubkeyFile;
HWND hBtnBrowseMsg, hBtnBrowseSig, hBtnBrowsePrivkey, hBtnBrowsePubkey;
HWND hBtnExecute, hBtnClearLog, hBtnRefresh;
HWND hEditLog;
HWND hStaticResult;

// 验签结果状态：0-未验签, 1-成功, 2-失败
int verifyResultStatus = 0;

// 日志缓冲区
wchar_t logBuffer[65536] = {0};
size_t logBufferLen = 0;

// 添加日志函数
void AppendLog(const char* text) {
    // 将UTF-8转换为宽字符
    int wlen = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    if (wlen <= 0) return;
    
    wchar_t* wtext = (wchar_t*)malloc(wlen * sizeof(wchar_t));
    if (!wtext) return;
    
    MultiByteToWideChar(CP_UTF8, 0, text, -1, wtext, wlen);
    
    // 检查缓冲区空间
    size_t newLen = logBufferLen + wlen - 1; // -1 因为不包括null终止符
    if (newLen >= 65535) {
        // 缓冲区满，清空一半
        logBufferLen = 32768;
        logBuffer[logBufferLen] = L'\0';
    }
    
    // 使用指针直接拼接，而不是wcscat
    wcscpy(logBuffer + logBufferLen, wtext);
    logBufferLen += wlen - 1;
    
    SetWindowTextW(hEditLog, logBuffer);
    
    free(wtext);
    
    // 滚动到底部
    SendMessage(hEditLog, EM_SETSEL, logBufferLen, logBufferLen);
    SendMessage(hEditLog, EM_SCROLLCARET, 0, 0);
    
    // 处理Windows消息，保持界面响应
    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void ClearLog() {
    logBuffer[0] = L'\0';
    logBufferLen = 0;
    SetWindowTextW(hEditLog, L"");
}

// 重定向printf到日志框
int LogPrintf(const char* format, ...) {
    char buffer[2048];
    va_list args;
    va_start(args, format);
    int ret = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    // 将 \n 替换为 \r\n
    char converted[4096];
    int j = 0;
    for (int i = 0; buffer[i] != '\0' && j < sizeof(converted) - 2; i++) {
        if (buffer[i] == '\n' && (i == 0 || buffer[i-1] != '\r')) {
            converted[j++] = '\r';
            converted[j++] = '\n';
        } else {
            converted[j++] = buffer[i];
        }
    }
    converted[j] = '\0';
    
    // 同时输出到控制台和UI
    fprintf(stderr, "%s", converted);  // 输出到stderr（控制台）
    fflush(stderr);  // 立即刷新
    
    AppendLog(converted);
    return ret;
}

// 浏览文件对话框
void BrowseFile(HWND hEdit, BOOL isOpen, const char* filter, const char* title) {
    OPENFILENAMEA ofn;
    char fileName[MAX_PATH] = "";
    
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hMainWnd;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrInitialDir = "docs";
    
    if (isOpen) {
        if (GetOpenFileNameA(&ofn)) {
            // 保留完整路径
            SetWindowTextA(hEdit, fileName);
        }
    } else {
        ofn.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT;
        if (GetSaveFileNameA(&ofn)) {
            // 保留完整路径
            SetWindowTextA(hEdit, fileName);
        }
    }
}

// Execute signing operation
void ExecuteSign(const char* messageFile, const char* sigFile, const char* userId, const char* privkeyFile, const char* pubkeyFile) {
    // Set log output function pointer
    sm2_log_printf = LogPrintf;
    
    LogPrintf("===== Starting Signing Operation =====\r\n");
    LogPrintf("Message file: %s\r\n", messageFile);
    LogPrintf("Signature file: %s\r\n", sigFile);
    LogPrintf("User ID: %s\r\n", userId);
    LogPrintf("Private key file: %s\r\n", privkeyFile);
    LogPrintf("Public key file: %s\r\n\r\n", pubkeyFile);
    
    // Read message
    uint8_t* message = NULL;
    size_t msg_len = 0;
    
    if (!read_message_from_file(messageFile, &message, &msg_len)) {
        LogPrintf("ERROR: Failed to read message file\r\n");
        return;
    }
    
    LogPrintf("Read message successfully (%zu bytes)\r\n", msg_len);
    LogPrintf("Message content: %.*s\r\n\r\n", (int)msg_len, message);
    
    // 初始化SM2曲线
    EC_Curve curve;
    init_EC_curve(&curve, 
                  SM2_A_HEX,  // a
                  SM2_B_HEX,  // b  
                  SM2_P_HEX,  // p
                  SM2_GX_HEX, // Gx
                  SM2_GY_HEX, // Gy
                  SM2_N_HEX); // n
    
    // 尝试读取私钥文件，如果不存在则自动生成
    BigNum* privkey = bn_create(32);
    Point* pubkey = create_point();
    
    FILE* priv_fp = fopen(privkeyFile, "r");
    if (priv_fp) {
        // 从文件加载私钥
        char hex_privkey[128];
        if (fscanf(priv_fp, "%127s", hex_privkey) == 1) {
            bn_set_hex(privkey, hex_privkey);
            fclose(priv_fp);
            LogPrintf("私钥已从文件加载: %s\r\n\r\n", privkeyFile);
        } else {
            fclose(priv_fp);
            LogPrintf("WARNING: Failed to read private key from file, generating new key\r\n\r\n");
            random_bignum_range(privkey, curve.n);
        }
    } else {
        // 私钥文件不存在，自动生成
        LogPrintf("Private key file not found, generating new key pair\r\n\r\n");
        random_bignum_range(privkey, curve.n);
        
        // 保存私钥到文件
        FILE* save_fp = fopen(privkeyFile, "w");
        if (save_fp) {
            char hex_key[65];
            bn_to_hex(privkey, hex_key, sizeof(hex_key));
            fprintf(save_fp, "%s\n", hex_key);
            fclose(save_fp);
            LogPrintf("New private key saved to %s\r\n\r\n", privkeyFile);
        }
    }
    
    // 计算公钥
    EC_point_mul(pubkey, curve.G, privkey, &curve);
    
    LogPrintf("=== Starting Signing Process ===\r\n");
    LogPrintf("Public key X: ");
    bn_print_hex(pubkey->x);
    LogPrintf("\r\nPublic key Y: ");
    bn_print_hex(pubkey->y);
    LogPrintf("\r\n\r\n");
    
    // 创建消息结构
    msg_convert* msg = create_msg_convert();
    if (!msg) {
        LogPrintf("ERROR: Memory allocation failed\r\n");
        free(message);
        bn_destroy(privkey);
        destroy_point(pubkey);
        destroy_EC_curve(&curve);
        return;
    }
    
    // 复制消息
    msg->message = malloc(msg_len);
    memcpy(msg->message, message, msg_len);
    msg->msg_len = msg_len;
    
    // 复制发送者ID
    msg->sender_id = malloc(strlen(userId) + 1);
    strcpy(msg->sender_id, userId);
    
    // 使用计算出的公钥
    bn_copy(msg->public_key->x, pubkey->x);
    bn_copy(msg->public_key->y, pubkey->y);
    
    // 计算挑战值 e = H(ZA || M)
    BigNum* challenge_e = bn_create(8);
    calculate_challenge_e(challenge_e, message, msg_len, &curve, msg->public_key, userId);
    
    // 生成数字签名
    LogPrintf("Generating digital signature...\r\n");
    sm2_sign(privkey, challenge_e, msg->signature.r, msg->signature.s, &curve);
    
    LogPrintf("Signature generated:\r\n");
    LogPrintf("r: ");
    bn_print_hex(msg->signature.r);
    LogPrintf("\r\ns: ");
    bn_print_hex(msg->signature.s);
    LogPrintf("\r\n\r\n");
    
    // Write signature to file
    if (write_signature_to_file(sigFile, msg)) {
        LogPrintf("\r\nSigning operation completed successfully!\r\n");
        
        // 清空结果显示框（签名操作不显示结果）
        verifyResultStatus = 0;
        SetWindowTextW(hStaticResult, L"");
        InvalidateRect(hStaticResult, NULL, TRUE);
        
        // Save public key to specified file
        FILE* pub_fp = fopen(pubkeyFile, "w");
        if (pub_fp) {
            char hex_x[65], hex_y[65];
            bn_to_hex(msg->public_key->x, hex_x, sizeof(hex_x));
            bn_to_hex(msg->public_key->y, hex_y, sizeof(hex_y));
            fprintf(pub_fp, "%s\n%s\n", hex_x, hex_y);
            fclose(pub_fp);
            LogPrintf("Public key saved to %s\r\n", pubkeyFile);
        } else {
            LogPrintf("WARNING: Failed to save public key file\r\n");
        }
    } else {
        LogPrintf("\r\nERROR: Failed to write signature file\r\n");
    }
    
    LogPrintf("=====================\r\n\r\n");
    
    bn_destroy(challenge_e);
    destroy_msg_convert(msg);
    free(message);
    bn_destroy(privkey);
    destroy_point(pubkey);
    destroy_EC_curve(&curve);
}

// Execute verification operation
void ExecuteVerify(const char* messageFile, const char* sigFile, const char* userId, const char* pubkeyFile) {
    // Set log output function pointer
    sm2_log_printf = LogPrintf;
    
    LogPrintf("===== Starting Verification Operation =====\r\n");
    LogPrintf("Message file: %s\r\n", messageFile);
    LogPrintf("Signature file: %s\r\n", sigFile);
    LogPrintf("User ID: %s\r\n", userId);
    LogPrintf("Public key file: %s\r\n\r\n", pubkeyFile);
    
    // Read message
    uint8_t* message = NULL;
    size_t msg_len = 0;
    
    if (!read_message_from_file(messageFile, &message, &msg_len)) {
        LogPrintf("ERROR: Failed to read message file\r\n");
        return;
    }
    
    LogPrintf("Read message successfully (%zu bytes)\r\n", msg_len);
    LogPrintf("Message content: %.*s\r\n\r\n", (int)msg_len, message);
    
    // Create message structure
    msg_convert* msg = create_msg_convert();
    if (!msg) {
        LogPrintf("ERROR: Memory allocation failed\r\n");
        free(message);
        return;
    }
    
    // Set user ID
    msg->sender_id = malloc(strlen(userId) + 1);
    if (msg->sender_id) {
        strcpy(msg->sender_id, userId);
    }
    
    // Read public key from specified file
    FILE* pub_fp = fopen(pubkeyFile, "r");
    if (!pub_fp) {
        LogPrintf("ERROR: Cannot open public key file %s\r\n", pubkeyFile);
        free(message);
        destroy_msg_convert(msg);
        return;
    }
    
    char hex_x[128], hex_y[128];
    if (fscanf(pub_fp, "%127s\n%127s", hex_x, hex_y) != 2) {
        LogPrintf("ERROR: Failed to read public key from file\r\n");
        fclose(pub_fp);
        free(message);
        destroy_msg_convert(msg);
        return;
    }
    fclose(pub_fp);
    
    LogPrintf("公钥已从文件加载: %s\r\n", pubkeyFile);
    LogPrintf("Public Key X: %s\r\n", hex_x);
    LogPrintf("Public Key Y: %s\r\n\r\n", hex_y);
    
    // Set public key from file
    bn_set_hex(msg->public_key->x, hex_x);
    bn_set_hex(msg->public_key->y, hex_y);
    
    // Read signature (only r and s, not the public key and ID)
    FILE* fp = fopen(sigFile, "rb");
    if (!fp) {
        // Try with docs prefix for relative paths
        char filepath[512];
        if ((strlen(sigFile) > 1 && sigFile[1] == ':') || sigFile[0] == '\\' || sigFile[0] == '/') {
            strcpy(filepath, sigFile);
        } else {
            char cwd[256];
            GetCurrentDirectoryA(sizeof(cwd), cwd);
            snprintf(filepath, sizeof(filepath), "%s\\docs\\%s", cwd, sigFile);
        }
        fp = fopen(filepath, "rb");
    }
    
    if (!fp) {
        LogPrintf("ERROR: Cannot open signature file %s\r\n", sigFile);
        free(message);
        destroy_msg_convert(msg);
        return;
    }
    
    SignatureFile sig_file;
    size_t read_size = fread(&sig_file, sizeof(SignatureFile), 1, fp);
    fclose(fp);
    
    if (read_size != 1) {
        LogPrintf("ERROR: Failed to read signature file\r\n");
        free(message);
        destroy_msg_convert(msg);
        return;
    }
    
    // Only use signature r and s from file, ignore stored public key and ID
    bytes_to_bignum(msg->signature.r, sig_file.sig_r);
    bytes_to_bignum(msg->signature.s, sig_file.sig_s);
    
    LogPrintf("Signature r: ");
    bn_print_hex(msg->signature.r);
    LogPrintf("\nSignature s: ");
    bn_print_hex(msg->signature.s);
    LogPrintf("\n\r\n");
    
    // Set message content
    msg->message = message;
    msg->msg_len = msg_len;
    
    // 初始化SM2曲线
    EC_Curve curve;
    init_EC_curve(&curve, 
                  SM2_A_HEX,  // a
                  SM2_B_HEX,  // b  
                  SM2_P_HEX,  // p
                  SM2_GX_HEX, // Gx
                  SM2_GY_HEX, // Gy
                  SM2_N_HEX); // n
    
    // Execute verification
    LogPrintf("\r\n=== Starting Verification Process ===\r\n");
    int result = sm2_receiver_B(msg, &curve);
    
    // 显示验签结果
    if (result == 1) {
        verifyResultStatus = 1;
        SetWindowTextW(hStaticResult, L"✅ 成功");
        InvalidateRect(hStaticResult, NULL, TRUE);
    } else {
        verifyResultStatus = 2;
        SetWindowTextW(hStaticResult, L"❌ 失败");
        InvalidateRect(hStaticResult, NULL, TRUE);
    }
    
    LogPrintf("=====================\r\n\r\n");
    
    destroy_msg_convert(msg);
    destroy_EC_curve(&curve);
}

// 窗口过程
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // 创建单选按钮组
            CreateWindowW(L"BUTTON", L"签名操作", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP,
                         20, 20, 100, 25, hwnd, (HMENU)IDC_RADIO_SIGN, NULL, NULL);
            hRadioVerify = CreateWindowW(L"BUTTON", L"验签操作", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
                         140, 20, 100, 25, hwnd, (HMENU)IDC_RADIO_VERIFY, NULL, NULL);
            
            // 默认选择签名
            SendMessage(GetDlgItem(hwnd, IDC_RADIO_SIGN), BM_SETCHECK, BST_CHECKED, 0);
            
            // 创建输入框标签和控件
            CreateWindowW(L"STATIC", L"消息文件:", WS_CHILD | WS_VISIBLE,
                         20, 60, 100, 20, hwnd, NULL, NULL, NULL);
            hEditMessageFile = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                         120, 58, 300, 22, hwnd, (HMENU)IDC_EDIT_MESSAGE_FILE, NULL, NULL);
            hBtnBrowseMsg = CreateWindowW(L"BUTTON", L"浏览...", WS_CHILD | WS_VISIBLE,
                         430, 57, 70, 24, hwnd, (HMENU)IDC_BTN_BROWSE_MSG, NULL, NULL);
            
            CreateWindowW(L"STATIC", L"签名文件:", WS_CHILD | WS_VISIBLE,
                         20, 95, 100, 20, hwnd, NULL, NULL, NULL);
            hEditSigFile = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                         120, 93, 300, 22, hwnd, (HMENU)IDC_EDIT_SIG_FILE, NULL, NULL);
            hBtnBrowseSig = CreateWindowW(L"BUTTON", L"浏览...", WS_CHILD | WS_VISIBLE,
                         430, 92, 70, 24, hwnd, (HMENU)IDC_BTN_BROWSE_SIG, NULL, NULL);
            
            CreateWindowW(L"STATIC", L"用户ID:", WS_CHILD | WS_VISIBLE,
                         20, 130, 100, 20, hwnd, NULL, NULL, NULL);
            hEditUserId = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                         120, 128, 300, 22, hwnd, (HMENU)IDC_EDIT_USER_ID, NULL, NULL);
            
            CreateWindowW(L"STATIC", L"私钥文件:", WS_CHILD | WS_VISIBLE,
                         20, 165, 100, 20, hwnd, NULL, NULL, NULL);
            hEditPrivkeyFile = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                         120, 163, 300, 22, hwnd, (HMENU)IDC_EDIT_PRIVKEY_FILE, NULL, NULL);
            hBtnBrowsePrivkey = CreateWindowW(L"BUTTON", L"浏览...", WS_CHILD | WS_VISIBLE,
                         430, 162, 70, 24, hwnd, (HMENU)IDC_BTN_BROWSE_PRIVKEY, NULL, NULL);
            
            CreateWindowW(L"STATIC", L"公钥文件:", WS_CHILD | WS_VISIBLE,
                         20, 200, 100, 20, hwnd, NULL, NULL, NULL);
            hEditPubkeyFile = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                         120, 198, 300, 22, hwnd, (HMENU)IDC_EDIT_PUBKEY_FILE, NULL, NULL);
            hBtnBrowsePubkey = CreateWindowW(L"BUTTON", L"浏览...", WS_CHILD | WS_VISIBLE,
                         430, 197, 70, 24, hwnd, (HMENU)IDC_BTN_BROWSE_PUBKEY, NULL, NULL);
            
            // 执行按钮
            hBtnExecute = CreateWindowW(L"BUTTON", L"执行操作", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                         330, 235, 120, 35, hwnd, (HMENU)IDC_BTN_EXECUTE, NULL, NULL);
            
            // 日志框标签
            CreateWindowW(L"STATIC", L"操作日志:", WS_CHILD | WS_VISIBLE,
                         20, 285, 100, 20, hwnd, NULL, NULL, NULL);
            
            // 清除日志按钮
            hBtnClearLog = CreateWindowW(L"BUTTON", L"清除日志", WS_CHILD | WS_VISIBLE,
                         610, 285, 90, 24, hwnd, (HMENU)IDC_BTN_CLEAR_LOG, NULL, NULL);
            
            // 刷新按钮
            hBtnRefresh = CreateWindowW(L"BUTTON", L"刷新", WS_CHILD | WS_VISIBLE,
                         710, 285, 80, 24, hwnd, (HMENU)IDC_BTN_REFRESH, NULL, NULL);
            
            // 验签结果显示框（右侧）
            hStaticResult = CreateWindowExW(WS_EX_CLIENTEDGE, L"STATIC", L"",
                         WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
                         520, 20, 100, 50, hwnd, (HMENU)IDC_STATIC_RESULT, NULL, NULL);
            
            // 设置结果框大字体
            HFONT hFontResult = CreateFontW(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                         GB2312_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                         DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
            SendMessage(hStaticResult, WM_SETFONT, (WPARAM)hFontResult, TRUE);
            
            // 日志框
            hEditLog = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                         WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                         20, 310, 770, 340, hwnd, (HMENU)IDC_EDIT_LOG, NULL, NULL);
            
            // 设置日志框字体为支持中文的等宽字体
            HFONT hFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                         GB2312_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                         DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
            SendMessage(hEditLog, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            // 初始日志（需要转换为宽字符）
            wchar_t initLog[] = L"SM2 数字签名系统已启动\r\n请选择操作类型并填写相关信息\r\n\r\n";
            SetWindowTextW(hEditLog, initLog);
            
            break;
        }
        
        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            
            switch (wmId) {
                case IDC_RADIO_SIGN:
                    // 签名模式：启用私钥控件
                    EnableWindow(hEditPrivkeyFile, TRUE);
                    EnableWindow(hBtnBrowsePrivkey, TRUE);
                    break;
                    
                case IDC_RADIO_VERIFY:
                    // 验签模式：禁用私钥控件
                    EnableWindow(hEditPrivkeyFile, FALSE);
                    EnableWindow(hBtnBrowsePrivkey, FALSE);
                    break;
                    
                case IDC_BTN_BROWSE_MSG:
                    BrowseFile(hEditMessageFile, TRUE, "文本文件 (*.txt)\0*.txt\0所有文件 (*.*)\0*.*\0", "选择消息文件");
                    break;
                    
                case IDC_BTN_BROWSE_SIG:
                    if (SendMessage(GetDlgItem(hwnd, IDC_RADIO_SIGN), BM_GETCHECK, 0, 0) == BST_CHECKED) {
                        // 签名模式 - 保存文件
                        BrowseFile(hEditSigFile, FALSE, "签名文件 (*.dat)\0*.dat\0所有文件 (*.*)\0*.*\0", "保存签名文件");
                    } else {
                        // 验签模式 - 打开文件
                        BrowseFile(hEditSigFile, TRUE, "签名文件 (*.dat)\0*.dat\0所有文件 (*.*)\0*.*\0", "选择签名文件");
                    }
                    break;
                    
                case IDC_BTN_BROWSE_PRIVKEY:
                    BrowseFile(hEditPrivkeyFile, TRUE, "密钥文件 (*.key)\0*.key\0所有文件 (*.*)\0*.*\0", "选择私钥文件");
                    break;
                    
                case IDC_BTN_BROWSE_PUBKEY:
                    if (SendMessage(GetDlgItem(hwnd, IDC_RADIO_SIGN), BM_GETCHECK, 0, 0) == BST_CHECKED) {
                        // 签名模式 - 保存公钥文件
                        BrowseFile(hEditPubkeyFile, FALSE, "密钥文件 (*.key)\0*.key\0所有文件 (*.*)\0*.*\0", "保存公钥文件");
                    } else {
                        // 验签模式 - 选择公钥文件
                        BrowseFile(hEditPubkeyFile, TRUE, "密钥文件 (*.key)\0*.key\0所有文件 (*.*)\0*.*\0", "选择公钥文件");
                    }
                    break;
                    
                case IDC_BTN_CLEAR_LOG:
                    ClearLog();
                    AppendLog("日志已清除\r\n\r\n");
                    break;
                    
                case IDC_BTN_REFRESH:
                    SetWindowTextW(hEditMessageFile, L"");
                    SetWindowTextW(hEditSigFile, L"");
                    SetWindowTextW(hEditUserId, L"");
                    SetWindowTextW(hEditPrivkeyFile, L"");
                    SetWindowTextW(hEditPubkeyFile, L"");
                    SetWindowTextW(hStaticResult, L"");
                    verifyResultStatus = 0;
                    ClearLog();
                    AppendLog("已刷新所有状态\r\n\r\n");
                    break;
                    
                case IDC_BTN_EXECUTE: {
                    char messageFile[256], sigFile[256], userId[256];
                    char privkeyFile[256], pubkeyFile[256];
                    
                    GetWindowTextA(hEditMessageFile, messageFile, sizeof(messageFile));
                    GetWindowTextA(hEditSigFile, sigFile, sizeof(sigFile));
                    GetWindowTextA(hEditUserId, userId, sizeof(userId));
                    GetWindowTextA(hEditPrivkeyFile, privkeyFile, sizeof(privkeyFile));
                    GetWindowTextA(hEditPubkeyFile, pubkeyFile, sizeof(pubkeyFile));
                    
                    // 验证输入
                    if (SendMessage(GetDlgItem(hwnd, IDC_RADIO_SIGN), BM_GETCHECK, 0, 0) == BST_CHECKED) {
                        // 签名模式
                        if (strlen(messageFile) == 0 || strlen(sigFile) == 0 || strlen(userId) == 0 || 
                            strlen(privkeyFile) == 0 || strlen(pubkeyFile) == 0) {
                            MessageBoxA(hwnd, "Please fill in all required fields!", "Input Error", MB_OK | MB_ICONERROR);
                            break;
                        }
                    } else {
                        // 验签模式
                        if (strlen(messageFile) == 0 || strlen(sigFile) == 0 || strlen(userId) == 0 || strlen(pubkeyFile) == 0) {
                            MessageBoxA(hwnd, "Please fill in all required fields!", "Input Error", MB_OK | MB_ICONERROR);
                            break;
                        }
                    }
                    
                    // 禁用执行按钮
                    EnableWindow(hBtnExecute, FALSE);
                    SetWindowTextW(hBtnExecute, L"执行中...");
                    
                    // 判断是签名还是验签
                    if (SendMessage(GetDlgItem(hwnd, IDC_RADIO_SIGN), BM_GETCHECK, 0, 0) == BST_CHECKED) {
                        ExecuteSign(messageFile, sigFile, userId, privkeyFile, pubkeyFile);
                    } else {
                        ExecuteVerify(messageFile, sigFile, userId, pubkeyFile);
                    }
                    
                    // 恢复执行按钮
                    EnableWindow(hBtnExecute, TRUE);
                    SetWindowTextW(hBtnExecute, L"执行操作");
                    
                    break;
                }
            }
            break;
        }
        
        
        case WM_CTLCOLORSTATIC: {
            HDC hdcStatic = (HDC)wParam;
            HWND hwndStatic = (HWND)lParam;
            
            if (hwndStatic == hStaticResult) {
                if (verifyResultStatus == 1) {
                    // 成功 - 绿色背景
                    SetBkColor(hdcStatic, RGB(144, 238, 144));
                    SetTextColor(hdcStatic, RGB(0, 100, 0));
                    static HBRUSH hBrushGreen = NULL;
                    if (!hBrushGreen) hBrushGreen = CreateSolidBrush(RGB(144, 238, 144));
                    return (LRESULT)hBrushGreen;
                } else if (verifyResultStatus == 2) {
                    // 失败 - 红色背景
                    SetBkColor(hdcStatic, RGB(255, 182, 193));
                    SetTextColor(hdcStatic, RGB(139, 0, 0));
                    static HBRUSH hBrushRed = NULL;
                    if (!hBrushRed) hBrushRed = CreateSolidBrush(RGB(255, 182, 193));
                    return (LRESULT)hBrushRed;
                } else {
                    // 未验签 - 默认背景
                    SetBkColor(hdcStatic, RGB(240, 240, 240));
                    SetTextColor(hdcStatic, RGB(100, 100, 100));
                    static HBRUSH hBrushDefault = NULL;
                    if (!hBrushDefault) hBrushDefault = CreateSolidBrush(RGB(240, 240, 240));
                    return (LRESULT)hBrushDefault;
                }
            }
            break;
        }
        
        case WM_CLOSE:
            DestroyWindow(hwnd);
            break;
            
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
            
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    WNDCLASSEXW wc = {0};
    MSG msg;
    
    // 注册窗口类
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"SM2SignatureApp";
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    
    if (!RegisterClassExW(&wc)) {
        MessageBoxW(NULL, L"窗口注册失败！", L"错误", MB_ICONERROR | MB_OK);
        return 0;
    }
    
    // 创建主窗口
    hMainWnd = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"SM2SignatureApp",
        L"SM2 数字签名系统",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT, 830, 700,
        NULL, NULL, hInstance, NULL);
    
    if (hMainWnd == NULL) {
        MessageBoxW(NULL, L"窗口创建失败！", L"错误", MB_ICONERROR | MB_OK);
        return 0;
    }
    
    ShowWindow(hMainWnd, nCmdShow);
    UpdateWindow(hMainWnd);
    
    // 消息循环
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return msg.wParam;
}
