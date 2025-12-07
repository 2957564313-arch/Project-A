/* Key.c */
#include "Key.h"
#include "Delay.h"

/**
 * @brief  4个按键，上拉输入，按下接GND
 *         PA6=UP, PA4=DOWN, PA2=OK, PA0=BACK
 */
void Key_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitTypeDef GPIO_InitStrture;
    GPIO_InitStrture.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStrture.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStrture.GPIO_Pin   = GPIO_Pin_0 | GPIO_Pin_2 | GPIO_Pin_4 | GPIO_Pin_6;
    GPIO_Init(GPIOA, &GPIO_InitStrture);
}

/**
 * @brief  读取一次按键（带去抖，按下-松手触发）
 * @retval 0=无按键
 */
uint8_t Key_GetKey(void)
{
    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_4) == 0) /* UP */
    {
        Delay_ms(20);
        if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_4) == 0)
        {
            while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_4) == 0);
            Delay_ms(20);
            return KEY_UP;
        }
    }

    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0) /* DOWN */
    {
        Delay_ms(20);
        if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0)
        {
            while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0);
            Delay_ms(20);
            return KEY_DOWN;
        }
    }

    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0) /* OK */
    {
        Delay_ms(20);
        if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0)
        {
            while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0);
            Delay_ms(20);
            return KEY_OK;
        }
    }

    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_2) == 0) /* BACK */
    {
        Delay_ms(20);
        if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_2) == 0)
        {
            while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_2) == 0);
            Delay_ms(20);
            return KEY_BACK;
        }
    }

    return 0;
}
