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

/* ADC 界面长按 OK 保存相关变量 */
#define ADC_SAVE_LONG_MS   800    /* 长按阈值：800ms */

static uint8_t  s_okPressedLast   = 0;  /* 上一次扫描时 OK 是否按下 */
static uint32_t s_okPressStartMs  = 0;  /* 本次按下开始的时间戳 */
static uint8_t  s_savedThisHold   = 0;  /* 本次按住期间是否已经触发过保存 */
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
	OLED_ShowString(2, 1, "POT   val:");
	OLED_ShowString(3, 1, "NTC   val:");
	OLED_ShowString(4, 1, "LDR   val:");
}

static void adc_page_update(void)
{
    /* 只更新数值区域 */
    OLED_ShowNum(2, 11, AD_Value[0], 4);
    OLED_ShowNum(3, 11, AD_Value[1], 4);
    OLED_ShowNum(4, 11, AD_Value[2], 4);

    /* 只更新在线符号，不清屏 */
    OLED_ShowChar(1, 15, Serial_IsOnline() ? '+' : '-');
}

static void show_store_page(void)
{
    OLED_Clear();
}


static void store_page_update(void)
{
    StoreRecord_t r;
    uint8_t ok = Store_Read(&r);

    if (!ok)
    {
        /* 没有有效数据：只显示 No Data */
        OLED_ShowString(2, 1, "No Data     ");
        OLED_ShowString(3, 1, "            ");
        OLED_ShowString(4, 1, "            ");
    }
    else
    {
        OLED_ShowString(2, 1, "POT   val:");
        OLED_ShowString(3, 1, "NTC   val:");
        OLED_ShowString(4, 1, "LDR   val:");

        OLED_ShowNum(2, 11, r.pot, 4);
        OLED_ShowNum(3, 11, r.ntc, 4);
        OLED_ShowNum(4, 11, r.ldr, 4);
    }

    /* 右上角在线标志 */
    OLED_ShowChar(1, 15, Serial_IsOnline() ? '+' : '-');
}


/**
 * @brief  ADC 页面中处理“长按 OK 保存当前三路 ADC 到 Flash”
 *         要求：按住 OK 持续时间 >= ADC_SAVE_LONG_MS 才会触发一次保存
 */
static void adc_longpress_task(void)
{
    uint8_t pressed = Key_IsOKPressed();       /* 当前 OK 是否按下 */
    uint32_t now    = TimeBase_Millis();       /* 当前时间戳（ms） */

    if (pressed && !s_okPressedLast)
    {
        /* 刚刚按下 OK，记录按下起始时间 */
        s_okPressStartMs = now;
        s_savedThisHold  = 0;   /* 本次按住期间尚未保存 */
    }
    else if (!pressed && s_okPressedLast)
    {
        /* 刚刚松开 OK，下一次按住可以重新触发保存 */
        s_savedThisHold = 0;
    }

    if (pressed && !s_savedThisHold)
    {
        /* 按住期间且尚未保存过，判断是否超时 */
        if ((uint32_t)(now - s_okPressStartMs) >= ADC_SAVE_LONG_MS)
        {
            s_savedThisHold = 1;    /* 本次按住只保存一次 */

            /* ===== 真正写入 Flash ===== */
            Store_Write(AD_Value[0], AD_Value[1], AD_Value[2]);

            /* 给个小提示（不要长时间清屏以免闪烁） */
            OLED_ShowString(1, 2, "SAVE");   // 你愿意可以写 “OK” 或 “DONE”
        }
    }

    s_okPressedLast = pressed;
}


static void show_imu_page(void)
{
    OLED_Clear();

    OLED_ShowString(2, 1, "Pitch:");
    OLED_ShowString(3, 1, "Roll :");
    OLED_ShowString(4, 1, "Yaw  :");

}

static void imu_page_update(void)
{
    OLED_ShowFloat(2, 8, Serial_GetPitch(), 2, 1);
    OLED_ShowFloat(3, 8, Serial_GetRoll(), 2, 1);
    OLED_ShowFloat(4, 8, Serial_GetYaw(), 2, 1);
	
	OLED_ShowChar(1, 15, Serial_IsOnline() ? '+' : '-');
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
    }
}

void Menu_Task(void)
{
    /* 100ms 刷新节流：只控制显示更新频率，不影响长按判定 */
    uint32_t now = TimeBase_Millis();

    if (s_state == MENU_ADC)
    {
        /* 长按 OK 判定建议每次循环都跑，而不是 100ms 才跑一次 */
        adc_longpress_task();
    }

    if (now - s_lastRefresh < 200U) return;
    s_lastRefresh = now;

    if (s_state == MENU_MAIN)
    {
        /* 主菜单仅刷新在线标志 */
        show_comm_flag(1, 15);
    }
    else if (s_state == MENU_ADC)
    {
        adc_page_update();
    }
    else if (s_state == MENU_STORE)
    {
        store_page_update();
    }
    else if (s_state == MENU_IMU)
    {
        imu_page_update();
    }
}

