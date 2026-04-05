#include "USART.h"
/***************************************************************************
 * @brief  USART0初始化（重映射到PB6_TX PB7_RX）
 * @param  None
 * @retval None
 * @note   固件库3.24 USART → 串口重映射+9600波特率配置
 *         参数：9600 8N1（无校验，8数据位，1停止位）
 ***************************************************************************/
void gd_eval_com_init(void)
{
    // 使能GPIOB+USART0时钟
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_USART0);

    // USART0重映射到PB6/PB7
    gpio_pin_remap_config(GPIO_USART0_REMAP, ENABLE);

    // PB6：USART0_TX 复用推挽输出
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
    // PB7：USART0_RX 浮空输入
    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_7);

    // 串口参数配置
    usart_deinit(USART0);
    usart_baudrate_set(USART0, 9600);             // 波特率9600
    usart_word_length_set(USART0, USART_WL_8BIT); // 8位数据位
    usart_stop_bit_set(USART0, USART_STB_1BIT);   // 1位停止位
    usart_parity_config(USART0, USART_PM_NONE);   // 无校验
    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE); // 发送使能
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);   // 接收使能
    usart_enable(USART0);                                 // 使能串口
}

/***************************************************************************
 * @brief  printf重定向到USART0
 * @param  ch：发送字符
 * @retval 发送的字符
 * @note   标准C库重定向，实现printf串口打印
 ***************************************************************************/
int fputc(int ch, FILE *f)
{
    usart_data_transmit(USART0, (uint8_t)ch);
    // 等待发送完成
    while (RESET == usart_flag_get(USART0, USART_FLAG_TBE))
        ;
    return ch;
}