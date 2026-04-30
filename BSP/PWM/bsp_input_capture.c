#include "bsp_input_capture.h"

/*
 * AS5048 PWM 格式：
 *
 * 总周期：4119 clocks
 * 固定高电平：
 *   Init    = 12 clocks
 *   Error_n = 4 clocks
 *   正常无错误时 Error_n 为高
 *
 * 角度数据：
 *   4096 个角度等级，对应 0~360°
 *
 * 所以：
 *   high_bits   = high_time / period_time * 4119
 *   angle_count = high_bits - 16
 *   angle       = angle_count * 360 / 4096
 */
#define AS5048_PWM_TOTAL_BITS        (4119.0f)
#define AS5048_PWM_FIXED_HIGH_BITS   (16.0f)
#define AS5048_PWM_ANGLE_STEPS       (4096.0f)
#define AS5048_PWM_ANGLE_MAX_COUNT   (4095.0f)

volatile uint32_t cap_pb8_rise = 0U;
volatile uint32_t cap_pb8_fall = 0U;
volatile uint32_t cap_pb8_period = 0U;
volatile uint32_t cap_pb8_high = 0U;

volatile float cap_pb8_duty = 0.0f;
volatile float cap_pb8_angle = 0.0f;

volatile uint8_t cap_pb8_update_flag = 0U;

/* 调试用 */
volatile uint32_t cap_pb8_irq_count = 0U;
volatile uint32_t cap_pb8_invalid_count = 0U;

/*
 * 捕获状态：
 * 0：等待第一次上升沿
 * 1：等待下降沿
 * 2：等待下一次上升沿
 */
static volatile uint8_t cap_pb8_state = 0U;

static timer_ic_parameter_struct pb8_icinitpara;


/* 设置 PB8 捕获边沿 */
static void IC_PB8_SetPolarity(uint16_t polarity)
{
    pb8_icinitpara.icpolarity  = polarity;
    pb8_icinitpara.icselection = TIMER_IC_SELECTION_DIRECTTI;
    pb8_icinitpara.icprescaler = TIMER_IC_PSC_DIV1;

    /*
     * 滤波：
     * 0x00：无滤波，响应最快
     * 0x03：轻微滤波，抗毛刺
     *
     * 如果你的角度跳动明显，可以保留 0x03；
     * 如果捕获不灵敏，可以改成 0x00。
     */
    pb8_icinitpara.icfilter = 0x03U;

    timer_input_capture_config(TIMER3, TIMER_CH_2, &pb8_icinitpara);
}


/* 根据高电平时间和周期计算 AS5048 PWM 角度 */
static void IC_PB8_CalcAngle(void)
{
    float high_f;
    float period_f;
    float high_bits;
    float angle_count;

    if((cap_pb8_period == 0U) || (cap_pb8_high == 0U))
    {
        cap_pb8_invalid_count++;
        return;
    }

    /*
     * 正常 PWM：高电平时间必须小于周期。
     * 如果 high >= period，说明捕获错边沿或有毛刺。
     */
    if(cap_pb8_high >= cap_pb8_period)
    {
        cap_pb8_invalid_count++;
        return;
    }

    high_f   = (float)cap_pb8_high;
    period_f = (float)cap_pb8_period;

    /*
     * 普通占空比，仅用于观察。
     */
    cap_pb8_duty = high_f / period_f;

    /*
     * 将实际高电平时间换算成 AS5048 PWM clocks。
     */
    high_bits = high_f * AS5048_PWM_TOTAL_BITS / period_f;

    /*
     * 去掉固定高电平：
     * Init 12 clocks + Error_n 4 clocks = 16 clocks
     */
    angle_count = high_bits - AS5048_PWM_FIXED_HIGH_BITS;

    if(angle_count < 0.0f)
    {
        angle_count = 0.0f;
    }

    if(angle_count > AS5048_PWM_ANGLE_MAX_COUNT)
    {
        angle_count = AS5048_PWM_ANGLE_MAX_COUNT;
    }

    /*
     * 4096 个角度等级对应 0~360°。
     */
    cap_pb8_angle = angle_count * 360.0f / AS5048_PWM_ANGLE_STEPS;
}


void IC_PB8_PWM_Init(void)
{
    timer_parameter_struct timer_initpara;

    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_TIMER3);

    /*
     * PB8 -> TIMER3_CH2
     *
     * 注意：
     * PB8 现在用于输入捕获，就不能再作为 AS5048_L_CS 输出使用。
     */
    gpio_mode_set(GPIOB,
                  GPIO_MODE_AF,
                  GPIO_PUPD_NONE,
                  GPIO_PIN_8);

    gpio_output_options_set(GPIOB,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_60MHZ,
                            GPIO_PIN_8);

    /*
     * PB8 -> TIMER3_CH2
     */
    gpio_af_set(GPIOB, GPIO_AF_2, GPIO_PIN_8);

    timer_deinit(TIMER3);

    timer_struct_para_init(&timer_initpara);

    /*
     * 这里把 TIMER3 配成自由运行计数器。
     *
     * 如果 TIMER3 时钟为 200 MHz：
     * prescaler = 199，则计数频率 = 1 MHz，1 tick = 1 us。
     *
     * 注意：
     * 角度计算只用 high / period 的比例，
     * 所以即使 TIMER3 不是刚好 1 MHz，角度也不受影响。
     */
    timer_initpara.prescaler         = 199U;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 0xFFFFFFFFU;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0U;

    timer_init(TIMER3, &timer_initpara);

    timer_channel_input_struct_para_init(&pb8_icinitpara);

    /*
     * 初始先捕获上升沿。
     */
    IC_PB8_SetPolarity(TIMER_IC_POLARITY_RISING);

    timer_interrupt_flag_clear(TIMER3, TIMER_INT_FLAG_CH2);
    timer_interrupt_enable(TIMER3, TIMER_INT_CH2);

    nvic_irq_enable(TIMER3_IRQn, 2U, 0U);

    cap_pb8_rise = 0U;
    cap_pb8_fall = 0U;
    cap_pb8_period = 0U;
    cap_pb8_high = 0U;

    cap_pb8_duty = 0.0f;
    cap_pb8_angle = 0.0f;
    cap_pb8_update_flag = 0U;

    cap_pb8_irq_count = 0U;
    cap_pb8_invalid_count = 0U;

    cap_pb8_state = 0U;

    timer_enable(TIMER3);
}


void TIMER3_IRQHandler(void)
{
    uint32_t now;

    if(SET == timer_interrupt_flag_get(TIMER3, TIMER_INT_FLAG_CH2))
    {
        timer_interrupt_flag_clear(TIMER3, TIMER_INT_FLAG_CH2);

        cap_pb8_irq_count++;

        now = timer_channel_capture_value_register_read(TIMER3, TIMER_CH_2);

        if(cap_pb8_state == 0U)
        {
            /*
             * 第一次上升沿：
             * 记录高电平开始时间。
             */
            cap_pb8_rise = now;

            /*
             * 下一次捕获下降沿。
             */
            cap_pb8_state = 1U;
            IC_PB8_SetPolarity(TIMER_IC_POLARITY_FALLING);
        }
        else if(cap_pb8_state == 1U)
        {
            /*
             * 下降沿：
             * 记录高电平结束时间，并计算高电平宽度。
             */
            cap_pb8_fall = now;

            /*
             * unsigned 减法可以自然处理 32 位计数器溢出。
             */
            cap_pb8_high = cap_pb8_fall - cap_pb8_rise;

            /*
             * 下一次捕获上升沿，用来计算完整 PWM 周期。
             */
            cap_pb8_state = 2U;
            IC_PB8_SetPolarity(TIMER_IC_POLARITY_RISING);
        }
        else
        {
            /*
             * 下一次上升沿：
             * 得到完整 PWM 周期。
             */
            cap_pb8_period = now - cap_pb8_rise;

            /*
             * 计算 duty 和 angle。
             */
            IC_PB8_CalcAngle();

            /*
             * 更新 rise，为下一轮做准备。
             */
            cap_pb8_rise = now;

            /*
             * 通知 main 有新角度。
             */
            cap_pb8_update_flag = 1U;

            /*
             * 下一次捕获下降沿。
             */
            cap_pb8_state = 1U;
            IC_PB8_SetPolarity(TIMER_IC_POLARITY_FALLING);
        }
    }
}