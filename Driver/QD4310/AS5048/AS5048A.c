#include "AS5048A.h"

/* 你自己的GPIO定义，按实际工程调整 */
#define AS5048A_CS_L_PORT      GPIOB
#define AS5048A_CS_L_PIN       GPIO_PIN_8

#define AS5048A_CS_R_PORT      GPIOB
#define AS5048A_CS_R_PIN       GPIO_PIN_9

#define AS5048A_CS_L_LOW()     gpio_bit_reset(AS5048A_CS_L_PORT, AS5048A_CS_L_PIN)
#define AS5048A_CS_L_HIGH()    gpio_bit_set(AS5048A_CS_L_PORT, AS5048A_CS_L_PIN)

#define AS5048A_CS_R_LOW()     gpio_bit_reset(AS5048A_CS_R_PORT, AS5048A_CS_R_PIN)
#define AS5048A_CS_R_HIGH()    gpio_bit_set(AS5048A_CS_R_PORT, AS5048A_CS_R_PIN)

/* 两个传感器各自的错误标志 */
uint8_t as5048a_l_error_flag = 0;
uint8_t as5048a_r_error_flag = 0;

static void AS5048A_Select(AS5048A_DEV dev)
{
    if(dev == AS5048A_DEV_L){
        AS5048A_CS_L_LOW();
    }else{
        AS5048A_CS_R_LOW();
    }
}

static void AS5048A_Deselect(AS5048A_DEV dev)
{
    if(dev == AS5048A_DEV_L){
        AS5048A_CS_L_HIGH();
    }else{
        AS5048A_CS_R_HIGH();
    }
}

static uint8_t* AS5048A_GetErrorFlagPtr(AS5048A_DEV dev)
{
    if(dev == AS5048A_DEV_L){
        return &as5048a_l_error_flag;
    }else{
        return &as5048a_r_error_flag;
    }
}

/**
 * @brief  AS5048A初始化
 * @note   这里只初始化CS脚。SPI0本身建议放到你的bsp_spi0里统一初始化。
 */
void AS5048A_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOB);

    /* PB8 / PB9 作为片选输出 */
    gpio_mode_set(GPIOB, GPIO_MODE_OUTPUT, GPIO_PUPD_PULLUP, GPIO_PIN_8 | GPIO_PIN_9);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_12MHZ, GPIO_PIN_8 | GPIO_PIN_9);

    AS5048A_CS_L_HIGH();
    AS5048A_CS_R_HIGH();
}

/**
 * @brief  计算16位数据的偶校验
 * @retval 返回1表示当前bit中1的个数为奇数，需要把bit15置1
 */
uint8_t parity_even(uint16_t v)
{
    if(v == 0U){
        return 0U;
    }

    v ^= v >> 8;
    v ^= v >> 4;
    v ^= v >> 2;
    v ^= v >> 1;

    return (uint8_t)(v & 0x1U);
}

/**
 * @brief  对指定传感器发送/接收一个16位字
 * @note   参考你给的官方驱动：每次传输都单独拉低/拉高CS
 */
uint16_t AS5048A_SPI_WriteWord(AS5048A_DEV dev, uint16_t txdata)
{
    uint16_t rxdata = 0U;

    AS5048A_Select(dev);

    /* 如有需要可插入极短延时 */

    /* 等待TX FIFO可写 */
    while(SET == spi_i2s_flag_get(SPI0, SPI_FLAG_TXF));

    /* 发送高字节 */
    spi_i2s_data_transmit(SPI0, (txdata >> 8) & 0xFFU);
    while(RESET == spi_i2s_flag_get(SPI0, SPI_FLAG_RWNE));
    rxdata = ((uint16_t)spi_i2s_data_receive(SPI0)) << 8;

    /* 等待TX FIFO可写 */
    while(SET == spi_i2s_flag_get(SPI0, SPI_FLAG_TXF));

    /* 发送低字节 */
    spi_i2s_data_transmit(SPI0, txdata & 0xFFU);
    while(RESET == spi_i2s_flag_get(SPI0, SPI_FLAG_RWNE));
    rxdata |= (uint16_t)spi_i2s_data_receive(SPI0);

    AS5048A_Deselect(dev);

    return rxdata;
}

/**
 * @brief  读取指定寄存器
 * @note   参考官方驱动：先发READ命令，再发NOP取回响应
 */
uint16_t Read_As5048A_Reg(AS5048A_DEV dev, uint16_t cmd)
{
    uint16_t data = 0U;
    uint16_t res;
    uint16_t command;
    uint8_t *p_error;

    p_error = AS5048A_GetErrorFlagPtr(dev);

    /* 第1帧：发送读命令，bit14=1表示读 */
    command = 0x4000U;
    command |= (cmd & 0x3FFFU); /* 0011 1111 1111 1111 低14位为命令 */
    command |= ((uint16_t)parity_even(command) << 15);

    (void)AS5048A_SPI_WriteWord(dev, command);

    /* 第2帧：发送NOP，读取上一帧响应 */
    command = 0x4000U;
    command |= CMD_NOP;
    command |= ((uint16_t)parity_even(command) << 15);

    res = AS5048A_SPI_WriteWord(dev, command);  /*返回读取的数据*/

    *p_error = 1U;

    /* bit14=0 表示无错误，低14位为数据 */
    if((res & (1U << 14)) == 0U){
        data = (res & 0x3FFFU);

        /* 参考官方驱动：用返回数据再做一次校验判断 */
        *p_error = (uint8_t)(parity_even(data) ^ (res >> 15));
    }else{
        /* 清错误 */
        command = 0x4000U;
        command |= CMD_CLEAR_ERROR;
        command |= ((uint16_t)parity_even(command) << 15);

        (void)AS5048A_SPI_WriteWord(dev, command);
    }

    return data;
}

uint16_t Read_As5048A_L_Reg(uint16_t cmd)
{
    return Read_As5048A_Reg(AS5048A_DEV_L, cmd);
}

uint16_t Read_As5048A_R_Reg(uint16_t cmd)
{
    return Read_As5048A_Reg(AS5048A_DEV_R, cmd);
}

/**
 * @brief  读取数据并检查错误标志
 */
uint16_t Read_As5048A_Value(AS5048A_DEV dev, uint16_t cmd)
{
    uint16_t val;
    uint8_t *p_error;

    p_error = AS5048A_GetErrorFlagPtr(dev);

    val = Read_As5048A_Reg(dev, cmd);

    if(*p_error){
        val = 0U;
    }

    return val;
}

uint16_t Read_As5048A_L_Angle(void)
{
    return Read_As5048A_Value(AS5048A_DEV_L, CMD_ANGLE);
}

uint16_t Read_As5048A_R_Angle(void)
{
    return Read_As5048A_Value(AS5048A_DEV_R, CMD_ANGLE);
}

float Read_As5048A_L_Angle_Deg(void)
{
    uint16_t raw = Read_As5048A_L_Angle();
    return ((float)raw * 360.0f) / 16384.0f;
}

float Read_As5048A_R_Angle_Deg(void)
{
    uint16_t raw = Read_As5048A_R_Angle();
    return ((float)raw * 360.0f) / 16384.0f;
}