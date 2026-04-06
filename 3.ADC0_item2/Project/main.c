#include "main.h"

// 温度值变量
volatile float temperature;
volatile float adc_temp;
// 参考电压值变量
volatile float vref_value;
volatile float adc_vref;

volatile uint8_t Flag_1s = 0; // 1s标志位

int main(void)
{
    /* 配置系统滴答定时器 */
    systick_config();
    /* 系统时钟配置 */
    rcu_config();
    /* ADC配置 */
    adc_config();
    /* 定时器配置 */
    timer_config();
    /* 串口配置 */
    gd_eval_com_init();

    // 使能串口中断（未使用，保留配置）
    nvic_irq_enable(USART0_IRQn, 0, 0);
    while (1)
    {
        // if (Flag_1s)
        // {
        //     /* 使能ADC软件触发 */
        //     adc_software_trigger_enable(ADC0, ADC_INSERTED_CHANNEL);

        //     /* 数值转换：计算温度值 */
        //     temperature = (1.43 - ADC_IDATA0(ADC0) * 3.3 / 4096) * 1000 / 4.3 + 25;
        //     /* 数值转换：计算内部参考电压值 */
        //     vref_value = (ADC_IDATA1(ADC0) * 3.3 / 4096);

        //     /* 串口打印数据 */
        //     printf(" 温度数据为 %2.0f 摄氏度\r\n", temperature);
        //     printf(" 参考电压数据为 %5.3fV \r\n", vref_value);
        //     printf(" \r\n");
        //     Flag_1s = 0; // 清除1s标志位
        // }

        if (Flag_1s)
        {
            // 温度：10次均值滤波，通道是ch0
            adc_temp = adc_mean_filter(0, 10);
            temperature = (1.43f - adc_temp * 3.3f / 4095.0f) * 1000.0f / 4.3f + 25.0f;

            // 参考电压：10次均值滤波，通道是ch1
            adc_vref = adc_mean_filter(1, 10);
            vref_value = adc_vref * 3.3f / 4095.0f;

            printf("温度：%2.0f℃  参考电压：%5.3fV\r\n", temperature, vref_value);
            Flag_1s = 0;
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
            Flag_1s = 1; // 设置1s标志位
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