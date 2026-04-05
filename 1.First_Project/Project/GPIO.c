#include "GPIO.h"
/***************************************************************************
 * @brief  GPIO基础配置
 * @param  None
 * @retval None
 * @note   固件库3.15 GPIO → 通用/复用引脚配置
 ***************************************************************************/
void gpio_config(void)
{
    // 使能GPIOA+AFIO时钟
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);

    // PA7：PWM复用输出（已在pwm_init初始化，此处冗余保留）
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_7);
}