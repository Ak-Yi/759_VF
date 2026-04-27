#include "vf.h"
#include "bsp_gpio_pwm.h"
#include <math.h>

#ifndef PI
#define PI (3.14159265358979f)
#endif

/* 2*pi，用于电角度累加 */
#define TWO_PI     (6.28318530717959f)

/* V/f 控制周期，单位秒
 * 这里写的是 100us = 0.0001s
 * 必须和实际调用 VF_Drive_Step() 的周期一致
 */
#define VF_CTRL_TS (0.0001f)

/* 全局 V/f 控制结构体变量 */
vf_drive_t g_vf =
{
    0.0f,   /* target_freq_hz: 目标电角频率 */
    0.0f,   /* current_freq_hz: 当前实际输出的电角频率 */
    0.02f,  /* ramp_step_hz: 每次控制调用时的频率斜坡步长 */

    0.02f,  /* vf_gain: V/f 增益 */
    0.03f,  /* vf_boost: 低频补偿 */
    0.85f,  /* mod_max: 最大调制比 */

    0.0f,   /* theta: 当前电角度 */
    0U      /* enable: 使能标志 */
};

/* 限幅函数
 * 将输入 x 限制在 [xmin, xmax] 范围内
 */
static float vf_clamp(float x, float xmin, float xmax)
{
    if(x < xmin) return xmin;
    if(x > xmax) return xmax;
    return x;
}

/* 初始化 V/f 控制参数 */
void VF_Drive_Init(void)
{
    g_vf.target_freq_hz  = 0.0f;   /* 初始目标频率为 0 */
    g_vf.current_freq_hz = 0.0f;   /* 初始当前频率为 0 */
    g_vf.ramp_step_hz    = 0.02f;  /* 设置默认频率斜坡步长 */

    g_vf.vf_gain         = 0.02f;  /* 设置默认 V/f 增益 */
    g_vf.vf_boost        = 0.03f;  /* 设置默认低频补偿 */
    g_vf.mod_max         = 0.85f;  /* 设置默认最大调制比 */

    g_vf.theta           = 0.0f;   /* 电角度清零 */
    g_vf.enable          = 0U;     /* 初始不使能输出 */

    /* 初始化时将 PWM 输出置为中性状态 */
    PWM_SetNeutral();
}

/* 使能 V/f 输出 */
void VF_Drive_Enable(void)
{
    g_vf.enable = 1U;      /* 置使能标志 */
    PWM_Output_Enable();   /* 使能 PWM 输出 */
}

/* 关闭 V/f 输出 */
void VF_Drive_Disable(void)
{
    g_vf.enable = 0U;       /* 清除使能标志 */
    PWM_Output_Disable();   /* 关闭 PWM 输出 */
}

/* 停止 V/f 输出并清零内部状态 */
void VF_Drive_Stop(void)
{
    g_vf.target_freq_hz  = 0.0f;   /* 目标频率清零 */
    g_vf.current_freq_hz = 0.0f;   /* 当前频率清零 */
    g_vf.theta           = 0.0f;   /* 电角度清零 */

    /* 停止时将 PWM 恢复到中性状态 */
    PWM_SetNeutral();
}

/* 设置目标电角频率 */
void VF_Drive_SetFreq(float elec_freq_hz)
{
    g_vf.target_freq_hz = elec_freq_hz;
}

/* 设置频率斜坡步长
 * 只有输入大于 0 时才更新
 */
void VF_Drive_SetRamp(float ramp_step_hz)
{
    if(ramp_step_hz > 0.0f)
    {
        g_vf.ramp_step_hz = ramp_step_hz;
    }
}

/* 设置 V/f 参数
 * gain    : 调制比随频率变化的增益
 * boost   : 低频时的补偿量
 * mod_max : 最大调制比
 */
void VF_Drive_SetVF(float gain, float boost, float mod_max)
{
    g_vf.vf_gain  = gain;
    g_vf.vf_boost = boost;

    /* 对最大调制比做限幅，防止设得过大 */
    g_vf.mod_max  = vf_clamp(mod_max, 0.0f, 0.95f);
}

/**
 * @brief   变频驱动步进函数，实现电机的变频控制
 * @param   无
 * @retval  无
 * @details 该函数是变频驱动的核心控制函数，用于实现电机的速度控制。
 *          主要功能包括：频率斜坡控制、调制系数计算、三相电压合成和PWM占空比设置。
 */
void VF_Drive_Step(void)
{
    volatile float f;            /* 当前频率 */
    volatile float mod;          /* 调制系数 */
    float ua, ub, uc;   /* 三相电压参考值 */
    float du, dv, dw;   /* 三相PWM占空比 */

    /* 检查变频驱动是否启用 */
    if(g_vf.enable == 0U)
    {
        PWM_SetNeutral();  /* 设置PWM为中性状态（停止输出） */
        return;
    }

    /* 频率斜坡控制：根据目标频率调整当前频率 */
    if(g_vf.current_freq_hz < g_vf.target_freq_hz)
    {
        g_vf.current_freq_hz += g_vf.ramp_step_hz;  /* 增加当前频率 */
        if(g_vf.current_freq_hz > g_vf.target_freq_hz)
        {
            g_vf.current_freq_hz = g_vf.target_freq_hz;  /* 限制当前频率不超过目标频率 */
        }
    }
    else if(g_vf.current_freq_hz > g_vf.target_freq_hz)
    {
        g_vf.current_freq_hz -= g_vf.ramp_step_hz;  /* 减少当前频率 */
        if(g_vf.current_freq_hz < g_vf.target_freq_hz)
        {
            g_vf.current_freq_hz = g_vf.target_freq_hz;  /* 限制当前频率不低于目标频率 */
        }
    }

    f = g_vf.current_freq_hz;  /* 获取当前频率 */

    /* 计算调制系数 */
    if(f == 0.0f)
    {
        mod = 0.0f;  /* 频率为0时，调制系数为0 */
    }
    else
    {
        /* 根据频率计算调制系数：V/F控制 + boost补偿 */
        mod = fabsf(f) * g_vf.vf_gain + g_vf.vf_boost;
    }

    /* 限制调制系数在有效范围内 */
    mod = vf_clamp(mod, 0.0f, g_vf.mod_max);

    /* 更新电角度：theta = theta + 2π * f * Ts   f是电角度频率 */
    g_vf.theta += TWO_PI * f * VF_CTRL_TS;

    /* 确保电角度在0到2π之间 */
    while(g_vf.theta >= TWO_PI)
    {
        g_vf.theta -= TWO_PI;
    }

    while(g_vf.theta < 0.0f)
    {
        g_vf.theta += TWO_PI;
    }

    /* 计算三相电压参考值（正弦波） 合成的磁场方向（电角度）也即电流方向，滞后于电压方向90°！！！*/
    ua = mod * sinf(g_vf.theta);                    /* A相电压 */
    ub = mod * sinf(g_vf.theta - 2.0f * PI / 3.0f);  /* B相电压（滞后A相120度） */
    uc = mod * sinf(g_vf.theta + 2.0f * PI / 3.0f);  /* C相电压（超前A相120度） */

    /* 将电压参考值转换为PWM占空比（范围：0~1） */
    du = 0.5f + 0.5f * ua;  /* A相占空比 */
    dv = 0.5f + 0.5f * ub;  /* B相占空比 */
    dw = 0.5f + 0.5f * uc;  /* C相占空比 */

    /* 设置PWM占空比 */
    PWM_SetDuty(du, dv, dw);
}