#include <stdio.h>
#include <string.h>

// 将二值序列字符'0'/'1'映射为-1/+1
typedef struct {
    int data[100];
    int length;
} BinSeq;

void binstr_to_pm1(const char *str, BinSeq *seq) {
    seq->length = strlen(str);
    for (int i = 0; i < seq->length; ++i) {
        seq->data[i] = (str[i] == '1') ? 1 : -1;
    }
}

void autocorrelation(const BinSeq *seq) {
    int n = seq->length;
    printf("自相关函数R(t)结果：\n");
    for (int t = 1; t < n; ++t) {
        int sum = 0;
        for (int i = 0; i < n - t; ++i) {
            sum += seq->data[i] * seq->data[i + t];
        }
        double R = (double)sum / (n - t);
        printf("t = %2d, R(t) = % .4f\n", t, R);
    }
}

int main() {
    // 输入序列
    const char *binstr = "100110101111000";
    BinSeq seq;
    binstr_to_pm1(binstr, &seq);
    printf("序列: %s\n", binstr);
    autocorrelation(&seq);
    return 0;
}
