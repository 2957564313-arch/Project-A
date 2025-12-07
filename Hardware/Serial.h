#ifndef __SERIAL_H
#define __SERIAL_H

#include "stm32f10x.h"
#include <stdio.h>

/* 接收缓存：中断写，主循环读 */
extern char Serial_RxPacket[100];
extern uint8_t Serial_RxFlag;

/**
 * @brief  USART1 初始化
 * @param  baud 波特率（如115200）
 */
void Serial_Init(uint32_t baud);

/* 基础发送接口 */
void Serial_SendByte(uint8_t Byte);
void Serial_SendArray(uint8_t *Array, uint16_t Length);
void Serial_SendString(uint8_t *String);

/**
 * @brief  主循环调用：解析已接收的数据包
 * @note   中断只负责收包置位，解析在此函数中完成
 */
void Serial_PollParse(void);

/**
 * @brief  在线判断：最近300ms内收到任何合法包则认为在线
 * @return 1=在线('+')，0=离线('-')
 */
uint8_t Serial_IsOnline(void);

/* 最新姿态（单位：度），来自B端解析后的数据包 */
float Serial_GetPitch(void);
float Serial_GetRoll(void);
float Serial_GetYaw(void);

#endif
