#ifndef __SERVO_PROTOCOL_H
#define __SERVO_PROTOCOL_H

#include <stdint.h>

/* ===== 帧格式：帧头 0xA5 | 角度 | CRC8 ===== */
#define FRAME_HEAD      0xA5u
#define FRAME_LEN       3u

/* CRC8：与培训资料 CRCs.c 里的 CRC08_Calculate 完全一致
 * （多项式 0x31 的反射形式 0x8C，初值 0xFF，即裁判系统那套） */
#define CRC8_POLY       0x8Cu
#define CRC8_INIT       0xFFu

/* 传输方式：0 = USART1 串口；1 = USB CDC 虚拟串口 */
#define PROTO_USE_CDC   0

/* 任务开关：1 = 任务1（舵机 3 字节帧）；0 = 任务2（两行字符串最长公共子串）
 * 两套代码都想保留，但不能同时占用 HAL_UART_RxCpltCallback，用这个开关二选一 */
#define SERVO_PROTO_ENABLE  0

void Protocol_Init(void);
void Protocol_FeedByte(uint8_t byte);
uint8_t CRC8_Calc(const uint8_t *data, uint32_t len);

#endif
