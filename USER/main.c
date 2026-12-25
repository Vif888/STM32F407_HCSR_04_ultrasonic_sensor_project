#include "sys.h"
#include "delay.h"
#include "usart.h"
#include "lcd.h"
#include "hc_sr04.h"
#include "timer.h"
#include "beep.h"

extern u8  TIM3CH1_CAPTURE_STA;   // 捕获状态
extern u32 TIM3CH1_CAPTURE_VAL;   // 捕获值

int main(void)
{
    u32 total_time;               // 总计数值
    float distance;               // 距离值(cm)
    char display_buf[30];         // 显示缓冲区
    u8 last_alarm_flag = 0;       // 报警标志(0=安全,1=已报警)

    // 初始化
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    delay_init(168);
    uart_init(115200);
    LCD_Init();
    HC_SR04_Init();
    BEEP_Init();

    // LCD显示标题
    POINT_COLOR = RED;
    LCD_ShowString(30, 40, 210, 24, 24, (u8*)"Ultrasonic Test");
    LCD_ShowString(30, 80, 200, 16, 16, (u8*)"HC-SR04 Distance:");
    LCD_ShowString(30, 140, 200, 16, 16, (u8*)"Alarm: ");
    POINT_COLOR = BLUE;

    printf("Ultrasonic test started!\r\n");

    while(1)
    {
        HC_SR04_StartMeasure();                       // 触发测距

        if(TIM3CH1_CAPTURE_STA & 0x80)                // 捕获完成
        {
            // 计算总计数值 = 溢出次数×最大值 + 当前值
            total_time = (u32)(TIM3CH1_CAPTURE_STA & 0x3F) * 0xFFFFFFFF + TIM3CH1_CAPTURE_VAL;
            distance = (float)total_time * 0.017;     // 距离 = 时间 × 声速/2

            // LCD显示距离
            sprintf(display_buf, "Distance: %.1f cm", distance);
            LCD_ShowString(30, 110, 200, 16, 16, (u8*)display_buf);

            // 距离≤10cm触发报警
            if(distance <= 10.0)
            {
                if(last_alarm_flag == 0)              // 防止重复触发
                {
                    BEEP = 1;                         // 蜂鸣器响
                    delay_ms(200);
                    BEEP = 0;                         // 蜂鸣器停
                    last_alarm_flag = 1;
                    printf("Alarm! Distance: %.1f cm\r\n", distance);
                }
                LCD_ShowString(30 + 60, 140, 100, 16, 16, (u8*)"DANGER!");
            }
            else
            {
                last_alarm_flag = 0;                  // 重置报警标志
                LCD_ShowString(30 + 60, 140, 100, 16, 16, (u8*)"Safe   ");
            }

            printf("Distance: %.1f cm\r\n", distance);
            TIM3CH1_CAPTURE_STA = 0;                  // 清除捕获状态
        }

        delay_ms(300);                                // 延时300ms
    }
}