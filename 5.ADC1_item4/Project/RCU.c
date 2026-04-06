#include "RCU.h"

/*!
    \brief      配置系统各模块时钟
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void rcu_config(void)
{
    /* enable GPIOA clock */
    rcu_periph_clock_enable(RCU_GPIOA);
	rcu_periph_clock_enable(RCU_GPIOB);
	rcu_periph_clock_enable(RCU_GPIOC);
    /* enable ADC1 clock */
    rcu_periph_clock_enable(RCU_ADC1);
    /* config ADC clock */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV8);
        /*使能复用功能时钟*/
    rcu_periph_clock_enable(RCU_AF);
}