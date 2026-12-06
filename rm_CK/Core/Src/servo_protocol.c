#include "servo_protocol.h"
#include "servo.h"
#include "main.h"

#if PROTO_USE_CDC
/* 直接声明 USB CDC 发送函数，避免依赖 usbd_cdc_if.h 的搜索路径 */
extern uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len);
#else
extern UART_HandleTypeDef huart1;
#endif

static uint8_t s_frame[FRAME_LEN];   /* 正在接收的这一帧 */
static uint8_t s_index;              /* 当前收到第几个字节 */
static uint8_t s_rx_byte;            /* 单字节中断接收缓存 */

/**
 * @brief CRC8 计算：右移 8 次，最低位为 1 就异或反射多项式
 * @note  结果与培训资料 CRCs.c 的 CRC08_Calculate(data, len) 完全一致
 */
uint8_t CRC8_Calc(const uint8_t *data, uint32_t len)
{
    uint8_t crc = CRC8_INIT;
    uint8_t bit;

    while (len--) {
        crc ^= *data++;
        for (bit = 0; bit < 8; bit++) {
            if (crc & 0x01u) {
                crc = (uint8_t)((crc >> 1) ^ CRC8_POLY);
            } else {
                crc = (uint8_t)(crc >> 1);
            }
        }
    }
    return crc;
}

/**
 * @brief 把一帧回复给电脑（串口或 USB CDC 二选一）
 */
static void Protocol_Send(const uint8_t *buf, uint16_t len)
{
#if PROTO_USE_CDC
    CDC_Transmit_FS((uint8_t *)buf, len);
#else
    HAL_UART_Transmit(&huart1, (uint8_t *)buf, len, 100);
#endif
}

/**
 * @brief 逐字节喂入状态机，收满 3 字节后校验并执行
 */
void Protocol_FeedByte(uint8_t byte)
{
    switch (s_index) {
    case 0:                                 /* 等帧头 */
        if (byte == FRAME_HEAD) {
            s_frame[0] = byte;
            s_index = 1;
        }
        /* 不是帧头就丢掉，继续等下一个字节 */
        break;

    case 1:                                 /* 收角度 */
        s_frame[1] = byte;
        s_index = 2;
        break;

    case 2:                                 /* 收 CRC，帧结束 */
        s_frame[2] = byte;
        s_index = 0;

        if ((s_frame[2] == CRC8_Calc(s_frame, 2)) &&
            (s_frame[1] <= SERVO_ANGLE_MAX)) {
            Servo_SetAngle(s_frame[1]);     /* 1. 舵机转到目标角度 */
            Protocol_Send(s_frame, FRAME_LEN); /* 2. 把目标角度原样回给电脑 */
        }
        /* CRC 错或角度非法：整帧丢弃，不回任何数据 */
        break;

    default:
        s_index = 0;
        break;
    }
}

/**
 * @brief 初始化接收：清状态 + 开启单字节中断接收
 */
void Protocol_Init(void)
{
    s_index = 0;
#if !PROTO_USE_CDC && SERVO_PROTO_ENABLE
    HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
#endif
}

#if !PROTO_USE_CDC && SERVO_PROTO_ENABLE
/**
 * @brief 串口接收完成回调：喂字节并重新挂上接收
 * @note  如果你的工程里已经有 HAL_UART_RxCpltCallback，请把函数体合并进去，
 *        不要重复定义。
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        Protocol_FeedByte(s_rx_byte);
        HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
    }
}
#endif
