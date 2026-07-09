#include "BH1750.h"
#include "Delay.h"   // 引用你提供的精确延时函数

/**
 * 发送一字节指令给 BH1750
 */
void BH1750_SendCommand(uint8_t cmd)
{
    IIC_start();
    IIC_setbyte(BH1750_ADDR_W);   // 设备写地址
    IIC_setbyte(cmd);             // 指令
    IIC_stop();
}

/**
 * 从 BH1750 读取 2 字节光照强度，含主机应答控制
 */
static uint16_t BH1750_ReadData(void)
{
    uint8_t high, low;
    IIC_start();
    IIC_setbyte(BH1750_ADDR_R);   // 设备读地址

    /* 读高字节，主机应答 */
    high = IIC_getbyte();
    IIC_setbit(0);                // ACK

    /* 读低字节，主机不应答 */
    low = IIC_getbyte();
    IIC_setbit(1);                // NACK

    IIC_stop();
    return ((uint16_t)high << 8) | low;
}

/**
 * 初始化 BH1750：上电 → 设为连续高分辨率模式
 */
void BH1750_Init(void)
{
    Delay_ms(10);                 // 等模块稳定

    BH1750_SendCommand(CMD_POWER_ON);
    Delay_ms(10);

    BH1750_SendCommand(CMD_CONT_H_MODE);
    Delay_ms(180);                // 首次测量最多 180ms
}

/**
 * 获取光照强度，单位：lux（1~65535）
 */
uint16_t BH1750_ReadLight(void)
{
    return BH1750_ReadData();
}


/**
 * 一次高分辨率测试模式：每次调用都发一次命令再读
 * 分辨率 1 lux，测量时间典型 120ms
 */
uint16_t BH1750_ReadLight_OneShot(void)
{
    BH1750_SendCommand(0x01);   // 确保上电
    Delay_ms(10);
    BH1750_SendCommand(0x20);   // 启动一次高分辨率测量
    Delay_ms(200);              // 等待转换完成（超过最大 180ms）
    return BH1750_ReadData();   // 直接读 2 字节
}
