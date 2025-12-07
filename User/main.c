#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "Key.h"
#include "AD.h"
#include "W25Q64.h"
#include "store.h"
#include "Menu.h"
#include "Serial.h"
#include "timebase.h"

/**
 * @file    main.c
 * @brief   MCU-A 主程序入口
 * @details
 *  - OLED 菜单显示
 *  - ADC1 + DMA1 三通道采样（POT/NTC/LDR）
 *  - SPI2 + W25Q64 扇区擦除/页写/读
 *  - USART1 接收来自 MCU-B 的数据包（心跳/IMU姿态），解析并显示
 *  - 通信在线指示：在线显示 '+'，超时显示 '-'
 */
int main(void)
{
    /* 1ms系统时基（用于刷新节拍与在线判定） */
    TimeBase_Init();

    OLED_Init();
    Key_Init();
    AD_Init();
    W25Q64_Init();

    /* A<->B UART（USART1） */
    Serial_Init(115200);

    /* 存储模块：启动时读一次缓存到RAM */
    Store_Init();

    /* 菜单初始化并显示主菜单 */
    Menu_Init();
    Menu_ShowMain();

    while (1)
    {
        /* 串口解析：更新 Pitch/Roll/Yaw 与在线时间戳 */
        Serial_PollParse();

        /* 按键扫描 + 菜单处理 */
        {
            uint8_t key = Key_GetKey();
            if (key)
            {
                Menu_HandleKey(key);
            }
        }

        /* 菜单周期刷新（ADC实时/IMU实时/在线指示） */
        Menu_Task();

        /* 轻微延时，降低CPU占用（不影响TimeBase） */
        Delay_ms(5);
    }
}
