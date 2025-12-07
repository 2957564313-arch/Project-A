#include "stm32f10x.h"                  // Device header
#include "MySPI.h"

/**
 * @brief  W25Q64 使用 SPI2：
 *         CS=PB12, SCK=PB13, MISO=PB14, MOSI=PB15
 */
static void SPI_W_CS(uint8_t v)
{
    GPIO_WriteBit(GPIOB, GPIO_Pin_12, (BitAction)v);
}

void MySPI_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);

    GPIO_InitTypeDef gpio;

    /* CS PB12 推挽输出 */
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Pin   = GPIO_Pin_12;
    GPIO_Init(GPIOB, &gpio);

    /* SCK/MOSI 复用推挽 */
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Pin   = GPIO_Pin_13 | GPIO_Pin_15;
    GPIO_Init(GPIOB, &gpio);

    /* MISO 上拉输入 */
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    gpio.GPIO_Pin   = GPIO_Pin_14;
    GPIO_Init(GPIOB, &gpio);

    SPI_InitTypeDef spi;
    spi.SPI_Direction         = SPI_Direction_2Lines_FullDuplex;
    spi.SPI_Mode              = SPI_Mode_Master;
    spi.SPI_DataSize          = SPI_DataSize_8b;
    spi.SPI_CPOL              = SPI_CPOL_Low;
    spi.SPI_CPHA              = SPI_CPHA_1Edge;
    spi.SPI_NSS               = SPI_NSS_Soft;
    spi.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_8;
    spi.SPI_FirstBit          = SPI_FirstBit_MSB;
    spi.SPI_CRCPolynomial     = 7;
    SPI_Init(SPI2, &spi);

    SPI_Cmd(SPI2, ENABLE);

    SPI_W_CS(1);
}

void MySPI_Start(void) { SPI_W_CS(0); }
void MySPI_Stop(void)  { SPI_W_CS(1); }

uint8_t MySPI_SwapByte(uint8_t ByteSend)
{
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) != SET);
    SPI_I2S_SendData(SPI2, ByteSend);
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) != SET);
    return (uint8_t)SPI_I2S_ReceiveData(SPI2);
}
