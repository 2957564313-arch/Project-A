#ifndef __AD_H
#define __AD_H

#include "stm32f10x.h"

/**
 * @def    AD_CH_NUM
 * @brief  ADC通道数量（DMA循环缓冲长度）
 */
#define AD_CH_NUM 3

/**
 * @brief  ADC采样结果数组（DMA循环模式自动更新）
 * @note   下标含义：
 *         AD_Value[0] = POT（电位器）
 *         AD_Value[1] = NTC（热敏电阻）
 *         AD_Value[2] = LDR（光敏电阻）
 */
extern volatile uint16_t AD_Value[AD_CH_NUM];

/**
 * @brief  初始化 ADC1 + DMA1，开启连续扫描转换
 */
void AD_Init(void);

#endif
