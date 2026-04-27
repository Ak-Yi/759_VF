#include "bsp_gpio_spi.h"

void bsp_spi0_gpio_init(void)
{
    /* 1) 开时钟 */
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_GPIOD);
    rcu_periph_clock_enable(RCU_GPIOG);
    rcu_periph_clock_enable(RCU_GPIOE);
    rcu_periph_clock_enable(RCU_SPI0);

    /* 2) SPI0: PB3=SCK */
    gpio_af_set(GPIOB, GPIO_AF_5, GPIO_PIN_3);
    gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_3);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_60MHZ, GPIO_PIN_3);

    /* 3) SPI0: PD7=MOSI */
    gpio_af_set(GPIOD, GPIO_AF_5, GPIO_PIN_7);
    gpio_mode_set(GPIOD, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_7);
    gpio_output_options_set(GPIOD, GPIO_OTYPE_PP, GPIO_OSPEED_60MHZ, GPIO_PIN_7);

    /* 4) SPI0: PG9=MISO */
    gpio_af_set(GPIOG, GPIO_AF_5, GPIO_PIN_9);
    gpio_mode_set(GPIOG, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_9);
    gpio_output_options_set(GPIOG, GPIO_OTYPE_PP, GPIO_OSPEED_60MHZ, GPIO_PIN_9);

    /* 5) CS pins: PB9 / PB8 / PE0 */
    gpio_mode_set(GPIOB, GPIO_MODE_OUTPUT, GPIO_PUPD_PULLUP, GPIO_PIN_8 | GPIO_PIN_9);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_12MHZ, GPIO_PIN_8 | GPIO_PIN_9);

    gpio_mode_set(GPIOE, GPIO_MODE_OUTPUT, GPIO_PUPD_PULLUP, GPIO_PIN_0);
    gpio_output_options_set(GPIOE, GPIO_OTYPE_PP, GPIO_OSPEED_12MHZ, GPIO_PIN_0);

    /* 6) 默认全部拉高，不选中 */
    SPI0_CS_R_HIGH();
    SPI0_CS_L_HIGH();
    SPI0_CS_X_HIGH();
}

void bsp_spi0_init(void)
{
    spi_parameter_struct spi_init_struct;
    spi_i2s_deinit(SPI0);

    spi_struct_para_init(&spi_init_struct);
    spi_init_struct.trans_mode           = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.device_mode          = SPI_MASTER;
    spi_init_struct.data_size           = SPI_DATASIZE_8BIT;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;
    spi_init_struct.nss                  = SPI_NSS_SOFT;
    spi_init_struct.prescale             = SPI_PSC_16;      // 先保守一点
    spi_init_struct.endian               = SPI_ENDIAN_MSB;

    spi_init(SPI0, &spi_init_struct);
    spi_enable(SPI0);
}

uint8_t spi0_rw_byte(uint8_t txdata)
{
    while(SET == spi_i2s_flag_get(SPI0, SPI_FLAG_TXF));

    spi_i2s_data_transmit(SPI0, txdata);

    while(RESET == spi_i2s_flag_get(SPI0, SPI_FLAG_RWNE));

    return (uint8_t)spi_i2s_data_receive(SPI0);
}