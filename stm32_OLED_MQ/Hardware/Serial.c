#include "stm32f10x.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define PACKET_START    '@'         // 包头
#define PACKET_END_1    '\r'        // 包尾第一字节
#define PACKET_END_2    '\n'        // 包尾第二字节
#define RX_BUF_SIZE     128         // 接收缓冲区大小

uint8_t Serial_RxData;              // 单字节接收变量
uint8_t Serial_RxFlag;              // 接收完成标志
uint8_t Serial_RxPacket[RX_BUF_SIZE]; // 接收数据包缓冲区
uint8_t Serial_RxPacketLen;         // 接收到的数据包长度

/**
  * 函    数：串口初始化
  */
void Serial_Init(void)
{
    /*开启时钟*/
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    
    /*GPIO初始化 - PA9 TX 复用推挽输出*/
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    /*GPIO初始化 - PA10 RX 上拉输入*/
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    /*USART初始化 - 115200, 8N1*/
    USART_InitTypeDef USART_InitStructure;
    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART1, &USART_InitStructure);
    
    /*中断输出配置*/
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    
    /*NVIC中断分组*/
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    
    /*NVIC配置*/
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStructure);
    
    /*USART使能*/
    USART_Cmd(USART1, ENABLE);
}

/* ========== 发送函数（保持不变）========== */

void Serial_SendByte(uint8_t Byte)
{
    USART_SendData(USART1, Byte);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
}

void Serial_SendArray(uint8_t *Array, uint16_t Length)
{
    uint16_t i;
    for (i = 0; i < Length; i++)
    {
        Serial_SendByte(Array[i]);
    }
}

void Serial_SendString(char *String)
{
    uint8_t i;
    for (i = 0; String[i] != '\0'; i++)
    {
        Serial_SendByte(String[i]);
    }
}

uint32_t Serial_Pow(uint32_t X, uint32_t Y)
{
    uint32_t Result = 1;
    while (Y--)
    {
        Result *= X;
    }
    return Result;
}

void Serial_SendNumber(uint32_t Number, uint8_t Length)
{
    uint8_t i;
    for (i = 0; i < Length; i++)
    {
        Serial_SendByte(Number / Serial_Pow(10, Length - i - 1) % 10 + '0');
    }
}

int fputc(int ch, FILE *f)
{
    Serial_SendByte(ch);
    return ch;
}

void Serial_Printf(char *format, ...)
{
    char String[100];
    va_list arg;
    va_start(arg, format);
    vsprintf(String, format, arg);
    va_end(arg);
    Serial_SendString(String);
}

/* ========== 新增：文本数据包发送函数 ========== */

/**
  * 函    数：发送文本数据包（格式：@数据\r\n）
  * 参    数：data 要发送的数据字符串（不含包头包尾）
  * 返 回 值：无
  */
void Serial_SendPacket(char *data)
{
    Serial_SendByte(PACKET_START);      // 发送包头 @
    Serial_SendString(data);             // 发送数据内容
    Serial_SendByte(PACKET_END_1);       // 发送 \r
    Serial_SendByte(PACKET_END_2);       // 发送 \n
}

/**
  * 函    数：获取串口接收标志位
  * 返 回 值：1=接收到完整数据包，0=未接收完成
  */
uint8_t Serial_GetRxFlag(void)
{
    if (Serial_RxFlag == 1)
    {
        Serial_RxFlag = 0;
        return 1;
    }
    return 0;
}

/**
  * 函    数：获取接收到的数据包
  * 参    数：buf  用于存放数据的缓冲区
  * 参    数：len  接收到的数据长度（输出参数）
  * 返 回 值：无
  */
void Serial_GetRxPacket(uint8_t *buf, uint8_t *len)
{
    uint8_t i;
    for (i = 0; i < Serial_RxPacketLen; i++)
    {
        buf[i] = Serial_RxPacket[i];
    }
    buf[i] = '\0';          // 添加字符串结束符
    *len = Serial_RxPacketLen;
}

/**
  * 函    数：USART1中断函数 - 状态机解析文本数据包
  * 格    式：@数据\r\n
  */
void USART1_IRQHandler(void)
{
    static uint8_t rxState = 0;     // 0=等待包头, 1=接收数据, 2=收到\r
    static uint8_t rxIndex = 0;
    uint8_t rxByte;

    if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
    {
        rxByte = USART_ReceiveData(USART1);

        switch (rxState)
        {
            /* ========== 状态0：等待包头 @ ========== */
            case 0:
                if (rxByte == PACKET_START)
                {
                    rxState = 1;
                    rxIndex = 0;
                    // 注意：@ 不存入缓冲区
                }
                // 收到其他字符直接丢弃（等待同步）
                break;

            /* ========== 状态1：接收数据内容 ========== */
            case 1:
                if (rxByte == PACKET_END_1)     // 收到 \r
                {
                    rxState = 2;
                }
                else
                {
                    // 正常数据（包括数据中的@），存入缓冲区
                    if (rxIndex < RX_BUF_SIZE - 1)
                    {
                        Serial_RxPacket[rxIndex++] = rxByte;
                    }
                }
                break;

            /* ========== 状态2：已收到\r，判断下一个字符 ========== */
            case 2:
                if (rxByte == PACKET_END_2)     // 收到 \n，包结束
                {
                    Serial_RxPacket[rxIndex] = '\0';
                    Serial_RxPacketLen = rxIndex;
                    Serial_RxFlag = 1;
                    rxState = 0;
                }
                else if (rxByte == PACKET_END_1) // 又是 \r，继续等待
                {
                    // 保持状态2，把之前的\r当作数据补回去
                    if (rxIndex < RX_BUF_SIZE - 1)
                    {
                        Serial_RxPacket[rxIndex++] = PACKET_END_1;
                    }
                }
                else if (rxByte == PACKET_START) // 收到新的 @，说明上一个包异常
                {
                    // 丢弃之前的数据，重新开始
                    rxState = 1;
                    rxIndex = 0;
                }
                else                             // 普通数据，把\r和当前字节都补回去
                {
                    if (rxIndex < RX_BUF_SIZE - 1)
                    {
                        Serial_RxPacket[rxIndex++] = PACKET_END_1;  // 补 \r
                    }
                    if (rxIndex < RX_BUF_SIZE - 1)
                    {
                        Serial_RxPacket[rxIndex++] = rxByte;        // 补当前字节
                    }
                    rxState = 1;
                }
                break;

            default:
                rxState = 0;
                rxIndex = 0;
                break;
        }

        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}
