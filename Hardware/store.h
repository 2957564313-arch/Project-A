#ifndef __STORE_H
#define __STORE_H

#include "stm32f10x.h"

/**
 * @brief  存储记录结构（写入W25Q64）
 * @note   使用 magic + sum 做简单有效性校验
 */
typedef struct
{
    uint32_t magic;   /**< 识别码 */
    uint16_t pot;     /**< 电位器 */
    uint16_t ntc;     /**< 热敏电阻 */
    uint16_t ldr;     /**< 光敏电阻 */
    uint16_t sum;     /**< 简单校验和 */
    uint16_t rsv;     /**< 保留对齐 */
} StoreRecord_t;

void Store_Init(void);
uint8_t Store_Read(StoreRecord_t *out);
uint8_t Store_Write(uint16_t pot, uint16_t ntc, uint16_t ldr);

#endif
