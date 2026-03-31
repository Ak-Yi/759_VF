/**
  ******************************************************************************
  * @file        main.c
  * @author     embedfire
  * @version     V1.0
  * @date        2023
  * @brief       CAN双机通讯例程FD模式
  ******************************************************************************
  * @attention
  *
  * 实验平台：野火 GDH759IMK6-GD32开发板 
  * 论坛      ：http://www.firebbs.cn
  * 官网      ：https://embedfire.com/
  * 淘宝      ：https://yehuosm.tmall.com/
  *
  ******************************************************************************
  */ 

#include "gd32h7xx.h"
#include "usart/bsp_usart.h"
#include "can/bsp_can_fd.h"
#include "led/bsp_gpio_led.h"
#include "key/bsp_gpio_key.h"
#include <stdio.h>
#include "string.h"
#include "systick/systick.h"

can_mailbox_descriptor_struct transmit_message;
can_mailbox_descriptor_struct receive_message;
FlagStatus can2_receive_flag = 0;

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
    uint8_t i = 0U;
    uint32_t timeout = 0xFFFFFFU;

    /* 使能cpu高速缓存*/ 
    SCB_EnableICache();     // 使能 I-Cache
    SCB_EnableDCache();     // 使能 D-Cache
    
    /* 嵌套向量中断控制器组选择 */
    /* 提示 NVIC_PriorityGroupConfig() 在整个工程只需要调用一次来配置优先级分组*/
    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0); 
      
    /* 初始化调试串口 */
    USART_Config();
    
    /* 初始化LED */
    LED_GPIO_Config();	
    
    LED1_OFF;   //发送状态
    LED2_ON;    //接收状态
    
	/*初始化can,在中断接收CAN数据包*/
	CAN_Config();
    
    can_struct_para_init(CAN_MDSC_STRUCT, &transmit_message);
    can_struct_para_init(CAN_MDSC_STRUCT, &receive_message);
    
    /* 初始化接收邮箱 */
    Init_RxMes(&receive_message);
    
    /* 初始化按键 */
    KEY_GPIO_Config();
    
    printf("欢迎使用野火教程——CAN双机通讯实验例程FD模式!\r\n");

    
    
    while(1)
    {
        /*按一次按键发送一次数据*/
		if(	Key_Scan(KEY1_GPIO_PORT,KEY1_GPIO_PIN) == KEY_ON)
		{
            LED1_ON;   //发送状态
            LED2_OFF;    //接收状态
			/*设置要发送的报文*/
			CAN_SetMsg(&transmit_message);  //设置帧内容
			/*把报文存储到发送邮箱，发送*/
            can_mailbox_config(CANX, CAN_TRANSMIT_NUM, &transmit_message);   //配置好的发送报文参数（ID、数据、帧类型等）写入 CANX 外设的 CAN_TRANSMIT_NUM 号发送邮箱；硬件自动发送
            while((RESET == can_flag_get(CANX, CAN_FLAG_MB0)) && (0U != timeout)) 
            {
                timeout--;
            }
            

            timeout = 0xFFFFFFU;

			printf("\r\n已使用CAN发送数据包！\r\n"); 			
			printf("\r\n发送的报文内容为：\r\n");
			printf("\r\n 标准ID号ExtId：0x%x \r\n",transmit_message.id);
			CAN_DEBUG_ARRAY((uint8_t *)(transmit_message.data),3); 
            if(SET == can2_receive_flag)
            {			
                can2_receive_flag = RESET;
							printf("\r\n接收成功！\r\n"); 
              printf("\r\nCAN2 receive data: \r\n");
            CAN_DEBUG_ARRAY((uint8_t *)(receive_message.data),3); 
            Init_RxMes(&receive_message);   //清空接收缓存
                printf("\r\n通讯成功！\r\n"); 
            }
            else
            {
                printf("\r\n通讯失败！\r\n"); 
            }
            LED1_OFF;   //发送状态
            LED2_ON;    //接收状态
		}

       
    }
}

/*********************************************END OF FILE**********************/

