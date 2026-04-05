
#include "main.h"

// ADC相关变量定义
__IO unsigned char ADC_Flag_1s = 0; // 1s标志位
__IO uint16_t adc_value[4];
__IO uint16_t Vol_Value[4];


int main(void)
{
    /* system clocks configuration */
    rcu_config();
    /* systick configuration */
    systick_config();
    /* GPIO configuration */
    gpio_config();
    /* ADC configuration */
    adc_config();
    // ==================== 定时器&PWM配置 ====================
    timer_config();
    // ==================== 串口配置 ====================
    gd_eval_com_init();
    // 使能串口中断（未使用，保留配置）
    nvic_irq_enable(USART0_IRQn, 0, 0);
    while (1)
    {
        if (ADC_Flag_1s == 1)
        {
            adc_value[0] = adc_channel_sample(ADC_CHANNEL_1);
            adc_value[1] = adc_channel_sample(ADC_CHANNEL_2);
            adc_value[2] = adc_channel_sample(ADC_CHANNEL_3);
            adc_value[3] = adc_channel_sample(ADC_CHANNEL_4);
            Vol_Value[0] = adc_value[0] * 3300 / 4095;
            Vol_Value[1] = adc_value[1] * 3300 / 4095;
            Vol_Value[2] = adc_value[2] * 3300 / 4095;
            Vol_Value[3] = adc_value[3] * 3300 / 4095;
            printf("adc Original value 0: %d mv\n adc calculated value 0: %d mv\r\n\r\n", adc_value[0], Vol_Value[0]);
            printf("adc Original value 1: %d mv\n adc calculated value 1: %d mv\r\n\r\n", adc_value[1], Vol_Value[1]);
            printf("adc Original value 2: %d mv\n adc calculated value 2: %d mv\r\n\r\n", adc_value[2], Vol_Value[2]);
            printf("adc Original value 3: %d mv\n adc calculated value 3: %d mv\r\n\r\n", adc_value[3], Vol_Value[3]);
            ADC_Flag_1s = 0; // 清除1s标志位
        }
    }
}

/***************************************************************************
 * @brief  TIM1中断服务函数（1ms进一次）
 * @param  None
 * @retval None
 * @note   固件库3.23 TIMER → 高级定时器时基+中断配置
 *         1ms中断：1MHz计数时钟，重装载999
 ***************************************************************************/
void TIMER1_IRQHandler(void)
{
    static uint16_t cnt = 0; // 静态变量，保存计数值

    // 判断是否为更新中断
    if (timer_interrupt_flag_get(TIMER1, TIMER_INT_UP) == SET)
    {
        cnt++;
        // 1ms*1000=1s
        if (cnt >= 1000)
        {
            ADC_Flag_1s = 1; // 设置1s标志位
            cnt = 0;
        }
        // 清除中断标志位
        timer_interrupt_flag_clear(TIMER1, TIMER_INT_UP);
    }
}

// 串口收发中断服务函数
void USART0_IRQHandler(void)
{
    // 暂时空的，不需要收发中断
}