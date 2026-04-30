#ifndef __BSP_PWM_H
#define __BSP_PWM_H

#include "gd32h7xx.h"
#include <stdint.h>

/*
 * PE8  -> TIMER0_MCH0 -> LIN1
 * PE9  -> TIMER0_CH0  -> HIN1
 * PE10 -> TIMER0_MCH1 -> LIN2
 * PE11 -> TIMER0_CH1  -> HIN2
 * PE12 -> TIMER0_MCH2 -> LIN3
 * PE13 -> TIMER0_CH2  -> HIN3
 */

/* ===== User settings ===== */

/* IMPORTANT:
 * Change this to your actual TIMER0 clock.
 * For many GD32H7 setups, advanced timer clock may be 300MHz.
 */
#ifndef PWM_TIMER_CLK_HZ
#define PWM_TIMER_CLK_HZ        (300000000UL)
#endif

#ifndef PWM_FREQ_HZ
#define PWM_FREQ_HZ             (20000UL)      /* 20kHz */
#endif

#ifndef PWM_PRESCALER
#define PWM_PRESCALER           (0U)
#endif

/* Center-aligned mode:
 * Fpwm = TimerClk / (2 * (PSC+1) * (ARR+1))
 下面为计算ARR的值，用于设置PWM周期为20kHz
 \ = 续行符（换行连接符） ， UL = Unsigned Long
 */
#define PWM_ARR_VALUE \  
    ((uint32_t)((PWM_TIMER_CLK_HZ / (2UL * (PWM_PRESCALER + 1UL) * PWM_FREQ_HZ)) - 1UL))

/* Deadtime register raw value, tune as needed */
#ifndef PWM_DEADTIME_RAW
#define PWM_DEADTIME_RAW        (80U)
#endif

/* ===== API ===== */

void PWM_Init(void);

void PWM_GPIO_Init(void);
void PWM_TIMER0_Init(void);
void PWM_TIMER7_Init(void);

void PWM_Output_Enable(void);
void PWM_Output_Disable(void);

void PWM_SetCCR(uint16_t ccr1, uint16_t ccr2, uint16_t ccr3);
void PWM_TIMER0_SetCCR(uint16_t ccr1, uint16_t ccr2, uint16_t ccr3);
void PWM_TIMER7_SetCCR(uint16_t ccr1, uint16_t ccr2, uint16_t ccr3);

void PWM_SetDuty(float duty_u, float duty_v, float duty_w);
void PWM_TIMER0_SetDuty(float duty_u, float duty_v, float duty_w);
void PWM_TIMER7_SetDuty(float duty_u, float duty_v, float duty_w);

void PWM_SetDuty_Dual(float t0_u, float t0_v, float t0_w,
                      float t7_u, float t7_v, float t7_w);

void PWM_SetNeutral(void);

uint16_t PWM_GetPeriod(void);

#endif