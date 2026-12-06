#ifndef __LCS_TASK_H
#define __LCS_TASK_H

#include <stdint.h>

/* 任务2：电脑发两行字符串，单片机回最长公共子串
 * 每行最多 32 个英文字母，以换行符 '\n' 结尾 */
#define LCS_LINE_MAX   32u
#define LCS_BUF_SIZE   (LCS_LINE_MAX + 1u)   /* 多留 1 字节放 '\0' */

void Lcs_Init(void);
void Lcs_FeedByte(uint8_t byte);
void Lcs_Poll(void);

#endif
