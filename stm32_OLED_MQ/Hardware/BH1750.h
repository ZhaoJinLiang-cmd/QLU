#ifndef __BH1750_H
#define __BH1750_H

#include "stm32f10x.h"
#include "IIC.h"    

/* BH1750 7位地址，ADDR = GND */
#define BH1750_ADDR_W   0x46   // 写地址
#define BH1750_ADDR_R   0x47   // 读地址

/* 常用指令 */
#define CMD_POWER_ON    0x01   // 上电
#define CMD_RESET       0x07   // 复位
#define CMD_CONT_H_MODE 0x10   // 连续高分辨率模式，1 lux 分辨率，测量时间约120ms

void BH1750_Init(void);
uint16_t BH1750_ReadLight(void);
void BH1750_SendCommand(uint8_t cmd);
uint16_t BH1750_ReadLight_OneShot(void);

#endif
