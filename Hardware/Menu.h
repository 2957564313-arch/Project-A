#ifndef __MENU_H
#define __MENU_H

#include "stm32f10x.h"

/**
 * @brief  菜单模块初始化
 */
void Menu_Init(void);

/**
 * @brief  显示主菜单页
 */
void Menu_ShowMain(void);

/**
 * @brief  处理按键事件（短按）
 * @param  key 键值
 */
void Menu_HandleKey(uint8_t key);

/**
 * @brief  菜单周期任务（刷新显示）
 * @note   建议在主循环中高频调用，内部会做节流
 */
void Menu_Task(void);

#endif
