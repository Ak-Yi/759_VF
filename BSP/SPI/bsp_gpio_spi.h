#ifndef __BSP_SPI0_H
#define __BSP_SPI0_H

#include "gd32h7xx.h"

/* CS pins */
#define SPI0_CS_R_PORT      GPIOB
#define SPI0_CS_R_PIN       GPIO_PIN_9

#define SPI0_CS_L_PORT      GPIOB
#define SPI0_CS_L_PIN       GPIO_PIN_8

#define SPI0_CS_X_PORT      GPIOE
#define SPI0_CS_X_PIN       GPIO_PIN_0

/* CS control */
#define SPI0_CS_R_LOW()     gpio_bit_reset(SPI0_CS_R_PORT, SPI0_CS_R_PIN)
#define SPI0_CS_R_HIGH()    gpio_bit_set(SPI0_CS_R_PORT, SPI0_CS_R_PIN)

#define SPI0_CS_L_LOW()     gpio_bit_reset(SPI0_CS_L_PORT, SPI0_CS_L_PIN)
#define SPI0_CS_L_HIGH()    gpio_bit_set(SPI0_CS_L_PORT, SPI0_CS_L_PIN)

#define SPI0_CS_X_LOW()     gpio_bit_reset(SPI0_CS_X_PORT, SPI0_CS_X_PIN)
#define SPI0_CS_X_HIGH()    gpio_bit_set(SPI0_CS_X_PORT, SPI0_CS_X_PIN)

void bsp_spi0_gpio_init(void);
void bsp_spi0_init(void);
uint8_t spi0_rw_byte(uint8_t txdata);

#endif