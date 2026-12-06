#include "servo.h"

/* htim2 由 CubeMX 在 main.c 中生成，这里声明外部引用 */
extern TIM_HandleTypeDef htim2;

/**
 * @brief 启动舵机 PWM，并让舵机先停在 0°
 */
void Servo_Init(void)
{
    HAL_TIM_PWM_Start(&SERVO_TIM_HANDLE, SERVO_TIM_CHANNEL);
    Servo_SetAngle(0);
}

/**
 * @brief 把角度(0~180)换算成脉宽(500~2500us)写入 CCR
 * @note  前提：定时器计数频率为 1MHz（PSC=71），
 *        此时 1 个计数 = 1us，CCR 数值就等于脉宽微秒数。
 */
void Servo_SetAngle(uint8_t angle)
{
    uint32_t pulse_us;

    if (angle > SERVO_ANGLE_MAX) {
        angle = SERVO_ANGLE_MAX;        /* 超范围直接钳位，防止舵机顶死 */
    }

    pulse_us = SERVO_PULSE_MIN_US
             + (uint32_t)angle * (SERVO_PULSE_MAX_US - SERVO_PULSE_MIN_US) / SERVO_ANGLE_MAX;

    __HAL_TIM_SET_COMPARE(&SERVO_TIM_HANDLE, SERVO_TIM_CHANNEL, pulse_us);
}
