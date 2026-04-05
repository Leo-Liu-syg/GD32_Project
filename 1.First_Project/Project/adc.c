#include "adc.h"

/***************************************************************************
 * @brief  ADC1配置（PA5 通道5）
 * @param  None
 * @retval None
 * @note   固件库3.2 ADC → 12位连续转换配置
 *         模式：连续转换，右对齐，采样时间55.5周期
 ***************************************************************************/
void adc_config(void)
{
    // 复位ADC1
    adc_deinit(ADC1);
    // 配置为独立模式
    adc_mode_config(ADC_MODE_FREE);
    // 使能连续转换模式
    adc_special_function_config(ADC1, ADC_CONTINUOUS_MODE, ENABLE);
    // 数据右对齐
    adc_data_alignment_config(ADC1, ADC_DATAALIGN_RIGHT);
    // 规则通道长度：1
    adc_channel_length_config(ADC1, ADC_REGULAR_CHANNEL, 1);
    // 规则通道配置：通道5，采样时间55.5周期
    adc_regular_channel_config(ADC1, 0, ADC_CHANNEL_5, ADC_SAMPLETIME_55POINT5);
    // 关闭外部触发，软件触发
    adc_external_trigger_source_config(ADC1, ADC_REGULAR_CHANNEL, ADC0_1_2_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(ADC1, ADC_REGULAR_CHANNEL, ENABLE);

    // 使能ADC1+校准
    adc_enable(ADC1);
    delay_1ms(1);
    adc_calibration_enable(ADC1);
}