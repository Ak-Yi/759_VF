#ifndef BSP_INPUT_CAPTURE_H
#define BSP_INPUT_CAPTURE_H

#include "gd32h7xx.h"
#include <stdint.h>

/*
 * PB8 -> TIMER3_CH2
 * 用于捕获 AS5048 PWM 输出，通过占空比换算角度
 */

extern volatile uint32_t cap_pb8_rise;
extern volatile uint32_t cap_pb8_fall;
extern volatile uint32_t cap_pb8_period;
extern volatile uint32_t cap_pb8_high;

extern volatile float cap_pb8_duty;
extern volatile float cap_pb8_angle;

extern volatile uint8_t cap_pb8_update_flag;

/* 调试用 */
extern volatile uint32_t cap_pb8_irq_count;
extern volatile uint32_t cap_pb8_invalid_count;

void IC_PB8_PWM_Init(void);

#endif