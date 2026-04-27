#include "bsp_gpio_pwm.h"

/* local helper */
static float pwm_clamp(float x, float xmin, float xmax)
{
    if(x < xmin) return xmin;
    if(x > xmax) return xmax;
    return x;
}

void PWM_GPIO_Init(void)
{
    /* enable GPIOE clock */
    rcu_periph_clock_enable(RCU_GPIOE);

    /* PE8~PE13 -> alternate function */
    gpio_mode_set(GPIOE,
                  GPIO_MODE_AF,
                  GPIO_PUPD_NONE,
                  GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 |
                  GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13);

    /* According to GD32H759 alternate function mapping:
       PE8~PE13 use AF0 for TIMER0 complementary PWM */
    gpio_af_set(GPIOE, GPIO_AF_1,
                GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 |
                GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13);

    /* push-pull, suitable speed */
    gpio_output_options_set(GPIOE,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_60MHZ,
                            GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 |
                            GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13);
																
														
}

void PWM_TIMER0_Init(void)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct timer_ocpara;
    timer_break_parameter_struct timer_breakpara;

    rcu_periph_clock_enable(RCU_TIMER0);

    timer_deinit(TIMER0);

    /* base timer */
    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler         = PWM_PRESCALER;
    timer_initpara.alignedmode       = TIMER_COUNTER_CENTER_BOTH;
    //timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = PWM_ARR_VALUE;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 1U;
    timer_init(TIMER0, &timer_initpara);

    /* PWM output channels: CH0/1/2 + MCH0/1/2 */
    timer_channel_output_struct_para_init(&timer_ocpara);
    timer_ocpara.outputstate  = TIMER_CCX_ENABLE;
    timer_ocpara.outputnstate = TIMER_CCXN_ENABLE;
    timer_ocpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    timer_ocpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    timer_ocpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_ocpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;

    /* CH0 */
    timer_channel_output_config(TIMER0, TIMER_CH_0, &timer_ocpara);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_0, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_0, TIMER_OC_SHADOW_ENABLE);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, PWM_ARR_VALUE / 2U);

    /* CH1 */
    timer_channel_output_config(TIMER0, TIMER_CH_1, &timer_ocpara);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_1, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_1, TIMER_OC_SHADOW_ENABLE);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_1, PWM_ARR_VALUE / 2U);

    /* CH2 */
    timer_channel_output_config(TIMER0, TIMER_CH_2, &timer_ocpara);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_2, TIMER_OC_MODE_PWM0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_2, TIMER_OC_SHADOW_ENABLE);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, PWM_ARR_VALUE / 2U);

    /* deadtime / break */
    timer_break_struct_para_init(&timer_breakpara);
    /* off-state */
    timer_breakpara.runoffstate     = TIMER_ROS_STATE_DISABLE;
    timer_breakpara.ideloffstate    = TIMER_IOS_STATE_DISABLE;
    /* deadtime */
    timer_breakpara.deadtime        = PWM_DEADTIME_RAW;
    /* auto output */
    timer_breakpara.outputautostate = TIMER_OUTAUTO_ENABLE;
    /* 先不启用刹车输入，保持默认即可
    Keep BREAK inputs disabled for first bring-up */
// ==================== 关键：彻底禁用两个刹车 ====================
		timer_breakpara.break0state     = TIMER_BREAK0_DISABLE;   // 禁用BK0
		timer_breakpara.break1state     = TIMER_BREAK1_DISABLE;   // 禁用BK1

		timer_breakpara.break0polarity  = TIMER_BREAK0_POLARITY_HIGH;
		timer_breakpara.break1polarity  = TIMER_BREAK1_POLARITY_HIGH;
    /* apply */
    timer_break_config(TIMER0, &timer_breakpara);

    timer_auto_reload_shadow_enable(TIMER0);

    /* keep outputs disabled until user enables them */
    timer_primary_output_config(TIMER0, ENABLE);

    timer_enable(TIMER0);
}

void PWM_Init(void)
{
    PWM_GPIO_Init();
    PWM_TIMER0_Init();
    PWM_SetNeutral();
}

void PWM_Output_Enable(void)
{
    timer_primary_output_config(TIMER0, ENABLE);
}

void PWM_Output_Disable(void)
{
    timer_primary_output_config(TIMER0, DISABLE);
}

void PWM_SetCCR(uint16_t ccr1, uint16_t ccr2, uint16_t ccr3)
{
    uint16_t arr = (uint16_t)PWM_ARR_VALUE;

    if(ccr1 > arr) ccr1 = arr;
    if(ccr2 > arr) ccr2 = arr;
    if(ccr3 > arr) ccr3 = arr;

    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, ccr1);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_1, ccr2);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, ccr3);
}

void PWM_SetDuty(float duty_u, float duty_v, float duty_w)
{
    uint16_t ccr_u, ccr_v, ccr_w;
    float arr_f = (float)PWM_ARR_VALUE;

    duty_u = pwm_clamp(duty_u, 0.0f, 1.0f);
    duty_v = pwm_clamp(duty_v, 0.0f, 1.0f);
    duty_w = pwm_clamp(duty_w, 0.0f, 1.0f);

    ccr_u = (uint16_t)(duty_u * arr_f);
    ccr_v = (uint16_t)(duty_v * arr_f);
    ccr_w = (uint16_t)(duty_w * arr_f);

    PWM_SetCCR(ccr_u, ccr_v, ccr_w);
}

void PWM_SetNeutral(void)
{
    /* 50% duty for all three phases */
    PWM_SetDuty(0.5f, 0.5f, 0.5f);
}

uint16_t PWM_GetPeriod(void)
{
    return (uint16_t)PWM_ARR_VALUE;     
}