#include "Timer.h"

/***************************************************************************
 * @brief  定时器1配置（1ms中断，系统时基）
 * @param  None
 * @retval None
 * @note   固件库3.23 TIMER → 高级定时器时基+中断配置
 *         1ms中断：1MHz计数时钟，重装载999
 ***************************************************************************/
void timer_config(void)
{
    timer_parameter_struct timer_initpara;
    // 先使能TIM1时钟，再配置TIM1
    rcu_periph_clock_enable(RCU_TIMER1);
    timer_deinit(TIMER1);
    // 时基配置：1ms中断
    timer_initpara.prescaler = 119;
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = 999;
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_init(TIMER1, &timer_initpara);

    // 中断配置：抢占优先级0，子优先级1
    nvic_priority_group_set(NVIC_PRIGROUP_PRE1_SUB3);
    nvic_irq_enable(TIMER1_IRQn, 0, 1);

    // 使能更新中断+定时器
    timer_interrupt_enable(TIMER1, TIMER_INT_UP);
    timer_enable(TIMER1);
}
