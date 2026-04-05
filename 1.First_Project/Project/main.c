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

#include "main.h"

// ==================== DAC宏定义（12位左对齐，3.3V基准） ===================
// 1V对应数字量：0x4FF0，2V对应数字量：0x9FE0
#define DAC_OUT_1V 0x4FF0
#define DAC_OUT_2V 0x9FE0

// 全局变量
uint16_t adc_value;               // ADC原始采样值
uint16_t Vol_Value;               // ADC转换后的电压值(mV)
volatile uint8_t DAC_Flag = 0;    // DAC输出切换标志
volatile uint8_t ADC_Flag_1s = 0; // ADC 1s采集标志
volatile uint8_t PWM_Flag = 0;    // PWM模式切换标志

int main(void)
{
    // 系统时钟配置：AHB=120MHz不分频
    rcu_ahb_clock_config(RCU_AHB_CKSYS_DIV1);
    // SysTick初始化：1ms延时
    systick_config();
    // 使能AFIO时钟
    rcu_periph_clock_enable(RCU_AF);
    delay_1ms(1000);

    // ==================== PB4 GPIO配置 ====================
    gpio_pin_remap_config(GPIO_SWJ_NONJTRST_REMAP, ENABLE);
    rcu_periph_clock_enable(RCU_GPIOB);
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_4);

    // ==================== PB5 LED配置 ====================
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_5);

    // ==================== PA5 ADC配置 ====================
    rcu_periph_clock_enable(RCU_GPIOA);
    // PA5配置为模拟输入（ADC专用）
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_5);
    // 使能ADC1时钟
    rcu_periph_clock_enable(RCU_ADC1);
    // ADC时钟配置：PCLK2/8=15MHz
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV8);
    adc_config();
    // 软件触发ADC开始转换
    adc_software_trigger_enable(ADC1, ADC_REGULAR_CHANNEL);

    // ==================== PA4 DAC配置 ====================
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_DAC);
    // PA4配置为模拟输入（DAC专用）
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_4);
    dac_config();

    // ==================== 定时器&PWM配置 ====================
    timer_config(); // TIM1 1ms中断
    pwm_init();     // TIM2 PWM初始化

    // ==================== 串口配置 ====================
    gd_eval_com_init();
    // 使能串口中断（未使用，保留配置）
    nvic_irq_enable(USART0_IRQn, 0, 0);

    while (1)
    {
        // ========== 1. DAC 每1秒切换 1V/2V ==========
        if (DAC_Flag == 0)
        {
            dac_data_set(DAC0, DAC_ALIGN_12B_L, DAC_OUT_2V);
        }
        else
        {
            dac_data_set(DAC0, DAC_ALIGN_12B_L, DAC_OUT_1V);
        }

        // ========== 2. ADC 1s读取并打印电压 ==========
        if (ADC_Flag_1s == 1)
        {
            // 清除转换完成标志
            adc_flag_clear(ADC1, ADC_FLAG_EOC);
            // 等待转换完成
            while (SET != adc_flag_get(ADC1, ADC_FLAG_EOC))
                ;
            // 读取ADC原始值
            adc_value = ADC_RDATA(ADC1);
            // 转换为mV：12位ADC，3.3V基准 → 电压=采样值*3300/4095
            Vol_Value = adc_value * 3300 / 4095;
            ADC_Flag_1s = 0;
            // 串口打印
            printf("[info] adc value %d mv\r\n", Vol_Value);
        }
    }
    return 0;
}
/***************************************************************************
 * @brief  TIM1中断服务函数（1ms进一次）
 * @param  None
 * @retval None
 * @note   累计1000次=1s，触发LED/DAC/ADC/PWM动作
 ***************************************************************************/
void TIMER1_IRQHandler(void)
{
    static uint16_t cnt = 0; // 静态变量，保存计数值

    // 判断是否为更新中断
    if (timer_interrupt_flag_get(TIMER1, TIMER_INT_UP) == SET)
    {
        cnt++;
        // 1ms*1000=1s
        if (cnt >= 1000)
        {
            cnt = 0;

            // 1. PB5 LED电平翻转
            gpio_bit_write(GPIOB, GPIO_PIN_5, !gpio_output_bit_get(GPIOB, GPIO_PIN_5));

            // 2. DAC输出标志翻转
            DAC_Flag ^= 1;

            // 3. ADC 1s采集标志置位
            ADC_Flag_1s = 1;

            // 4. PWM循环切换：3KHz40%→停止→10KHz80%→停止
            switch (PWM_Flag)
            {
            case 0:
                pwm_update(3000, 40);
                break; // 第1s：3KHz，40%占空比
            case 1:
                pwm_update(0, 0);
                break; // 第2s：停止
            case 2:
                pwm_update(10000, 80);
                break; // 第3s：10KHz，80%占空比
            case 3:
                pwm_update(0, 0);
                break; // 第4s：停止
            }
            // PWM标志循环
            PWM_Flag = (PWM_Flag + 1) % 4;
        }
        // 清除中断标志位
        timer_interrupt_flag_clear(TIMER1, TIMER_INT_UP);
    }
}


// 串口收发中断服务函数
void USART0_IRQHandler(void)
{
    // 暂时空的，不需要收发中断
}
