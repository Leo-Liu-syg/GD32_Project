/*!
    \file    main.c
    \brief   定时器触发ADC注入通道转换

    \version 2017-02-10, V1.0.0, GD32F30x固件库
    \version 2018-10-10, V1.1.0, GD32F30x固件库
    \version 2018-12-25, V2.0.0, GD32F30x固件库
    \version 2020-09-30, V2.1.0, GD32F30x固件库
*/


#include "main.h"

uint16_t inserted_data[4];

void gpio_config(void);
void nvic_config(void);
void timer_config(void);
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
    /* NVIC配置 */
    nvic_config();
    /* 系统滴答定时器配置 */
    systick_config();
    /* GPIO配置 */
    gpio_config();
    /* 定时器配置 */
    timer_config();
    /* ADC配置 */
    adc_config();
    /* 配置串口端口 */
    gd_eval_com_init();
    /* 使能TIMER1 */
    timer_enable(TIMER1);

    while(1){
        delay_1ms(1000);
        printf("\r\n ADC0注入通道0数据 = %d \r\n",inserted_data[0]);
        printf("\r\n ADC0注入通道1数据 = %d \r\n",inserted_data[1]);
        printf("\r\n ADC0注入通道2数据 = %d \r\n",inserted_data[2]);
        printf("\r\n ADC0注入通道3数据 = %d \r\n",inserted_data[3]);
        printf("\r\n ***********************************\r\n");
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
    /* 将GPIO配置为模拟输入模式 */
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_MAX, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3);
}


/*!
    \brief      配置TIMER外设
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void timer_config(void)
{
    timer_oc_parameter_struct timer_ocintpara;
    timer_parameter_struct timer_initpara;

    /* TIMER1配置 */
    timer_initpara.prescaler         = 8399;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 9999;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER1,&timer_initpara);

    timer_channel_output_struct_para_init(&timer_ocintpara);

    /* 通道0配置为PWM模式1 */
    timer_ocintpara.ocpolarity  = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate = TIMER_CCX_ENABLE;
    timer_channel_output_config(TIMER1, TIMER_CH_0, &timer_ocintpara);

    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0, 3999);
    timer_channel_output_mode_config(TIMER1, TIMER_CH_0, TIMER_OC_MODE_PWM1);
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);
}

/*!
    \brief      配置ADC外设
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void adc_config(void)
{
    /* ADC工作模式配置 */
    adc_mode_config(ADC_MODE_FREE);
    /* ADC特殊功能配置 */
    adc_special_function_config(ADC0, ADC_SCAN_MODE, ENABLE);
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, DISABLE);
    /* ADC数据对齐方式配置 */
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);

    /* ADC通道长度配置 */
    adc_channel_length_config(ADC0, ADC_INSERTED_CHANNEL, 4);
    /* ADC注入通道配置 */
    adc_inserted_channel_config(ADC0, 0, ADC_CHANNEL_0, ADC_SAMPLETIME_55POINT5);
    adc_inserted_channel_config(ADC0, 1, ADC_CHANNEL_1, ADC_SAMPLETIME_55POINT5);
    adc_inserted_channel_config(ADC0, 2, ADC_CHANNEL_2, ADC_SAMPLETIME_55POINT5);
    adc_inserted_channel_config(ADC0, 3, ADC_CHANNEL_3, ADC_SAMPLETIME_55POINT5);
    /* ADC触发源配置 */
    adc_external_trigger_source_config(ADC0, ADC_INSERTED_CHANNEL, ADC0_1_EXTTRIG_INSERTED_T1_CH0);
    /* 使能ADC外部触发 */
    adc_external_trigger_config(ADC0, ADC_INSERTED_CHANNEL, ENABLE);

    /* 清除ADC标志位 */
    adc_interrupt_flag_clear(ADC0, ADC_INT_FLAG_EOC);
    adc_interrupt_flag_clear(ADC0, ADC_INT_FLAG_EOIC);
    /* 使能ADC中断 */
    adc_interrupt_enable(ADC0, ADC_INT_EOIC);

    /* 使能ADC外设 */
    adc_enable(ADC0);
    delay_1ms(1);
    /* ADC校准与校准复位 */
    adc_calibration_enable(ADC0);
}

/**
    \brief      配置嵌套向量中断控制器
    \param[in]  无
    \param[out] 无
    \retval     无
  */
void nvic_config(void)
{
    nvic_priority_group_set(NVIC_PRIGROUP_PRE1_SUB3);
    nvic_irq_enable(ADC0_1_IRQn, 0, 0);
}
