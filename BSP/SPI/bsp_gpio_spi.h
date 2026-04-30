#ifndef BSP_SPI_H
#define BSP_SPI_H

#include "gd32h7xx.h"
#include <stdint.h>

#define BSP_SPI_OK        (0)
#define BSP_SPI_TIMEOUT   (-1)

void BSP_SPI0_Init(void);

/* SPI0 单字节全双工收发 */
int BSP_SPI0_Transfer8(uint8_t tx_data, uint8_t *rx_data);

#endif