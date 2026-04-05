#include "Pwm.h"

/***************************************************************************
 * @brief  PWM初始化(TIM2_CH1 PA7作为引脚)
 * @param  None
 * @retval None
 * @note   固件库3.23 TIMER → 通用定时器PWM输出配置
 *         时钟：1MHz计数时钟，PWM边沿对齐模式
 ***************************************************************************/
void pwm_init(void)
{
    timer_oc_parameter_struct timer_ocintpara; // 定时器输出通道结构体，输出通道结构体(手册563/683)
    timer_parameter_struct timer_initpara;

    // 定时器时基配置：
    timer_initpara.prescaler = 119;                     // 预分频119 → 120MHz/(119+1)=1MHz计数时钟
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;    // 边沿对齐
    timer_initpara.counterdirection = TIMER_COUNTER_UP; // 向上计数
    timer_initpara.period = 999;                        // 自动重装载值
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;    // 时钟分频1
    timer_init(TIMER2, &timer_initpara);

    // PWM通道配置：CH1，高电平有效，输出使能
    timer_ocintpara.ocpolarity = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate = TIMER_CCX_ENABLE;
    timer_channel_output_config(TIMER2, TIMER_CH_1, &timer_ocintpara);

    // 使能时钟：TIM2+GPIOA+AFIO
    rcu_periph_clock_enable(RCU_TIMER2);
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);

    // PA7配置：复用推挽输出(50MHz) → PWM输出专用模式
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_7);

    // 配置为PWM0模式（边沿对齐）
    timer_channel_output_mode_config(TIMER2, TIMER_CH_1, TIMER_OC_MODE_PWM0);

    // 使能影子寄存器：保证参数实时生效
    timer_channel_output_shadow_config(TIMER2, TIMER_CH_1, TIMER_OC_SHADOW_ENABLE);
    /*
        TIMER2,                // 参数1：通过定位基地址，来控制操作「哪个定时器」→ TIMER2
        TIMER_CH_1,            // 参数2：操作「这个定时器的哪个通道」→ CH1（0x0001U是通道编号）
        TIMER_OC_SHADOW_ENABLE // 参数3：给这个通道「配置什么功能」→ 使能影子寄存器
        3个参数通过switch-case组合成一个函数，函数内部根据参数配置通道控制类寄存器TIMERx_CHCTL1，达到功能配置的目的
    */    

    timer_auto_reload_shadow_enable(TIMER2);
    //控制寄存器 0 (TIMERx_CTL0)的ARSE位，开启自动重装载寄存器的影子功能，保证参数更新后立即生效

    timer_enable(TIMER2);//计数器使能
}

/***************************************************************************
 * @brief  PWM参数更新（频率+占空比）
 * @param  freq：PWM频率  duty：占空比(0-100)
 * @retval None
 * @note   频率计算：period = 1MHz/freq -1
 ***************************************************************************/
void pwm_update(uint32_t freq, uint8_t duty)
{
    uint32_t period, pulse;

    // 频率为0：关闭PWM输出
    if (freq == 0)
    {
        timer_channel_output_state_config(TIMER2, TIMER_CH_1, TIMER_CCX_DISABLE);
        return;
    }

    // 计算重装载值和比较值
    period = 1000000 / freq - 1;
    pulse = period * duty / 100;

    // 更新PWM参数
    timer_autoreload_value_config(TIMER2, period);
    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_1, pulse);
    timer_channel_output_state_config(TIMER2, TIMER_CH_1, TIMER_CCX_ENABLE);

    // 重置计数器，波形立即生效
    timer_counter_value_config(TIMER2, 0);
}