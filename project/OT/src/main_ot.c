#ifdef _WIN32
#include <windows.h>
#endif

#include <stdio.h>
#include <stdarg.h>
#include "ot.h"

int default_printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    int result = vprintf(format, args);
    va_end(args);
    return result;
}

int (*sm2_log_printf)(const char* format, ...) = default_printf;

void run_all_ot_tests();
void run_ot_protocol();

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    
#ifdef TEST_MODE
    (void)argc;
    (void)argv;
    run_all_ot_tests();
#else
    (void)argc;
    (void)argv;
    run_ot_protocol();
#endif
    
    return 0;
}
