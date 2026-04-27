/**
 * @file vf.h
 * @brief V/f control header file
        vf_drive_t：V/f 控制状态结构体
        VF_Drive_Init()：初始化
        VF_Drive_Enable()/Disable()：开关输出
        VF_Drive_SetFreq()：设置目标电角频率
        VF_Drive_SetVF()：设置 V/f 参数
        VF_Drive_Step()：固定周期调用一次
 */
#ifndef __VF_DRIVE_H
#define __VF_DRIVE_H

#include <stdint.h>

/* V/f open-loop control state */
typedef struct
{
    float target_freq_hz;      /* target electrical frequency */
    float current_freq_hz;     /* actual electrical frequency */
    float ramp_step_hz;        /* frequency ramp step per control call */

    float vf_gain;             /* modulation gain versus frequency */
    float vf_boost;            /* low-speed voltage boost */
    float mod_max;             /* max modulation index */

    float theta;               /* electrical angle in rad */
    uint8_t enable;            /* output enable flag */
} vf_drive_t;

extern vf_drive_t g_vf;

/* Initialize V/f control state */
void VF_Drive_Init(void);

/* Enable PWM output and V/f control */
void VF_Drive_Enable(void);

/* Disable PWM output and V/f control */
void VF_Drive_Disable(void);

/* Stop output and reset internal state */
void VF_Drive_Stop(void);

/* Set target electrical frequency in Hz */
void VF_Drive_SetFreq(float elec_freq_hz);

/* Set frequency ramp step per control call */
void VF_Drive_SetRamp(float ramp_step_hz);

/* Set V/f curve parameters */
void VF_Drive_SetVF(float gain, float boost, float mod_max);

/* Run one V/f control step
 * Call this function at a fixed period, for example every 100 us
 */
void VF_Drive_Step(void);

#endif