#include "lcs_task.h"
#include "servo_protocol.h"   /* 只为了拿任务开关 SERVO_PROTO_ENABLE */
#include "usart.h"
#include <string.h>

extern UART_HandleTypeDef huart1;

static char     s_line1[LCS_BUF_SIZE];   /* 第 1 行字符串 */
static char     s_line2[LCS_BUF_SIZE];   /* 第 2 行字符串 */
static uint16_t s_len1;                  /* 第 1 行当前长度 */
static uint16_t s_len2;                  /* 第 2 行当前长度 */
static uint8_t  s_state;                 /* 0 = 正在收第 1 行；1 = 正在收第 2 行 */
static uint8_t  s_pair_ready;            /* 两行都收齐，等主循环处理 */
static uint8_t  s_rx_byte;               /* 单字节中断接收缓存 */

/**
 * @brief 串口发送一个以 '\0' 结尾的字符串
 */
static void Lcs_Send(const char *str)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)str, (uint16_t)strlen(str), 100);
}

/**
 * @brief 找两行字符串的最长公共子串（连续出现）
 * @param out 输出缓冲区，至少 LCS_BUF_SIZE 字节
 * @return 子串长度；0 表示没有公共字符
 * @note  长度打平时，取在第一行里出现更早的那一段
 *        （例：ABXXCD 与 CDYYAB，CD 和 AB 都是 2，答案取 AB）
 */
static uint16_t Lcs_Find(char *out)
{
    uint16_t best_len = 0;   /* 目前找到的最长长度 */
    uint16_t best_i   = 0;   /* 该子串在第 1 行中的起点 */
    uint16_t i, j, k;

    for (i = 0; i < s_len1; i++) {
        for (j = 0; j < s_len2; j++) {
            /* 从 line1[i] 和 line2[j] 开始逐字符比较 */
            k = 0;
            while ((i + k) < s_len1 && (j + k) < s_len2 &&
                   s_line1[i + k] == s_line2[j + k]) {
                k++;
            }
            /* 只有“更长”才更新：长度相同保留第一行中更靠前的起点 */
            if (k > best_len) {
                best_len = k;
                best_i   = i;
            }
        }
    }

    for (k = 0; k < best_len; k++) {
        out[k] = s_line1[best_i + k];
    }
    out[best_len] = '\0';
    return best_len;
}

/**
 * @brief 串口每收到一个字节调用一次（在中断回调里调用）
 */
void Lcs_FeedByte(uint8_t byte)
{
    char     *buf;
    uint16_t *len;

    if (byte == '\r') {          /* 电脑可能发 \r\n，忽略 \r */
        return;
    }

    if (s_state == 0) {
        buf = s_line1;
        len = &s_len1;
    } else {
        buf = s_line2;
        len = &s_len2;
    }

    if (byte == '\n') {          /* 一行结束 */
        buf[*len] = '\0';
        if (s_state == 0) {      /* 第 1 行收完，准备收第 2 行 */
            s_state = 1;
            s_len2  = 0;
        } else {                 /* 第 2 行收完，交给主循环计算并回复 */
            s_state      = 0;
            s_pair_ready = 1;
        }
        return;
    }

    if (*len < LCS_LINE_MAX) {   /* 超过 32 个字符的部分直接丢弃 */
        buf[*len] = (char)byte;
        (*len)++;
    }
}

/**
 * @brief 主循环里反复调用：两行收齐后计算并回复电脑
 * @note  发送放在主循环而不是中断里，避免在中断中阻塞约 3ms
 */
void Lcs_Poll(void)
{
    char result[LCS_BUF_SIZE];

    if (!s_pair_ready) {
        return;
    }
    s_pair_ready = 0;

    if (Lcs_Find(result) > 0) {
        Lcs_Send(result);
        Lcs_Send("\r\n");        /* 回一个换行，方便串口助手显示 */
    } else {
        Lcs_Send("NONE\r\n");    /* 两行没有任何公共字符 */
    }

    s_len1 = 0;                  /* 清空，等待下一组 */
}

/**
 * @brief 初始化：清状态 + 开启单字节中断接收
 */
void Lcs_Init(void)
{
    s_state      = 0;
    s_len1       = 0;
    s_len2       = 0;
    s_pair_ready = 0;
    HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
}

#if !SERVO_PROTO_ENABLE
/**
 * @brief 串口接收完成回调：喂字节并重新挂上接收
 * @note  任务1和任务2只能有一个占用这个回调，由 SERVO_PROTO_ENABLE 切换
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        Lcs_FeedByte(s_rx_byte);
        HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
    }
}
#endif
