#include "Serial.h"
#include "timebase.h"
#include <string.h>
#include <stdlib.h>

char Serial_RxPacket[100];
uint8_t Serial_RxFlag;

/* 最新姿态缓存 */
static float s_pitch = 0.0f, s_roll = 0.0f, s_yaw = 0.0f;
/* 最近一次收到包的时间戳（ms） */
static uint32_t s_lastRxMs = 0;

/* 简单的字符串转浮点，支持格式：
 *  - "12.3"
 *  - "-4.5"
 *  - "+6.7"
 *  - "89"
 */
static float parse_angle_str(const char *s)
{
    int sign = 1;
    long intPart = 0;
    float fracPart = 0.0f;
    float base = 0.1f;

    if (*s == '-')
    {
        sign = -1;
        s++;
    }
    else if (*s == '+')
    {
        s++;
    }

    /* 整数部分 */
    while (*s >= '0' && *s <= '9')
    {
        intPart = intPart * 10 + (*s - '0');
        s++;
    }

    /* 小数部分 */
    if (*s == '.')
    {
        s++;
        while (*s >= '0' && *s <= '9')
        {
            fracPart += (*s - '0') * base;
            base *= 0.1f;
            s++;
        }
    }

    return (float)sign * ( (float)intPart + fracPart );
}


/**
 * @brief  USART1初始化（PA9 TX, PA10 RX）
 */
void Serial_Init(uint32_t baud)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitTypeDef gpio;

    /* TX: PA9 复用推挽输出 */
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Pin   = GPIO_Pin_9;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    /* RX: PA10 上拉输入 */
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    gpio.GPIO_Pin   = GPIO_Pin_10;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    USART_InitTypeDef us;
    us.USART_BaudRate            = baud;
    us.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    us.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
    us.USART_Parity              = USART_Parity_No;
    us.USART_StopBits            = USART_StopBits_1;
    us.USART_WordLength          = USART_WordLength_8b;
    USART_Init(USART1, &us);

    /* 开接收中断 */
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    /* NVIC配置 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitTypeDef nvic;
    nvic.NVIC_IRQChannel = USART1_IRQn;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&nvic);

    USART_Cmd(USART1, ENABLE);
}

/**
 * @brief  USART1中断：接收 “@...\\r\\n” 一包
 * @note   - '@' 为帧头
 *         - '\\r\\n' 为帧尾
 *         - 包体存入 Serial_RxPacket（不含'@'与帧尾）
 *         - 完整包到达置位 Serial_RxFlag
 */
void USART1_IRQHandler(void)
{
    static uint8_t state = 0;
    static uint8_t idx   = 0;

    if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
    {
        uint8_t ch = (uint8_t)USART_ReceiveData(USART1);

        if (state == 0)
        {
            if (ch == '@' && Serial_RxFlag == 0)
            {
                state = 1;
                idx = 0;
            }
        }
        else if (state == 1)
        {
            if (ch == '\r')
            {
                state = 2;
            }
            else
            {
                if (idx < sizeof(Serial_RxPacket) - 1)
                {
                    Serial_RxPacket[idx++] = (char)ch;
                }
            }
        }
        else /* state == 2 */
        {
            if (ch == '\n')
            {
                Serial_RxPacket[idx] = '\0';
                Serial_RxFlag = 1;
                state = 0;
            }
        }

        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}

/**
 * @brief  发送1字节（阻塞）
 */
void Serial_SendByte(uint8_t Byte)
{
    USART_SendData(USART1, Byte);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
}

/**
 * @brief  发送数组（阻塞）
 */
void Serial_SendArray(uint8_t *Array, uint16_t Length)
{
    for (uint16_t i = 0; i < Length; i++)
    {
        Serial_SendByte(Array[i]);
    }
}

/**
 * @brief  发送C字符串（以'\\0'结束）
 */
void Serial_SendString(uint8_t *String)
{
    for (uint16_t i = 0; String[i] != '\0'; i++)
    {
        Serial_SendByte(String[i]);
    }
}

/**
 * @brief  printf重定向：让 printf 输出到USART1
 */
int fputc(int ch, FILE *f)
{
    Serial_SendByte((uint8_t)ch);
    return ch;
}

/**
 * @brief  解析一帧包体
 * @param  p 包体字符串（不含'@'、不含\\r\\n）
 * @note   支持两类：
 *         - 心跳： "H" 或 "h"
 *         - IMU：  "IMU,P=...,R=...,Y=..."
 */
static void parse_packet(char *p)
{
    /* 收到任何合法包都刷新在线时间 */
    s_lastRxMs = TimeBase_Millis();

    /* 心跳包："H" 或 "h" */
    if (p[0] == 'H' || p[0] == 'h')
    {
        return;
    }

    /* IMU 包："IMU,P=...,R=...,Y=..." */
    if (strncmp(p, "IMU", 3) == 0)
    {
        char *P = strstr(p, "P=");
        char *R = strstr(p, "R=");
        char *Y = strstr(p, "Y=");

        if (P)
        {
            /* P+2 指向数字字符串起始，例如 "12.3" */
            s_pitch = parse_angle_str(P + 2);
        }
        if (R)
        {
            s_roll = parse_angle_str(R + 2);
        }
        if (Y)
        {
            s_yaw = parse_angle_str(Y + 2);
        }
    }
}


/**
 * @brief  主循环轮询解析
 */
void Serial_PollParse(void)
{
    if (Serial_RxFlag)
    {
        char buf[100];

        /* 临界区：拷贝缓存并清flag */
        __disable_irq();
        strncpy(buf, Serial_RxPacket, sizeof(buf));
        buf[sizeof(buf) - 1] = '\0';
        Serial_RxFlag = 0;
        __enable_irq();

        parse_packet(buf);
    }
}

/**
 * @brief  在线判断：300ms内收到包则在线
 */
uint8_t Serial_IsOnline(void)
{
    uint32_t now = TimeBase_Millis();
    return ((now - s_lastRxMs) <= 300U) ? 1U : 0U;
}

float Serial_GetPitch(void) { return s_pitch; }
float Serial_GetRoll(void)  { return s_roll; }
float Serial_GetYaw(void)   { return s_yaw; }
