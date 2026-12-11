#include "heater_pwm.h"
#include "eagle_soc.h"
#include "gpio.h"
#include "osapi.h"

#define HEATER_PWM_PERIOD_TICKS 50
#define HEATER_PWM_TICK_MS      1
#define HEATER_PWM_MAX_PERCENT  100

static os_timer_t heater_pwm_timer;
static volatile uint8 heater_gpio = 0;
static volatile uint8 heater_duty_percent = 0;
static uint8 heater_frame_duty_ticks = 0;
static uint8 heater_pwm_tick = 0;

// Advance one millisecond in the 50-tick PWM frame.
static void ICACHE_FLASH_ATTR heater_pwm_tick_callback(void *arg)
{
    // Tick zero starts a frame, so changes become stable whole-frame duty.
    if (heater_pwm_tick == 0) {
        if (heater_duty_percent >= HEATER_PWM_MAX_PERCENT) {
            heater_frame_duty_ticks = HEATER_PWM_PERIOD_TICKS;
        } else {
            heater_frame_duty_ticks =
                (heater_duty_percent * HEATER_PWM_PERIOD_TICKS +
                 HEATER_PWM_MAX_PERCENT / 2) / HEATER_PWM_MAX_PERCENT;
        }
    }

    // The GPIO is high for the ON ticks, then low for the remaining ticks.
    GPIO_OUTPUT_SET(heater_gpio,
                    heater_pwm_tick < heater_frame_duty_ticks ? 1 : 0);

    // Advance through the frame; tick 50 wraps back to tick zero.
    heater_pwm_tick++;
    if (heater_pwm_tick >= HEATER_PWM_PERIOD_TICKS) {
        heater_pwm_tick = 0;
    }
}

void ICACHE_FLASH_ATTR heater_pwm_init(uint8 gpio_no)
{
    heater_gpio = gpio_no;

    // Configure GPIO5 as a general-purpose output.
    if (gpio_no == 5) {
        PIN_FUNC_SELECT(PERIPHS_IO_MUX_GPIO5_U, FUNC_GPIO5);
    }

    GPIO_OUTPUT_SET(gpio_no, 0);
    heater_duty_percent = 0;
    heater_frame_duty_ticks = 0;
    heater_pwm_tick = 0;

    // Arm a repeat timer every 1 ms; it never restarts when duty changes.
    os_timer_disarm(&heater_pwm_timer);
    os_timer_setfn(&heater_pwm_timer, heater_pwm_tick_callback, NULL);
    os_timer_arm(&heater_pwm_timer, HEATER_PWM_TICK_MS, 1);
}

void ICACHE_FLASH_ATTR heater_pwm_set_duty(uint8 duty_percent)
{
    // Clamp input so an invalid controller value cannot produce >100%.
    if (duty_percent > HEATER_PWM_MAX_PERCENT) {
        duty_percent = HEATER_PWM_MAX_PERCENT;
    }

    // Store the demand; tick zero will apply it to a complete frame.
    heater_duty_percent = duty_percent;
}

void ICACHE_FLASH_ATTR heater_pwm_force_off(void)
{
    heater_duty_percent = 0;
    heater_frame_duty_ticks = 0;
    heater_pwm_tick = 0;
    GPIO_OUTPUT_SET(heater_gpio, 0);
}
