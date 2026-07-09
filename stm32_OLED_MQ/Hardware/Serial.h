#ifndef __SERIAL_H
#define __SERIAL_H

#include <stdio.h>
#include "stm32f10x.h"

/* ========== 基础函数 ========== */
void Serial_Init(void);
void Serial_SendByte(uint8_t Byte);
void Serial_SendArray(uint8_t *Array, uint16_t Length);
void Serial_SendString(char *String);
void Serial_SendNumber(uint32_t Number, uint8_t Length);
void Serial_Printf(char *format, ...);

/* ========== 数据包收发函数 ========== */
void Serial_SendPacket(char *data);                     // 发送文本数据包 @数据\r\n
uint8_t Serial_GetRxFlag(void);                         // 获取接收完成标志
void Serial_GetRxPacket(uint8_t *buf, uint8_t *len);    // 获取接收到的数据包

#endif
