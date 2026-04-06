#ifndef ADC_H
#define ADC_H

#include "main.h"

/**********函数声明**********/
/* ADC配置函数 */
void adc_config(void);
/* 均值滤波函数：采集N次，返回平均值 */
float adc_mean_filter(uint8_t channel, uint8_t times);

#endif
