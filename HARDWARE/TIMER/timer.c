#include "timer.h"
#include "usart.h"

u8  TIM3CH1_CAPTURE_STA = 0;    // [7]完成 [6]已捕获上升沿 [5:0]溢出次数
u32 TIM3CH1_CAPTURE_VAL = 0;    // 下降沿计数值

/*******************************************************************************
 * TIM3_CH1_Cap_Init - 初始化TIM3_CH1输入捕获
 *   arr: 自动重装载值  psc: 预分频(84→1MHz计数)
 *******************************************************************************/
void TIM3_CH1_Cap_Init(u32 arr, u16 psc)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_ICInitTypeDef TIM3_ICInitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

    // PA6复用为TIM3_CH1
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource6, GPIO_AF_TIM3);

    // 定时器基础配置
    TIM_TimeBaseStructure.TIM_Prescaler = psc;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period = arr;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);

    // 输入捕获配置(上升沿触发)
    TIM3_ICInitStructure.TIM_Channel = TIM_Channel_1;
    TIM3_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;
    TIM3_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
    TIM3_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;
    TIM3_ICInitStructure.TIM_ICFilter = 0x00;
    TIM_ICInit(TIM3, &TIM3_ICInitStructure);

    // 使能中断
    TIM_ITConfig(TIM3, TIM_IT_Update | TIM_IT_CC1, ENABLE);
    TIM_Cmd(TIM3, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/* TIM3_IRQHandler - 中断服务函数
 *   处理更新溢出和输入捕获中断*/
void TIM3_IRQHandler(void)
{
    // 更新中断(计数器溢出)
    if(TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)
    {
        if((TIM3CH1_CAPTURE_STA & 0x80) == 0)
        {
            if(TIM3CH1_CAPTURE_STA & 0x40)
            {
                if((TIM3CH1_CAPTURE_STA & 0x3F) == 0x3F) // 超时
                {
                    TIM3CH1_CAPTURE_STA |= 0x80;
                    TIM3CH1_CAPTURE_VAL = 0xFFFFFFFF;
                }
                else TIM3CH1_CAPTURE_STA++;             // 溢出计数+1
            }
        }
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
    }

    // 捕获中断(边沿触发)
    if(TIM_GetITStatus(TIM3, TIM_IT_CC1) != RESET)
    {
        if(TIM3CH1_CAPTURE_STA & 0x40)                  // 下降沿
        {
            TIM3CH1_CAPTURE_STA |= 0x80;                // 标记完成
            TIM3CH1_CAPTURE_VAL = TIM_GetCapture1(TIM3);
            TIM_OC1PolarityConfig(TIM3, TIM_ICPolarity_Rising);
        }
        else                                            // 上升沿
        {
            TIM3CH1_CAPTURE_STA = 0;
            TIM3CH1_CAPTURE_VAL = 0;
            TIM3CH1_CAPTURE_STA |= 0x40;
            TIM_Cmd(TIM3, DISABLE);
            TIM_SetCounter(TIM3, 0);
            TIM_OC1PolarityConfig(TIM3, TIM_ICPolarity_Falling);
            TIM_Cmd(TIM3, ENABLE);
        }
        TIM_ClearITPendingBit(TIM3, TIM_IT_CC1);
    }
}