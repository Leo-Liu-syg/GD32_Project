/***************************************************************************/ /**
   文件: main.c
   作者: Zhengyu https://gzwelink.taobao.com
   版本: V1.0.0
   时间: 202101201
     平台:MINI-GD32F303RCT6开发板
     微信号:gzwelink
 1.一个IO口PB5，用输出，一秒钟反转一次控制一个灯
 2.一个IO口PA4，用DAC，一秒钟输出1V(近似)，一秒钟输出2V(近似)，来回循环控制一个灯 【用万用表确定电压对不对】
 3.一个引脚PA5采集adc，接dc电源，通过串口，一秒输出一次电压，格式为 [info] adc value %d mv
 4. 一个引脚PA7输出PWM, 一秒输出3KHz 40占空比，第二秒停止，第三秒输出10KHz 80占空比，第四秒暂停，一直循环
 *******************************************************************************/

#include "gd32f30x.h"
#include "systick.h"
#include <stdio.h>
#include "gd32f30x_adc.h"

// DAC宏定义
#define DAC_OUT_1V 0x4FF0
#define DAC_OUT_2V 0x9FE0

uint16_t adc_value;
uint16_t Vol_Value;

volatile unsigned char DAC_Flag = 0;
volatile unsigned char ADC_Flag_1s = 0;
volatile unsigned char PWM_Flag = 0;

// ? 手册正确版：PA7 = TIMER2_CH1
// ==========================================================================
void pwm_init(void)
{
    timer_oc_parameter_struct timer_ocintpara;
    timer_parameter_struct timer_initpara;

    rcu_periph_clock_enable(RCU_TIMER2);
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);

    // PA7 复用推挽输出
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_7);

    // 1MHz 计数时钟
    timer_initpara.prescaler = 119;
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = 999;
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_init(TIMER2, &timer_initpara);

    // ? 必须用 CH1
    timer_ocintpara.ocpolarity = TIMER_OC_POLARITY_HIGH;
    timer_ocintpara.outputstate = TIMER_CCX_ENABLE;
    timer_channel_output_config(TIMER2, TIMER_CH_1, &timer_ocintpara);
    timer_channel_output_mode_config(TIMER2, TIMER_CH_1, TIMER_OC_MODE_PWM0);
    
    // ? 必须开影子寄存器
    timer_channel_output_shadow_config(TIMER2, TIMER_CH_1, TIMER_OC_SHADOW_ENABLE);

    timer_auto_reload_shadow_enable(TIMER2);
    timer_enable(TIMER2);
}

void pwm_update(uint32_t freq, uint8_t duty)
{
    uint32_t period, pulse;

    if (freq == 0)
    {
        // ? CH1
        timer_channel_output_state_config(TIMER2, TIMER_CH_1, TIMER_CCX_DISABLE);
        return;
    }

    period = 1000000 / freq - 1;
    pulse = period * duty / 100;

    timer_autoreload_value_config(TIMER2, period);
    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_1, pulse);
    timer_channel_output_state_config(TIMER2, TIMER_CH_1, TIMER_CCX_ENABLE);
    
    // 重置计数器，波形立即生效
    timer_counter_value_config(TIMER2, 0);
}

// ==========================================================================
// 【1ms计时专用】TIMER1  负责LED、DAC、ADC、串口
// ==========================================================================
void timer_config(void)
{
    timer_parameter_struct timer_initpara;

    rcu_periph_clock_enable(RCU_TIMER1);
    timer_deinit(TIMER1);

    timer_initpara.prescaler = 119;
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = 999;
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_init(TIMER1, &timer_initpara);

    nvic_priority_group_set(NVIC_PRIGROUP_PRE1_SUB3);
    nvic_irq_enable(TIMER1_IRQn, 0, 1);
    timer_interrupt_enable(TIMER1, TIMER_INT_UP);
    timer_enable(TIMER1);
}
// GPIO管脚配置
void gpio_config(void)
{
    rcu_periph_clock_enable(RCU_GPIOA); // GPIOA时钟使能
    rcu_periph_clock_enable(RCU_AF);    // 管脚复用时钟alternate function clock使能

    /*Configure PA1 PA2 PA3(TIMER1 CH1 CH2 CH3) as alternate function*/
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_7); // PA7配置成输出
    // gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);//PA2配置成输出
    // gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3);//PA3配置成输出
}

// 串口发送和接收缓冲区定义
// USART0初始化，使用PB6(TX),PB7(RX)脚，9600波特率，无校验，8位数据，1位停止
void gd_eval_com_init(void)
{
    /* enable GPIO clock */
    rcu_periph_clock_enable(RCU_GPIOB); // 使能GPIOB时钟

    /* enable USART clock */
    rcu_periph_clock_enable(RCU_USART0);                              // 使能USART0时钟
    gpio_pin_remap_config(GPIO_USART0_REMAP, ENABLE);                 // PB6,PB7需要重映射
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6); // PB6输出

    /* configure USART Rx as alternate function push-pull */
    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_7); // PB7输入
    /* USART configure */
    usart_deinit(USART0);
    usart_baudrate_set(USART0, 9600);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_parity_config(USART0, USART_PM_NONE);
    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_enable(USART0); // 使能USART0
}
// adc配置
void adc_config(void)
{
    /* reset ADC */
    adc_deinit(ADC1);

    //    /* ADC mode config */
    adc_mode_config(ADC_MODE_FREE);
    /* ADC continous function enable */
    adc_special_function_config(ADC1, ADC_CONTINUOUS_MODE, ENABLE);

    /* ADC data alignment config */
    adc_data_alignment_config(ADC1, ADC_DATAALIGN_RIGHT);
    /* ADC resolusion 6B */
    // adc_resolution_config(ADC1, ADC_RESOLUTION_6B);
    /* ADC channel length config */
    adc_channel_length_config(ADC1, ADC_REGULAR_CHANNEL, 1);

    /* ADC regular channel config */
    adc_regular_channel_config(ADC1, 0, ADC_CHANNEL_5, ADC_SAMPLETIME_55POINT5);

    /* ADC trigger config */
    adc_external_trigger_source_config(ADC1, ADC_REGULAR_CHANNEL, ADC0_1_2_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(ADC1, ADC_REGULAR_CHANNEL, ENABLE);

    /* enable ADC interface */
    adc_enable(ADC1);
    delay_1ms(1);
    /* ADC calibration and reset calibration */
    adc_calibration_enable(ADC1);
    /* enable ADC interface */
    //	adc_software_trigger_enable(ADC0,ADC_REGULAR_CHANNEL);
}

void dac_config(void)
{
    dac_deinit();
    /* configure the DAC0 */
    dac_trigger_disable(DAC0);
    dac_wave_mode_config(DAC0, DAC_WAVE_DISABLE);
    dac_output_buffer_enable(DAC0);

    /* 只使能DAC0 */
    dac_enable(DAC0);
    // 初始输出 1V
    dac_data_set(DAC0, DAC_ALIGN_12B_L, DAC_OUT_1V);
}

// 串口printf重定向
int fputc(int ch, FILE *f)
{
    usart_data_transmit(USART0, (uint8_t)ch);
    while (RESET == usart_flag_get(USART0, USART_FLAG_TBE))
        ;
    return ch;
}
int main(void)
{
    rcu_ahb_clock_config(RCU_AHB_CKSYS_DIV1); // 设置主频120M(#define __SYSTEM_CLOCK_120M_PLL_HXTAL           (uint32_t)(120000000),8M外部晶振  (#define HXTAL_VALUE    ((uint32_t)8000000))
    systick_config();                         // 1ms systick
    rcu_periph_clock_enable(RCU_AF);          // AF时钟使能
    delay_1ms(1000);                          // 等待1000ms

    //  ==================== ADC PB4 配置 ====================
    gpio_pin_remap_config(GPIO_SWJ_NONJTRST_REMAP, ENABLE);
    rcu_periph_clock_enable(RCU_GPIOB);
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_4);
    // ==================== LED 配置 ====================
    // LED PB5引脚翻转
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_5);
    // ==================== ADC 配置 ====================
    // 配置PA5 ADC引脚
    rcu_periph_clock_enable(RCU_GPIOA);
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_5);

    /* enable ADC1 clock */
    rcu_periph_clock_enable(RCU_ADC1);
    /* config ADC clock */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV8);

    adc_config();
    adc_software_trigger_enable(ADC1, ADC_REGULAR_CHANNEL);

    // ==================== PA4(DAC0) 配置 ====================
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_DAC);
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_4);
    dac_config();

    // ==================== 定时器1&PWM配置 ====================
    timer_config();
    pwm_init(); // ? 加上这一行！初始化 PWM TIMER2

    // ==================== 串口 配置 ====================
    gd_eval_com_init();
    nvic_irq_enable(USART0_IRQn, 0, 0); // 使能USART0中断

    while (1)
    {
        // ========== 1. DAC 每1秒切换 1V ? 2V ==========
        if (DAC_Flag == 0)
        {
            dac_data_set(DAC0, DAC_ALIGN_12B_L, DAC_OUT_2V);
        }
        else if (DAC_Flag == 1)
        {
            dac_data_set(DAC0, DAC_ALIGN_12B_L, DAC_OUT_1V);
        }

        // ========== 2. ADC读取电压值 ==========
        if (ADC_Flag_1s == 1)
        {
            adc_flag_clear(ADC1, ADC_FLAG_EOC); // 清ADC结束标志
            while (SET != adc_flag_get(ADC1, ADC_FLAG_EOC))
            { // 判断是否结束
            }
            adc_value = ADC_RDATA(ADC1);         // 读取ADC寄存器值
            Vol_Value = adc_value * 3300 / 4095; // 寄存器值转换成电压值
            ADC_Flag_1s = 0;                     // 清除1s标志位
                                                 // 直接在这里 printf 输出
            printf("[info] adc value %d mv\r\n", Vol_Value);
        }
    }
    return 0;
}

// 定时器1中断服务函数
//  功能：1ms进一次，计数到1000 = 1秒
void TIMER1_IRQHandler(void)
{
    static uint16_t cnt = 0; // 静态变量：断电前一直保存数值

    // 检查是否是更新中断
    if (timer_interrupt_flag_get(TIMER1, TIMER_INT_UP) == SET)
    {
        cnt++;
        if (cnt >= 1000) // 1ms × 1000 = 1秒
        {
            cnt = 0;
            // ========== 1. PB5 电平翻转 ==========
            gpio_bit_write(GPIOB, GPIO_PIN_5, !gpio_output_bit_get(GPIOB, GPIO_PIN_5));

            // ========== 2. DAC 旗帜切换 ==========
            if (DAC_Flag == 0)
            {
                DAC_Flag = 1;
            }
            else if (DAC_Flag == 1)
            {
                DAC_Flag = 0;
            }
            // ========== 3. ADC 1s标志位置位 ==========
            ADC_Flag_1s = 1;

            // ========== 4. PWM 旗帜切换 ==========
            switch (PWM_Flag)
            {
            case 0:
                pwm_update(3000, 40);
                break;
            case 1:
                pwm_update(0, 0);
                break;
            case 2:
                pwm_update(10000, 80);
                break;
            case 3:
                pwm_update(0, 0);
                break;
            }
            PWM_Flag++;
            if (PWM_Flag >= 4)
                PWM_Flag = 0;
        }
        timer_interrupt_flag_clear(TIMER1, TIMER_INT_UP); // 清除中断标志
    }
}

// 串口收发中断服务函数
void USART0_IRQHandler(void)
{
    // 暂时空的，不需要收发中断
}
