#include "main.h"

// PC3连接ADC输入信号，PB5连接LED
#define BOARD_ADC_CHANNEL ADC_CHANNEL_13
#define ADC_GPIO_PORT_RCU RCU_GPIOC
#define ADC_GPIO_PORT GPIOC
#define ADC_GPIO_PIN GPIO_PIN_3
#define ADC_WATCHDOG_HT 0x0A00
#define ADC_WATCHDOG_LT 0x0400

uint16_t adc_value; // ADC转换结果值
uint16_t Vol_value; // 电压实际值
volatile int data;  // 越界标志位

/*!
    \brief      主函数
    \param[in]  无
    \param[out] 无
    \retval     无
*/
int main(void)
{
    /* 系统时钟配置 */
    rcu_config();
    /* 系统滴答定时器配置 */
    systick_config();
    /* GPIO配置 */
    gpio_config();
    /* 配置串口端口 */
    gd_eval_com_init();
    /* 中断优先级配置 */
    nvic_config();
    /* ADC配置 */
    adc_config();
    while (1)
    {
        delay_1ms(1000);
        adc_software_trigger_enable(ADC1, ADC_REGULAR_CHANNEL);

        adc_value = adc_regular_data_read(ADC1); // 读取ADC值
        Vol_value = adc_value * 3300 / 4096;     // 将ADC值转换为电压值，单位为mV
        printf("\r\n ADC1下限: %d | 上限: %d | 当前值: %d | 实际电压值: %d mV \r\n",
               ADC_WATCHDOG_LT, ADC_WATCHDOG_HT, adc_value, Vol_value);

        // 直接判断：越界亮灯，正常灭灯
        if (adc_value < ADC_WATCHDOG_LT || adc_value > ADC_WATCHDOG_HT)
        {
            gpio_bit_write(GPIOB, GPIO_PIN_5, RESET); // 越界亮灯
        }
        else
        {
            gpio_bit_write(GPIOB, GPIO_PIN_5, SET); // 正常灭灯
        }
    }
}




