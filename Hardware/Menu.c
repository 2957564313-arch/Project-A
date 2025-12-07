#include "Menu.h"
#include "OLED.h"
#include "AD.h"
#include "store.h"
#include "Delay.h"
#include "Key.h"
#include "Serial.h"
#include "timebase.h"
#include <stdio.h>

/**
 * @brief  菜单状态枚举
 */
typedef enum
{
    MENU_MAIN  = 0,
    MENU_ADC   = 1,
    MENU_STORE = 2,
    MENU_IMU   = 3,
} MenuState_t;

static MenuState_t s_state = MENU_MAIN;
static uint8_t s_cursor = 1;
static uint32_t s_lastRefresh = 0;

/*
 * “长按OK保存”的简化实现：
 * 由于 Key_GetKey() 是“按下-松手触发一次”，这里用连续多次OK触发模拟长按。
 * 后续想做真正长按，需要做“按下持续检测”的键盘驱动。
 */
static uint8_t s_okHoldCnt = 0;

/**
 * @brief  在指定位置显示通信在线标志（在线'+'，离线'-'）
 */
static void show_comm_flag(uint8_t line, uint8_t col)
{
    OLED_ShowChar(line, col, Serial_IsOnline() ? '+' : '-');
}

void Menu_Init(void)
{
    s_state = MENU_MAIN;
    s_cursor = 1;
    s_lastRefresh = 0;
    s_okHoldCnt = 0;
}

void Menu_ShowMain(void)
{
    OLED_Clear();

    OLED_ShowString(1, 2, "ADC");
    OLED_ShowString(2, 2, "Store");
    OLED_ShowString(3, 2, "IMU");

    OLED_ShowChar(s_cursor, 1, '>');

    /* 右上角在线状态（示意放第1行第15列） */
    show_comm_flag(1, 15);
}

static void show_adc_page(void)
{
    OLED_Clear();
    show_comm_flag(1, 1);
    OLED_ShowString(1, 3, "ADC");

    char buf[20];
    snprintf(buf, sizeof(buf), "POT val:%4d", (int)AD_Value[0]);
    OLED_ShowString(2, 1, buf);

    snprintf(buf, sizeof(buf), "NTC val:%4d", (int)AD_Value[1]);
    OLED_ShowString(3, 1, buf);

    snprintf(buf, sizeof(buf), "LDR val:%4d", (int)AD_Value[2]);
    OLED_ShowString(4, 1, buf);
}

static void show_store_page(void)
{
    OLED_Clear();
    show_comm_flag(1, 1);
    OLED_ShowString(1, 3, "Store");

    StoreRecord_t r;
    uint8_t ok = Store_Read(&r);

    if (!ok)
    {
        OLED_ShowString(2, 1, "No Data");
        return;
    }

    char buf[20];
    snprintf(buf, sizeof(buf), "POT val:%4d", (int)r.pot);
    OLED_ShowString(2, 1, buf);

    snprintf(buf, sizeof(buf), "NTC val:%4d", (int)r.ntc);
    OLED_ShowString(3, 1, buf);

    snprintf(buf, sizeof(buf), "LDR val:%4d", (int)r.ldr);
    OLED_ShowString(4, 1, buf);
}

static void show_imu_page(void)
{
    OLED_Clear();
    show_comm_flag(1, 1);
    OLED_ShowString(1, 3, "IMU");

    OLED_ShowString(2, 1, "Pitch:");
    OLED_ShowFloat(2, 8, Serial_GetPitch(), 2, 1);

    OLED_ShowString(3, 1, "Roll :");
    OLED_ShowFloat(3, 8, Serial_GetRoll(), 2, 1);

    OLED_ShowString(4, 1, "Yaw  :");
    OLED_ShowFloat(4, 8, Serial_GetYaw(), 2, 1);
}

void Menu_HandleKey(uint8_t key)
{
    if (s_state == MENU_MAIN)
    {
        if (key == KEY_UP)
        {
            s_cursor = (s_cursor == 1) ? 3 : (s_cursor - 1);
            Menu_ShowMain();
        }
        else if (key == KEY_DOWN)
        {
            s_cursor = (s_cursor == 3) ? 1 : (s_cursor + 1);
            Menu_ShowMain();
        }
        else if (key == KEY_OK)
        {
            if (s_cursor == 1) { s_state = MENU_ADC;   show_adc_page(); }
            if (s_cursor == 2) { s_state = MENU_STORE; show_store_page(); }
            if (s_cursor == 3) { s_state = MENU_IMU;   show_imu_page(); }
        }
    }
    else
    {
        /* 非主菜单：BACK返回主菜单 */
        if (key == KEY_BACK)
        {
            s_state = MENU_MAIN;
            s_cursor = 1;
            Menu_ShowMain();
            return;
        }

        /* ADC页面：多次OK触发“保存” */
        if (s_state == MENU_ADC && key == KEY_OK)
        {
            s_okHoldCnt++;
            if (s_okHoldCnt >= 8)
            {
                s_okHoldCnt = 0;

                Store_Write(AD_Value[0], AD_Value[1], AD_Value[2]);

                OLED_Clear();
                OLED_ShowString(2, 2, "Store OK");
                Delay_ms(600);

                show_adc_page();
            }
        }
        else
        {
            s_okHoldCnt = 0;
        }
    }
}

void Menu_Task(void)
{
    /* 100ms刷新节流 */
    uint32_t now = TimeBase_Millis();
    if (now - s_lastRefresh < 100U) return;
    s_lastRefresh = now;

    if (s_state == MENU_MAIN)
    {
        /* 主菜单仅刷新在线标志 */
        show_comm_flag(1, 15);
    }
    else if (s_state == MENU_ADC)
    {
        show_adc_page();
    }
    else if (s_state == MENU_STORE)
    {
        show_store_page();
    }
    else if (s_state == MENU_IMU)
    {
        show_imu_page();
    }
}
