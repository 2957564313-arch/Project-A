#include "timebase.h"

static volatile uint32_t s_ms = 0;

/**
 * @brief  TIM2中断服务函数：1ms递增计数
 */
void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
    {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        s_ms++;
    }
}

void TimeBase_Init(void)
{
    /* TIM2 时钟使能（APB1） */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    /*
     * TIM2 计数频率配置：
     * 若系统时钟72MHz，APB1=36MHz，但定时器时钟=72MHz（当APB1分频!=1时）
     * Prescaler=7200-1 => 72MHz/7200=10kHz
     * Period=10-1 => 10kHz/10=1kHz => 1ms中断
     */
    TIM_TimeBaseInitTypeDef tb;
    tb.TIM_ClockDivision = TIM_CKD_DIV1;
    tb.TIM_CounterMode   = TIM_CounterMode_Up;
    tb.TIM_Prescaler     = 7200 - 1;
    tb.TIM_Period        = 10 - 1;
    tb.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &tb);

    /* 开更新中断 */
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    /* NVIC 配置 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitTypeDef nvic;
    nvic.NVIC_IRQChannel = TIM2_IRQn;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    nvic.NVIC_IRQChannelPreemptionPriority = 2;
    nvic.NVIC_IRQChannelSubPriority = 2;
    NVIC_Init(&nvic);

    /* 启动定时器 */
    TIM_Cmd(TIM2, ENABLE);
}

uint32_t TimeBase_Millis(void)
{
    return s_ms;
}
