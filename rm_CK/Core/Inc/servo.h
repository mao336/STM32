#ifndef __SERVO_H
#define __SERVO_H

#include "main.h"

/* ===== 硬件映射：如果定时器/通道不同，只改这两行 ===== */
#define SERVO_TIM_HANDLE    htim2
#define SERVO_TIM_CHANNEL   TIM_CHANNEL_1   /* PA0 = TIM2_CH1 */

/* ===== SG90 参数：与之前实验验证过的一致 ===== */
#define SERVO_PULSE_MIN_US  500u    /* 0°   -> 0.5ms 高电平 */
#define SERVO_PULSE_MAX_US  2500u   /* 180° -> 2.5ms 高电平 */
#define SERVO_ANGLE_MAX     180u

void Servo_Init(void);
void Servo_SetAngle(uint8_t angle);

#endif
