#include "bsp_gpio_spi.h"

/* 超时计数，防止 SPI 卡死 */
#define BSP_SPI_TIMEOUT_COUNT   (1000000UL)

static int BSP_SPI0_WaitFlag(uint32_t flag, FlagStatus state)
{
    uint32_t timeout = BSP_SPI_TIMEOUT_COUNT;

    while(spi_i2s_flag_get(SPI0, flag) != state)
    {
        if(timeout-- == 0U)
        {
            return BSP_SPI_TIMEOUT;
        }
    }

    return BSP_SPI_OK;
}

void BSP_SPI0_Init(void)
{
    spi_parameter_struct spi_init_struct;

    /*
     * GD32H759IMT6 SPI0 pins:
     *
     * PB3 -> SPI0_SCK   AF3
     * PG9 -> SPI0_MISO  AF4
     * PD7 -> SPI0_MOSI  AF1
     */

    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_GPIOG);
    rcu_periph_clock_enable(RCU_GPIOD);
    rcu_periph_clock_enable(RCU_SPI0);

    /* PB3 -> SPI0_SCK */
    gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_3);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_60MHZ, GPIO_PIN_3);
    gpio_af_set(GPIOB, GPIO_AF_3, GPIO_PIN_3);

    /* PG9 -> SPI0_MISO */
    gpio_mode_set(GPIOG, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_9);
    gpio_output_options_set(GPIOG, GPIO_OTYPE_PP, GPIO_OSPEED_60MHZ, GPIO_PIN_9);
    gpio_af_set(GPIOG, GPIO_AF_4, GPIO_PIN_9);

    /* PD7 -> SPI0_MOSI */
    gpio_mode_set(GPIOD, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_7);
    gpio_output_options_set(GPIOD, GPIO_OTYPE_PP, GPIO_OSPEED_60MHZ, GPIO_PIN_7);
    gpio_af_set(GPIOD, GPIO_AF_1, GPIO_PIN_7);

    /* SPI0 peripheral init */
    spi_i2s_deinit(SPI0);
    spi_struct_para_init(&spi_init_struct);

    spi_init_struct.trans_mode           = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.device_mode          = SPI_MASTER;

    /*
     * 底层用 8bit 收发。
     * AS5048 的 16bit 命令在上层拆成两个 byte 发送。
     */
    spi_init_struct.data_size            = SPI_DATASIZE_8BIT;

    /*
     * AS5048A 常用 SPI Mode 1:
     * CPOL = 0, CPHA = 1
     */
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_2EDGE;

    /* 软件片选，CS 由 AS5048 驱动层手动控制 */
    spi_init_struct.nss                  = SPI_NSS_SOFT;

    /*
     * 先用低速调通。
     * 调通后可以逐步改为 SPI_PSC_128 / SPI_PSC_64 / SPI_PSC_32。
     */
    spi_init_struct.prescale             = SPI_PSC_256;

    spi_init_struct.endian               = SPI_ENDIAN_MSB;

    spi_init(SPI0, &spi_init_struct);

    /*
     * GD32H7 SPI FIFO 架构，8bit 访问时开启 byte access。
     * 不使用 16bit data_size，避免 FIFO 打包和访问宽度问题。
     */
    spi_byte_access_enable(SPI0);

    /*
     * current data number = 0，表示不限制连续传输数量。
     * 适合软件 CS 管理的普通 SPI 外设。
     */
    spi_current_data_num_config(SPI0, 0U);

    spi_enable(SPI0);

    /*
     * GD32H7 主机模式需要启动传输。
     * 这里启动一次，后续通过写 TX FIFO 产生时钟。
     */
    spi_master_transfer_start(SPI0, SPI_TRANS_START);
}

int BSP_SPI0_Transfer8(uint8_t tx_data, uint8_t *rx_data)
{
    uint32_t dummy;

    if(rx_data == 0)
    {
        return BSP_SPI_TIMEOUT;
    }

    /*
     * 清除可能残留的错误标志。
     * 这些是 GD32H7 SPI 状态清除位。
     */
    spi_i2s_flag_clear(SPI0,
                       SPI_STATC_TXURERRC |
                       SPI_STATC_RXORERRC |
                       SPI_STATC_CRCERRC   |
                       SPI_STATC_FERRC     |
                       SPI_STATC_CONFERRC);

    /*
     * 如果 RX FIFO 里有旧数据，先读掉。
     * 避免下一次读到上一次残留的数据。
     */
    while(spi_i2s_flag_get(SPI0, SPI_FLAG_RP) == SET)
    {
        dummy = spi_i2s_data_receive(SPI0);
        (void)dummy;
    }

    /* 等待 TX FIFO 可以写 */
    if(BSP_SPI0_WaitFlag(SPI_FLAG_TP, SET) != BSP_SPI_OK)
    {
        return BSP_SPI_TIMEOUT;
    }

    /* 写入 1 byte */
    spi_i2s_data_transmit(SPI0, tx_data);

    /* 等待 RX FIFO 有数据 */
    if(BSP_SPI0_WaitFlag(SPI_FLAG_RP, SET) != BSP_SPI_OK)
    {
        return BSP_SPI_TIMEOUT;
    }

    *rx_data = (uint8_t)spi_i2s_data_receive(SPI0);

    return BSP_SPI_OK;
}