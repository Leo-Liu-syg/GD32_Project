#include "GPIO.h"
#define BOARD_ADC_CHANNEL ADC_CHANNEL_13
#define ADC_GPIO_PORT_RCU RCU_GPIOC
#define ADC_GPIO_PORT GPIOC
#define ADC_GPIO_PIN GPIO_PIN_3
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