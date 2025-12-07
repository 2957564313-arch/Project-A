#ifndef __TIMEBASE_H
#define __TIMEBASE_H

#include "stm32f10x.h"

/**
 * @brief  初始化1ms系统时间基准（TIM2中断）
 * @note   需要在 main() 早期调用一次
 */
void TimeBase_Init(void);

/**
 * @brief  获取系统启动以来的毫秒计数
 * @return 当前毫秒计数（32位溢出自然回绕）
 */
uint32_t TimeBase_Millis(void);

#endif
