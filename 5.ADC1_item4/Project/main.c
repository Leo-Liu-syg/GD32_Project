#include "main.h"

//PC3连接ADC输入信号，PB5连接LED
#define BOARD_ADC_CHANNEL ADC_CHANNEL_13
#define ADC_GPIO_PORT_RCU RCU_GPIOC
#define ADC_GPIO_PORT GPIOC
#define ADC_GPIO_PIN GPIO_PIN_3
#define ADC_WATCHDOG_HT 0x0A00
#define ADC_WATCHDOG_LT 0x0400

uint16_t adc_value; // ADC转换结果值
volatile int data;           // 越界标志位

void gpio_config(void);
void nvic_config(void);
void adc_config(void);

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
    
    gpio_bit_write(GPIOB, GPIO_PIN_5, SET);
    while (1)
    {
        delay_1ms(1000);
        // 读取ADC规则组转换数据
        adc_value = adc_regular_data_read(ADC1);
        printf("\r\n ADC1看门狗下限阈值: %04X \r\n", ADC_WATCHDOG_LT);
        printf("\r\n ADC1看门狗上限阈值: %04X \r\n", ADC_WATCHDOG_HT);
        printf("\r\n ADC1规则通道数据 = %04X \r\n", adc_value);
        printf("\r\n ***********************************\r\n");
        if (1 == data)
        {
            
            if ((adc_value < ADC_WATCHDOG_HT) && (adc_value > ADC_WATCHDOG_LT))
            {
                /* 关闭LEDPB5 */
                data = 0;
                gpio_bit_write(GPIOB, GPIO_PIN_5, RESET);
            }
            else
            {
                /* 打开LEDPB5 */
                gpio_bit_write(GPIOB, GPIO_PIN_5, SET);
            }
        }
    }
}

/*!
    \brief      配置GPIO外设
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void gpio_config(void)
{
    /* 配置LED对应的GPIO */
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_5);
    /* 将GPIO配置为模拟输入模式 */
    gpio_init(ADC_GPIO_PORT, GPIO_MODE_AIN, GPIO_OSPEED_MAX, ADC_GPIO_PIN);
}

/*!
    \brief      配置中断优先级
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void nvic_config(void)
{
    // 设置中断优先级分组为2位抢占优先级，2位子优先级
    nvic_priority_group_set(NVIC_PRIGROUP_PRE2_SUB2);
    // 使能ADC0/1中断，配置抢占优先级0，子优先级0
    nvic_irq_enable(ADC0_1_IRQn, 0, 0);
}

/*!
    \brief      配置ADC外设
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void adc_config(void)
{
    /* 使能ADC连续转换模式 */
    adc_special_function_config(ADC1, ADC_CONTINUOUS_MODE, ENABLE);
    /* 关闭ADC扫描模式 */
    adc_special_function_config(ADC1, ADC_SCAN_MODE, DISABLE);
    /* 配置ADC触发源 外部触发源设为“无” */
    adc_external_trigger_source_config(ADC1, ADC_REGULAR_CHANNEL, ADC0_1_2_EXTTRIG_REGULAR_NONE);
    /* 配置ADC数据右对齐 */
    adc_data_alignment_config(ADC1, ADC_DATAALIGN_RIGHT);
    /* 配置ADC为独立工作模式 */
    adc_mode_config(ADC_MODE_FREE);
    /* 配置ADC规则组通道长度为1 */
    adc_channel_length_config(ADC1, ADC_REGULAR_CHANNEL, 1);

    /* 配置ADC规则组通道 */
    adc_regular_channel_config(ADC1, 0, BOARD_ADC_CHANNEL, ADC_SAMPLETIME_55POINT5);

    // 取消ADC规则组外部触发，只有指定的硬件外部触发源（比如定时器 TRGO、EXTI 引脚）发来信号，ADC 才会启动采样转换。
    //这里我们不使用外部触发，而是通过软件触发来启动 ADC 转换，因此将外部触发配置为 NONE，并禁用外部触发功能。
    adc_external_trigger_config(ADC1, ADC_REGULAR_CHANNEL, DISABLE);

    /* 使能ADC外设 */
    adc_enable(ADC1);
    delay_1ms(1);
    /* ADC校准并复位校准 */
    adc_calibration_enable(ADC1);

    /* 配置ADC模拟看门狗上下限阈值 */
    adc_watchdog_threshold_config(ADC1, ADC_WATCHDOG_LT, ADC_WATCHDOG_HT);
    /* 使能ADC单通道模拟看门狗 */
    adc_watchdog_single_channel_enable(ADC1, BOARD_ADC_CHANNEL);
    /* 使能ADC模拟看门狗中断 */
    adc_interrupt_enable(ADC1, ADC_INT_WDE);

    /* 软件触发ADC转换 */
    adc_software_trigger_enable(ADC1, ADC_REGULAR_CHANNEL);
}
