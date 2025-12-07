#include "AD.h"

/* DMA循环模式自动更新该数组 */
volatile uint16_t AD_Value[AD_CH_NUM] = {0};

/**
 * @brief  配置ADC引脚为模拟输入
 * @note   使用：PA1/PA3/PA5
 */
static void AD_GPIO_Config(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);

    GPIO_InitTypeDef gpio;
    gpio.GPIO_Mode  = GPIO_Mode_AIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Pin   = GPIO_Pin_1 | GPIO_Pin_3 | GPIO_Pin_5; /* PA1/PA3/PA5 */
    GPIO_Init(GPIOA, &gpio);
}

/**
 * @brief  配置DMA1_Channel1：ADC1->DR 搬运到 AD_Value[]
 * @note   Circular模式：持续覆盖写入，AD_Value 永远是最新结果
 */
static void AD_DMA_Config(void)
{
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);

    DMA_InitTypeDef dma;
    DMA_DeInit(DMA1_Channel1);

    dma.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;
    dma.DMA_MemoryBaseAddr     = (uint32_t)AD_Value;
    dma.DMA_DIR                = DMA_DIR_PeripheralSRC;
    dma.DMA_BufferSize         = AD_CH_NUM;
    dma.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    dma.DMA_MemoryInc          = DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    dma.DMA_MemoryDataSize     = DMA_MemoryDataSize_HalfWord;
    dma.DMA_Mode               = DMA_Mode_Circular;
    dma.DMA_Priority           = DMA_Priority_High;
    dma.DMA_M2M                = DMA_M2M_Disable;

    DMA_Init(DMA1_Channel1, &dma);
    DMA_Cmd(DMA1_Channel1, ENABLE);
}

/**
 * @brief  ADC1配置：扫描3通道 + 连续转换 + 软件触发
 */
static void AD_ADC_Config(void)
{
    /* ADC时钟<=14MHz：72/6=12MHz */
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);

    ADC_InitTypeDef adc;
    ADC_DeInit(ADC1);

    adc.ADC_Mode               = ADC_Mode_Independent;
    adc.ADC_ScanConvMode       = ENABLE;
    adc.ADC_ContinuousConvMode = ENABLE;
    adc.ADC_ExternalTrigConv   = ADC_ExternalTrigConv_None;
    adc.ADC_DataAlign          = ADC_DataAlign_Right;
    adc.ADC_NbrOfChannel       = AD_CH_NUM;
    ADC_Init(ADC1, &adc);

    /* 顺序固定：对应 AD_Value[0..2] */
    ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 1, ADC_SampleTime_55Cycles5); /* PA1 POT */
    ADC_RegularChannelConfig(ADC1, ADC_Channel_3, 2, ADC_SampleTime_55Cycles5); /* PA3 NTC */
    ADC_RegularChannelConfig(ADC1, ADC_Channel_5, 3, ADC_SampleTime_55Cycles5); /* PA5 LDR */

    /* 使能DMA与ADC */
    ADC_DMACmd(ADC1, ENABLE);
    ADC_Cmd(ADC1, ENABLE);

    /* 校准流程（STM32F1标准外设库） */
    ADC_ResetCalibration(ADC1);
    while (ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1));

    /* 启动转换 */
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
}

/**
 * @brief  AD模块初始化入口
 */
void AD_Init(void)
{
    AD_GPIO_Config();
    AD_DMA_Config();
    AD_ADC_Config();
}
