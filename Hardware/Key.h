/* Key.h */
#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

#define KEY_UP    1
#define KEY_DOWN  2
#define KEY_OK    3
#define KEY_BACK  4

void Key_Init(void);
uint8_t Key_GetKey(void);

#endif
