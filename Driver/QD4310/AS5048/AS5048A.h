#ifndef __AS5048A_H
#define __AS5048A_H

#include "gd32h7xx.h"
#include <stdint.h>

/* 寄存器地址 */
#define CMD_ANGLE          0x3FFFU
#define CMD_READ_MAG       0x3FFEU
#define CMD_READ_DIAG      0x3FFDU
#define CMD_NOP            0x0000U
#define CMD_CLEAR_ERROR    0x0001U
#define CMD_ProgramControl 0x0003U
#define CMD_OTPHigh        0x0016U
#define CMD_OTPLow         0x0017U

typedef enum
{
    AS5048A_DEV_L = 0,
    AS5048A_DEV_R
} AS5048A_DEV;

extern uint8_t as5048a_l_error_flag;
extern uint8_t as5048a_r_error_flag;

void AS5048A_Init(void);

uint8_t parity_even(uint16_t v);
uint16_t AS5048A_SPI_WriteWord(AS5048A_DEV dev, uint16_t txdata);

uint16_t Read_As5048A_Reg(AS5048A_DEV dev, uint16_t cmd);
uint16_t Read_As5048A_L_Reg(uint16_t cmd);
uint16_t Read_As5048A_R_Reg(uint16_t cmd);

uint16_t Read_As5048A_Value(AS5048A_DEV dev, uint16_t cmd);
uint16_t Read_As5048A_L_Angle(void);
uint16_t Read_As5048A_R_Angle(void);

float Read_As5048A_L_Angle_Deg(void);
float Read_As5048A_R_Angle_Deg(void);

#endif