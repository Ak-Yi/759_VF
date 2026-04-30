#include "AS5048A.h"
#include "bsp_gpio_spi.h"

/* ==================== AS5048 CS 引脚定义 ==================== */
/*
 * 按你的原理图：
 *
 * AS5048_X_CS -> PE0
 * AS5048_R_CS -> PB9
 * AS5048_L_CS -> PB8
 */
#define AS5048_CS_X_PORT   GPIOE
#define AS5048_CS_X_PIN    GPIO_PIN_0

#define AS5048_CS_R_PORT   GPIOB
#define AS5048_CS_R_PIN    GPIO_PIN_9

#define AS5048_CS_L_PORT   GPIOB
#define AS5048_CS_L_PIN    GPIO_PIN_8


/* ==================== AS5048 寄存器定义 ==================== */
#define AS5048_REG_NOP       (0x0000U)
#define AS5048_REG_CLEARERR  (0x0001U)
#define AS5048_REG_ANGLE     (0x3FFFU)

#define AS5048_READ_BIT      (0x4000U)
#define AS5048_PARITY_BIT    (0x8000U)

#define AS5048_DATA_MASK     (0x3FFFU)
#define AS5048_ERROR_FLAG    (0x4000U)


static void AS5048_DelayShort(void)
{
    volatile uint32_t i;

    for(i = 0U; i < 200U; i++)
    {
        __NOP();
    }
}

/*
 * 返回 1：value 中 1 的个数为奇数
 * 返回 0：value 中 1 的个数为偶数
 */
static uint8_t AS5048_ParityOdd(uint16_t value)
{
    value ^= value >> 8;
    value ^= value >> 4;
    value ^= value >> 2;
    value ^= value >> 1;

    return (uint8_t)(value & 0x1U);
}

/*
 * AS5048 使用偶校验。
 * 构造读命令：
 * bit15    : even parity
 * bit14    : read = 1
 * bit13~0  : register address
 */
static uint16_t AS5048_MakeReadCmd(uint16_t addr)
{
    uint16_t cmd;

    cmd = AS5048_READ_BIT | (addr & AS5048_DATA_MASK);

    /*
     * 如果 bit14~bit0 的 1 个数是奇数，
     * 则 bit15 置 1，使整个 16bit 变成偶校验。
     */
    if(AS5048_ParityOdd(cmd) != 0U)
    {
        cmd |= AS5048_PARITY_BIT;
    }

    return cmd;
}

static as5048_status_t AS5048_GetCS(as5048_id_t id,
                                    uint32_t *port,
                                    uint32_t *pin)
{
    if((port == 0) || (pin == 0))
    {
        return AS5048_STATUS_ID_ERROR;
    }

    switch(id)
    {
        case AS5048_ID_X:
            *port = AS5048_CS_X_PORT;
            *pin  = AS5048_CS_X_PIN;
            break;

        case AS5048_ID_R:
            *port = AS5048_CS_R_PORT;
            *pin  = AS5048_CS_R_PIN;
            break;

        case AS5048_ID_L:
            *port = AS5048_CS_L_PORT;
            *pin  = AS5048_CS_L_PIN;
            break;

        default:
            return AS5048_STATUS_ID_ERROR;
    }

    return AS5048_STATUS_OK;
}

static void AS5048_CS_Low(as5048_id_t id)
{
    uint32_t port;
    uint32_t pin;

    if(AS5048_GetCS(id, &port, &pin) == AS5048_STATUS_OK)
    {
        gpio_bit_reset(port, pin);
    }
}

static void AS5048_CS_High(as5048_id_t id)
{
    uint32_t port;
    uint32_t pin;

    if(AS5048_GetCS(id, &port, &pin) == AS5048_STATUS_OK)
    {
        gpio_bit_set(port, pin);
    }
}

/*
 * AS5048 逻辑 16bit 传输。
 *
 * 底层 SPI0 配置为 8bit，这里在 CS 拉低期间连续发送两个 byte：
 * tx 高 8 位 -> rx 高 8 位
 * tx 低 8 位 -> rx 低 8 位
 *
 * CS 在整个 16 clocks 期间保持低电平。
 */
static as5048_status_t AS5048_Transfer16(as5048_id_t id,
                                         uint16_t tx_data,
                                         uint16_t *rx_data)
{
    uint8_t tx_h;
    uint8_t tx_l;
    uint8_t rx_h;
    uint8_t rx_l;

    if(rx_data == 0)
    {
        return AS5048_STATUS_SPI_TIMEOUT;
    }

    tx_h = (uint8_t)((tx_data >> 8) & 0xFFU);
    tx_l = (uint8_t)(tx_data & 0xFFU);

    AS5048_CS_Low(id);
  //  AS5048_DelayShort();

    if(BSP_SPI0_Transfer8(tx_h, &rx_h) != BSP_SPI_OK)
    {
        AS5048_CS_High(id);
        return AS5048_STATUS_SPI_TIMEOUT;
    }

    if(BSP_SPI0_Transfer8(tx_l, &rx_l) != BSP_SPI_OK)
    {
        AS5048_CS_High(id);
        return AS5048_STATUS_SPI_TIMEOUT;
    }

    AS5048_DelayShort();
    AS5048_CS_High(id);
    AS5048_DelayShort();

    *rx_data = ((uint16_t)rx_h << 8) | rx_l;

    return AS5048_STATUS_OK;
}

static void AS5048_CS_GPIO_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOE);
    rcu_periph_clock_enable(RCU_GPIOB);

    /*
     * PE0 -> AS5048_X_CS
     */
    gpio_mode_set(GPIOE,
                  GPIO_MODE_OUTPUT,
                  GPIO_PUPD_NONE,
                  GPIO_PIN_0);

    gpio_output_options_set(GPIOE,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_60MHZ,
                            GPIO_PIN_0);

    gpio_bit_set(GPIOE, GPIO_PIN_0);

    /*
     * PB9 -> AS5048_R_CS
     * PB8 -> AS5048_L_CS
     */
    gpio_mode_set(GPIOB,
                  GPIO_MODE_OUTPUT,
                  GPIO_PUPD_NONE,
                  GPIO_PIN_8 | GPIO_PIN_9);

    gpio_output_options_set(GPIOB,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_60MHZ,
                            GPIO_PIN_8 | GPIO_PIN_9);

    gpio_bit_set(GPIOB, GPIO_PIN_8 | GPIO_PIN_9);
}

static void AS5048_ClearError(as5048_id_t id)
{
    uint16_t dummy;

    /*
     * 清错误标志也是两帧：
     * 1. 发送读 CLEARERR 命令
     * 2. 发送 NOP，读回结果
     */
    (void)AS5048_Transfer16(id,
                            AS5048_MakeReadCmd(AS5048_REG_CLEARERR),
                            &dummy);

    (void)AS5048_Transfer16(id,
                            AS5048_REG_NOP,
                            &dummy);
}

void AS5048_Init(void)
{
    /*
     * 先初始化 CS，并全部拉高。
     * 这样可以避免 SPI 初始化过程中误选中 AS5048。
     */
    AS5048_CS_GPIO_Init();

    /*
     * 再初始化 SPI0。
     */
    BSP_SPI0_Init();

    /*
     * 调试阶段先不要清错误。
     * 否则初始化阶段就会进行 SPI 通信，
     * 一旦 SPI flag 配置不对，就会卡在初始化里。
     */
    // AS5048_ClearError(AS5048_ID_X);
    // AS5048_ClearError(AS5048_ID_R);
    // AS5048_ClearError(AS5048_ID_L);
}

as5048_status_t AS5048_ReadRaw(as5048_id_t id, uint16_t *raw_angle)
{
    uint16_t cmd;
    uint16_t rx;
    as5048_status_t status;

    if(raw_angle == 0)
    {
        return AS5048_STATUS_SPI_TIMEOUT;
    }

    cmd = AS5048_MakeReadCmd(AS5048_REG_ANGLE);

    /*
     * AS5048 读寄存器需要两帧：
     *
     * 第 1 帧：发送读角度命令，返回值忽略；
     * 第 2 帧：发送 NOP，返回上一帧请求的角度数据。
     */
    status = AS5048_Transfer16(id, cmd, &rx);
    if(status != AS5048_STATUS_OK)
    {
        return status;
    }

    status = AS5048_Transfer16(id, AS5048_REG_NOP, &rx);
    if(status != AS5048_STATUS_OK)
    {
        return status;
    }

    /*
     * 返回帧整体也应为偶校验。
     * 如果 16bit 中 1 的个数是奇数，说明校验错误。
     */
    if(AS5048_ParityOdd(rx) != 0U)
    {
        return AS5048_STATUS_PARITY_ERROR;
    }

    /*
     * bit14 是 error flag。
     */
    if((rx & AS5048_ERROR_FLAG) != 0U)
    {
        AS5048_ClearError(id);
        return AS5048_STATUS_SENSOR_ERROR;
    }

    *raw_angle = (uint16_t)(rx & AS5048_DATA_MASK);

    return AS5048_STATUS_OK;
}

as5048_status_t AS5048_ReadDegree(as5048_id_t id, float *degree)
{
    uint16_t raw;
    as5048_status_t status;

    if(degree == 0)
    {
        return AS5048_STATUS_SPI_TIMEOUT;
    }

    status = AS5048_ReadRaw(id, &raw);

    if(status != AS5048_STATUS_OK)
    {
        *degree = -1.0f;
        return status;
    }

    /*
     * AS5048 是 14bit，范围 0~16383。
     */
    *degree = ((float)raw) * 360.0f / 16384.0f;

    return AS5048_STATUS_OK;
}

as5048_status_t AS5048_ReadX_Raw(uint16_t *raw_angle)
{
    return AS5048_ReadRaw(AS5048_ID_X, raw_angle);
}

as5048_status_t AS5048_ReadR_Raw(uint16_t *raw_angle)
{
    return AS5048_ReadRaw(AS5048_ID_R, raw_angle);
}

as5048_status_t AS5048_ReadL_Raw(uint16_t *raw_angle)
{
    return AS5048_ReadRaw(AS5048_ID_L, raw_angle);
}

as5048_status_t AS5048_ReadX_Degree(float *degree)
{
    return AS5048_ReadDegree(AS5048_ID_X, degree);
}

as5048_status_t AS5048_ReadR_Degree(float *degree)
{
    return AS5048_ReadDegree(AS5048_ID_R, degree);
}

as5048_status_t AS5048_ReadL_Degree(float *degree)
{
    return AS5048_ReadDegree(AS5048_ID_L, degree);
}