#ifndef __HEATER_PWM_H__
#define __HEATER_PWM_H__

#include "os_type.h"

// Initialize the heater GPIO and start 20 Hz software PWM.
void ICACHE_FLASH_ATTR heater_pwm_init(uint8 gpio_no);

// Set heater demand from 0% to 100%.
// The new value is applied at the beginning of the next PWM frame.
void ICACHE_FLASH_ATTR heater_pwm_set_duty(uint8 duty_percent);

// Immediately force the heater GPIO low and stop PWM demand.
void ICACHE_FLASH_ATTR heater_pwm_force_off(void);

#endif
