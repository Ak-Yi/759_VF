#ifndef BSP_AS5048_H
#define BSP_AS5048_H

#include "gd32h7xx.h"
#include <stdint.h>

typedef enum
{
    AS5048_ID_X = 0,
    AS5048_ID_R,
    AS5048_ID_L
} as5048_id_t;

typedef enum
{
    AS5048_STATUS_OK = 0,
    AS5048_STATUS_SPI_TIMEOUT,
    AS5048_STATUS_PARITY_ERROR,
    AS5048_STATUS_SENSOR_ERROR,
    AS5048_STATUS_ID_ERROR
} as5048_status_t;

void AS5048_Init(void);

as5048_status_t AS5048_ReadRaw(as5048_id_t id, uint16_t *raw_angle);
as5048_status_t AS5048_ReadDegree(as5048_id_t id, float *degree);

as5048_status_t AS5048_ReadX_Raw(uint16_t *raw_angle);
as5048_status_t AS5048_ReadR_Raw(uint16_t *raw_angle);
as5048_status_t AS5048_ReadL_Raw(uint16_t *raw_angle);

as5048_status_t AS5048_ReadX_Degree(float *degree);
as5048_status_t AS5048_ReadR_Degree(float *degree);
as5048_status_t AS5048_ReadL_Degree(float *degree);

#endif