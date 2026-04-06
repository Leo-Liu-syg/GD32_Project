#include "adc.h"
#define BOARD_ADC_CHANNEL ADC_CHANNEL_13
#define ADC_GPIO_PORT_RCU RCU_GPIOC
#define ADC_GPIO_PORT GPIOC
#define ADC_GPIO_PIN GPIO_PIN_3
#define ADC_WATCHDOG_HT 0x0A00
#define ADC_WATCHDOG_LT 0x0400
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

    // 使能ADC外部触发 GD32 硬件里，软件触发信号必须经过 ETRC=1 才能被 ADC 识别）
    adc_external_trigger_config(ADC1, ADC_REGULAR_CHANNEL, ENABLE);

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