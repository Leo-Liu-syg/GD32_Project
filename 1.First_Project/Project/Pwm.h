#ifndef PWM_H
#define PWM_H

#include "main.h"

void pwm_init(void);
void pwm_update(uint32_t freq, uint8_t duty);

#endif