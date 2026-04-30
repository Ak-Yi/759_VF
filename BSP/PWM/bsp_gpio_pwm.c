#include "bsp_gpio_pwm.h"

/* local helper */
static float pwm_clamp(float x, float xmin, float xmax)
{
    if(x < xmin) return xmin;
    if(x > xmax) return xmax;
    return x;
}

/* ============================================================
 * GPIO 初始化
 *
 * TIMER0:
 *   PE9  -> TIMER0_CH0
 *   PE8  -> TIMER0_MCH0
 *   PE11 -> TIMER0_CH1
 *   PE10 -> TIMER0_MCH1
 *   PE13 -> TIMER0_CH2
 *   PE12 -> TIMER0_MCH2
 *   AF1
 *
 * TIMER7:
 *   PJ8  -> TIMER7_CH0
 *   PJ9  -> TIMER7_MCH0
 *   PJ10 -> TIMER7_CH1
 *   PJ11 -> TIMER7_MCH1
 *   PK0  -> TIMER7_CH2
 *   PK1  -> TIMER7_MCH2
 *   AF3
 * ============================================================ */
void PWM_GPIO_Init(void)
{
    /* TIMER0 GPIOE clock */
    rcu_periph_clock_enable(RCU_GPIOE);

    gpio_mode_set(GPIOE,
                  GPIO_MODE_AF,
                  GPIO_PUPD_NONE,
                  GPIO_PIN_8  | GPIO_PIN_9  |
                  GPIO_PIN_10 | GPIO_PIN_11 |
                  GPIO_PIN_12 | GPIO_PIN_13);

    gpio_af_set(GPIOE,
                GPIO_AF_1,
                GPIO_PIN_8  | GPIO_PIN_9  |
                GPIO_PIN_10 | GPIO_PIN_11 |
                GPIO_PIN_12 | GPIO_PIN_13);

    gpio_output_options_set(GPIOE,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_60MHZ,
                            GPIO_PIN_8  | GPIO_PIN_9  |
                            GPIO_PIN_10 | GPIO_PIN_11 |
                            GPIO_PIN_12 | GPIO_PIN_13);

    /* TIMER7 GPIOJ/GPIOK clock */
    rcu_periph_clock_enable(RCU_GPIOJ);
    rcu_periph_clock_enable(RCU_GPIOK);

    /* PJ8/PJ9/PJ10/PJ11 -> TIMER7 CH0/MCH0/CH1/MCH1 */
    gpio_mode_set(GPIOJ,
                  GPIO_MODE_AF,
                  GPIO_PUPD_NONE,
                  GPIO_PIN_8 | GPIO_PIN_9 |
                  GPIO_PIN_10 | GPIO_PIN_11);

    gpio_af_set(GPIOJ,
                GPIO_AF_3,
                GPIO_PIN_8 | GPIO_PIN_9 |
                GPIO_PIN_10 | GPIO_PIN_11);

    gpio_output_options_set(GPIOJ,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_60MHZ,
                            GPIO_PIN_8 | GPIO_PIN_9 |
                            GPIO_PIN_10 | GPIO_PIN_11);

    /* PK0/PK1 -> TIMER7 CH2/MCH2 */
    gpio_mode_set(GPIOK,
                  GPIO_MODE_AF,
                  GPIO_PUPD_NONE,
                  GPIO_PIN_0 | GPIO_PIN_1);

    gpio_af_set(GPIOK,
                GPIO_AF_3,
                GPIO_PIN_0 | GPIO_PIN_1);

    gpio_output_options_set(GPIOK,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_60MHZ,
                            GPIO_PIN_0 | GPIO_PIN_1);
}


/* ============================================================
 * 高级定时器公共初始化函数
 * 适用于 TIMER0 / TIMER7
 * ============================================================ */
static void PWM_AdvancedTimer_Init(uint32_t timer_periph)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct timer_ocpara;
    timer_break_parameter_struct timer_breakpara;

    timer_deinit(timer_periph);

    /* base timer */
    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler         = PWM_PRESCALER;
    timer_initpara.alignedmode       = TIMER_COUNTER_CENTER_BOTH;
    timer_initpara.period            = PWM_ARR_VALUE;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;

    /*
     * 中心对齐模式下做电机 PWM，repetitioncounter = 1U 可以保留。
     * 如果只是单独测试波形，也可以改成 0U。
     */
    timer_initpara.repetitioncounter = 1U;

    timer_init(timer_periph, &timer_initpara);

    /* PWM output channels: CH0/1/2 + MCH0/1/2 */
    timer_channel_output_struct_para_init(&timer_ocpara);
    timer_ocpara.outputstate  = TIMER_CCX_ENABLE;
    timer_ocpara.outputnstate = TIMER_CCXN_ENABLE;
    timer_ocpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    timer_ocpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    timer_ocpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_ocpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;

    /* CH0 */
    timer_channel_output_config(timer_periph, TIMER_CH_0, &timer_ocpara);
    timer_channel_output_mode_config(timer_periph, TIMER_CH_0, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(timer_periph, TIMER_CH_0, TIMER_OC_SHADOW_ENABLE);
    timer_channel_output_pulse_value_config(timer_periph, TIMER_CH_0, PWM_ARR_VALUE / 2U);

    /* CH1 */
    timer_channel_output_config(timer_periph, TIMER_CH_1, &timer_ocpara);
    timer_channel_output_mode_config(timer_periph, TIMER_CH_1, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(timer_periph, TIMER_CH_1, TIMER_OC_SHADOW_ENABLE);
    timer_channel_output_pulse_value_config(timer_periph, TIMER_CH_1, PWM_ARR_VALUE / 2U);

    /* CH2 */
    timer_channel_output_config(timer_periph, TIMER_CH_2, &timer_ocpara);
    timer_channel_output_mode_config(timer_periph, TIMER_CH_2, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(timer_periph, TIMER_CH_2, TIMER_OC_SHADOW_ENABLE);
    timer_channel_output_pulse_value_config(timer_periph, TIMER_CH_2, PWM_ARR_VALUE / 2U);

    /* deadtime / break */
    timer_break_struct_para_init(&timer_breakpara);

    /*
     * 建议开启 off-state，这样关闭 MOE 后输出会进入 idle state。
     * 配合 ocidlestate / ocnidlestate = LOW，关 PWM 后上下桥臂都拉低。
     */
    timer_breakpara.runoffstate     = TIMER_ROS_STATE_ENABLE;
    timer_breakpara.ideloffstate    = TIMER_IOS_STATE_ENABLE;

    /* deadtime */
    timer_breakpara.deadtime        = PWM_DEADTIME_RAW;

    /* auto output */
    timer_breakpara.outputautostate = TIMER_OUTAUTO_ENABLE;

    /* 调试阶段先禁用 break，避免 BKIN 锁死输出 */
    timer_breakpara.break0state     = TIMER_BREAK0_DISABLE;
    timer_breakpara.break1state     = TIMER_BREAK1_DISABLE;
    timer_breakpara.break0polarity  = TIMER_BREAK0_POLARITY_HIGH;
    timer_breakpara.break1polarity  = TIMER_BREAK1_POLARITY_HIGH;

    timer_break_config(timer_periph, &timer_breakpara);

    timer_auto_reload_shadow_enable(timer_periph);

    /*
     * 先不开 MOE，等 PWM_Init 最后统一开启。
     * 这样 TIMER0 / TIMER7 初始化完成后再一起输出，更安全。
     */
    timer_primary_output_config(timer_periph, DISABLE);

    timer_enable(timer_periph);
}


/* TIMER0 初始化 */
void PWM_TIMER0_Init(void)
{
    rcu_periph_clock_enable(RCU_TIMER0);
    PWM_AdvancedTimer_Init(TIMER0);
}


/* TIMER7 初始化 */
void PWM_TIMER7_Init(void)
{
    rcu_periph_clock_enable(RCU_TIMER7);
    PWM_AdvancedTimer_Init(TIMER7);
}


/* 总初始化 */
void PWM_Init(void)
{
    PWM_GPIO_Init();

    PWM_TIMER0_Init();
    PWM_TIMER7_Init();

    PWM_SetNeutral();

    PWM_Output_Enable();
}


/* 同时开启 TIMER0 / TIMER7 主输出 MOE */
void PWM_Output_Enable(void)
{
    timer_primary_output_config(TIMER0, ENABLE);
    timer_primary_output_config(TIMER7, ENABLE);
}


/* 同时关闭 TIMER0 / TIMER7 主输出 MOE */
void PWM_Output_Disable(void)
{
    timer_primary_output_config(TIMER0, DISABLE);
    timer_primary_output_config(TIMER7, DISABLE);
}


/* 设置指定高级定时器的三相 CCR */
static void PWM_SetCCR_Timer(uint32_t timer_periph,
                             uint16_t ccr1,
                             uint16_t ccr2,
                             uint16_t ccr3)
{
    uint16_t arr = (uint16_t)PWM_ARR_VALUE;

    if(ccr1 > arr) ccr1 = arr;
    if(ccr2 > arr) ccr2 = arr;
    if(ccr3 > arr) ccr3 = arr;

    timer_channel_output_pulse_value_config(timer_periph, TIMER_CH_0, ccr1);
    timer_channel_output_pulse_value_config(timer_periph, TIMER_CH_1, ccr2);
    timer_channel_output_pulse_value_config(timer_periph, TIMER_CH_2, ccr3);
}


/* 兼容你原来的接口：同时设置 TIMER0 和 TIMER7 */
void PWM_SetCCR(uint16_t ccr1, uint16_t ccr2, uint16_t ccr3)
{
    PWM_SetCCR_Timer(TIMER0, ccr1, ccr2, ccr3);
    PWM_SetCCR_Timer(TIMER7, ccr1, ccr2, ccr3);
}


/* 单独设置 TIMER0 */
void PWM_TIMER0_SetCCR(uint16_t ccr1, uint16_t ccr2, uint16_t ccr3)
{
    PWM_SetCCR_Timer(TIMER0, ccr1, ccr2, ccr3);
}


/* 单独设置 TIMER7 */
void PWM_TIMER7_SetCCR(uint16_t ccr1, uint16_t ccr2, uint16_t ccr3)
{
    PWM_SetCCR_Timer(TIMER7, ccr1, ccr2, ccr3);
}


/* 设置指定高级定时器 duty */
static void PWM_SetDuty_Timer(uint32_t timer_periph,
                              float duty_u,
                              float duty_v,
                              float duty_w)
{
    uint16_t ccr_u, ccr_v, ccr_w;
    float arr_f = (float)PWM_ARR_VALUE;

    duty_u = pwm_clamp(duty_u, 0.0f, 1.0f);
    duty_v = pwm_clamp(duty_v, 0.0f, 1.0f);
    duty_w = pwm_clamp(duty_w, 0.0f, 1.0f);

    ccr_u = (uint16_t)(duty_u * arr_f);
    ccr_v = (uint16_t)(duty_v * arr_f);
    ccr_w = (uint16_t)(duty_w * arr_f);

    PWM_SetCCR_Timer(timer_periph, ccr_u, ccr_v, ccr_w);
}


/* 兼容你原来的接口：同时设置 TIMER0 和 TIMER7 为同一组 duty */
void PWM_SetDuty(float duty_u, float duty_v, float duty_w)
{
    PWM_SetDuty_Timer(TIMER0, duty_u, duty_v, duty_w);
    PWM_SetDuty_Timer(TIMER7, duty_u, duty_v, duty_w);
}


/* 单独设置 TIMER0 duty */
void PWM_TIMER0_SetDuty(float duty_u, float duty_v, float duty_w)
{
    PWM_SetDuty_Timer(TIMER0, duty_u, duty_v, duty_w);
}


/* 单独设置 TIMER7 duty */
void PWM_TIMER7_SetDuty(float duty_u, float duty_v, float duty_w)
{
    PWM_SetDuty_Timer(TIMER7, duty_u, duty_v, duty_w);
}


/* 一次设置双高级定时器，共 6 相 duty */
void PWM_SetDuty_Dual(float t0_u, float t0_v, float t0_w,
                      float t7_u, float t7_v, float t7_w)
{
    PWM_SetDuty_Timer(TIMER0, t0_u, t0_v, t0_w);
    PWM_SetDuty_Timer(TIMER7, t7_u, t7_v, t7_w);
}


/* 双高级定时器全部 50% duty */
void PWM_SetNeutral(void)
{
    PWM_SetDuty_Timer(TIMER0, 0.5f, 0.5f, 0.5f);
    PWM_SetDuty_Timer(TIMER7, 0.5f, 0.5f, 0.5f);
}


uint16_t PWM_GetPeriod(void)
{
    return (uint16_t)PWM_ARR_VALUE;
}