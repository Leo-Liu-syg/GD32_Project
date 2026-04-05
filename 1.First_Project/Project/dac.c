#include "dac.h"
#define DAC_OUT_1V 0x4FF0
#define DAC_OUT_2V 0x9FE0

/***************************************************************************
 * @brief  DAC0配置（PA4输出）
 * @param  None
 * @retval None
 * @note   固件库3.7 DAC → 无触发，输出缓冲使能
 *         初始输出1V
 ***************************************************************************/
void dac_config(void)
{
    // 复位DAC
    dac_deinit();
    // 关闭触发（直接输出）
    dac_trigger_disable(DAC0);
    // 关闭波形生成
    dac_wave_mode_config(DAC0, DAC_WAVE_DISABLE);
    // 使能输出缓冲
    dac_output_buffer_enable(DAC0);

    // 使能DAC0并初始输出1V
    dac_enable(DAC0);
    dac_data_set(DAC0, DAC_ALIGN_12B_L, DAC_OUT_1V);
}