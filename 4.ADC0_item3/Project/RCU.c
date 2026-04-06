#include "RCU.h"
/*!
    \brief      配置系统各模块时钟
    \param[in]  无
    \param[out] 无
    \retval     无
*/
void rcu_config(void)
{
    /* 使能GPIOA时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    /* 使能ADC0时钟 */
    rcu_periph_clock_enable(RCU_ADC0);
    /* 使能定时器1时钟 */
    rcu_periph_clock_enable(RCU_TIMER1);
    /* 配置ADC时钟 */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV8);
    /*使能复用功能时钟*/
    rcu_periph_clock_enable(RCU_AF);
}