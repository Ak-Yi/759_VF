#include "gd32h7xx.h"
#include "bsp_gpio_pwm.h"
#include "vf.h"
#include "gd32h7xx_timer.h"
#include "systick.h"
#include "AS5048A.h"
#include "bsp_input_capture.h"

/* V/f 控制循环频率
 * 100us 一次 = 10kHz
 * 必须和 vf.c 里的 VF_CTRL_TS = 0.0001f 对应
 */
#define VF_LOOP_HZ 10000U

can_mailbox_descriptor_struct transmit_message;
can_mailbox_descriptor_struct receive_message;
FlagStatus can2_receive_flag = 0;

volatile int i;
volatile float angle_pb8 = 0.0f;
volatile float duty_pb8 = 0.0f;

/* SysTick 初始化为 100us 中断一次 */
static void systick_init_100us(void)
{
    SysTick_Config(SystemCoreClock / VF_LOOP_HZ);
}



int main(void)
{
    /* 更新系统时钟变量 */
    SystemCoreClockUpdate();

    /* 初始化 PWM 底层 */
    PWM_Init();

   IC_PB8_PWM_Init();
	
    /* 初始化 V/f 控制参数 */
    VF_Drive_Init();


    /* 设置 V/f 参数
     * 参数分别是：
     * gain    : V/f 增益
     * boost   : 低频补偿
     * mod_max : 最大调制比
     */
    VF_Drive_SetVF(0.02f, 0.03f, 0.80f);

    /* 设置频率斜坡步长 */
   VF_Drive_SetRamp(0.01f);

	/* 启动 100us 周期中断 */
  systick_init_100us();

    /* 使能 PWM 输出 */
    VF_Drive_Enable();

    /* 先从低频开始 */
   VF_Drive_SetFreq(20.0f);
	 



    while(1)
    {

i+=2;
			i-=1;
			
        if(cap_pb8_update_flag != 0U)
        {
            cap_pb8_update_flag = 0U;

            angle_pb8 = cap_pb8_angle;
            duty_pb8  = cap_pb8_duty;

            /*
             * Keil Watch 里看：
             * angle_pb8
             * duty_pb8
             * cap_pb8_high
             * cap_pb8_period
             */
        }



			
			
    }
}

