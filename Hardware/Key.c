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
 * @brief  非阻塞按键扫描（带简单去抖），在“松手瞬间”返回键值
 * @note   - 不再使用 while 等待松手，主循环不会被卡死
 *         - 每次循环调用一次即可
 *         - 返回值：0=无按键，其它见 KEY_*
 */
uint8_t Key_GetKey(void)
{
    static uint8_t s_keyPrev = 0;   // 上一次扫描时“当前按下的键”（0=无）
    uint8_t keyNow = 0;

    // 1. 读当前按键电平（优先级：UP > DOWN > OK > BACK，可根据需要调整）
    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0)      // UP
    {
        keyNow = KEY_UP;
    }
    else if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_4) == 0) // DOWN
    {
        keyNow = KEY_DOWN;
    }
    else if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_2) == 0) // OK
    {
        keyNow = KEY_OK;
    }
    else if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0) // BACK
    {
        keyNow = KEY_BACK;
    }

    // 2. 在“刚刚从无键 -> 有键”时做一次简单去抖确认
    if (keyNow != 0 && s_keyPrev == 0)
    {
        Delay_ms(20);  // 抖动时间
        // 再读一次确认
        uint8_t keyConfirm = 0;
        if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0)
            keyConfirm = KEY_UP;
        else if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_4) == 0)
            keyConfirm = KEY_DOWN;
        else if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_2) == 0)
            keyConfirm = KEY_OK;
        else if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0)
            keyConfirm = KEY_BACK;

        if (keyConfirm != keyNow)
        {
            // 抖动，视为没按
            keyNow = 0;
        }
    }

    // 3. 在“刚刚从有键 -> 无键”这一瞬间，返回上一次的键值，作为一个按键事件
    uint8_t keyEvent = 0;
    if (s_keyPrev != 0 && keyNow == 0)
    {
        keyEvent = s_keyPrev;   // 这一帧是“松手瞬间”，触发按键事件
    }

    // 4. 更新上一次状态
    s_keyPrev = keyNow;

    return keyEvent;
}

/**
 * @brief  实时判断 OK 是否处于按下状态（不带去抖，不等待松手）
 */
uint8_t Key_IsOKPressed(void)
{
    /* OK 对应 PA2，低电平表示按下 */
    return (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_2) == 0) ? 1 : 0;
}
