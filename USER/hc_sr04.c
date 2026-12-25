#include "hc_sr04.h"
#include "delay.h"
#include "timer.h"

//HC_SR04_Init - 初始化超声波模块
//PA4: Trig引脚(推挽输出)   PA6: Echo引脚(复用TIM3_CH1输入捕获)

void HC_SR04_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    // Trig引脚 PA4
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOA, GPIO_Pin_4);

    // Echo引脚 PA6 (复用TIM3_CH1)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource6, GPIO_AF_TIM3);

    // 定时器捕获初始化：计数频率1MHz(1μs)
    TIM3_CH1_Cap_Init(0XFFFFFFFF, 84 - 1);
}

//HC_SR04_StartMeasure - 触发测距(Trig拉高20μs)

void HC_SR04_StartMeasure(void)
{
    GPIO_SetBits(GPIOA, GPIO_Pin_4);
    delay_us(20);
    GPIO_ResetBits(GPIOA, GPIO_Pin_4);
}

