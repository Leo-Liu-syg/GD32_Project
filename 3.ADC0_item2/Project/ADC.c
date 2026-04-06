#include "ADC.h"
/*!
    \brief      配置ADC外设
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void adc_config(void)
{
    /* 使能ADC扫描模式 */
    adc_special_function_config(ADC0, ADC_SCAN_MODE, ENABLE);
    /* 关闭ADC连续转换模式 */
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, DISABLE);
    /* 配置ADC插入通道触发源：无外部触发 */
    adc_external_trigger_source_config(ADC0, ADC_INSERTED_CHANNEL, ADC0_1_2_EXTTRIG_INSERTED_NONE);
    /* 配置ADC为独立工作模式 */
    adc_mode_config(ADC_MODE_FREE);
    /* 配置ADC数据右对齐 */
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);
    /* 配置ADC插入通道长度为2个通道 */
    adc_channel_length_config(ADC0, ADC_INSERTED_CHANNEL, 2);

    /* 配置ADC温度传感器通道：通道16，采样时间239.5个周期 */
    adc_inserted_channel_config(ADC0, 0, ADC_CHANNEL_16, ADC_SAMPLETIME_239POINT5);
    /* 配置ADC内部参考电压通道：通道17，采样时间239.5个周期 */
    adc_inserted_channel_config(ADC0, 1, ADC_CHANNEL_17, ADC_SAMPLETIME_239POINT5);

    /* 使能ADC插入通道外部触发 */
    adc_external_trigger_config(ADC0, ADC_INSERTED_CHANNEL, ENABLE);

    /* 使能ADC内部温度传感器和参考电压 */
    adc_tempsensor_vrefint_enable();

    /* 使能ADC外设 */
    adc_enable(ADC0);
    /* 延时1毫秒，等待ADC稳定 */
    delay_1ms(1);
    /* ADC校准并复位校准 */
    adc_calibration_enable(ADC0);
}

// 均值滤波函数：采集N次，返回平均值
float adc_mean_filter(uint8_t channel, uint8_t times)
{
    uint32_t sum = 0;
    uint8_t i = 0;
    // 连续采times次，求和
    for (i = 0; i < times; i++)
    {
        adc_software_trigger_enable(ADC0, ADC_INSERTED_CHANNEL);

        if (channel == 0)
            sum += ADC_IDATA0(ADC0); // 温度通道
        else
            sum += ADC_IDATA1(ADC0); // 参考电压通道

        delay_1ms(10); // 间隔采样，避免连续采集干扰
    }
    return (float)sum / times; // 返回平均值
}
