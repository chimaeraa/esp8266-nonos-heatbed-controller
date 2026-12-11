#include "user_config.h"
//#include "ets_sys.h"
#include "osapi.h"
#include "os_type.h"
#include "user_interface.h"
#include "heater_pwm.h"
#include <math.h>



// ---------- External & Internal Pulldown Network ----------
// Measured resistance of your physical external pulldown resistor (10.04 kOhm = 10040.0 Ohms).
#define R_EXT_PULLDOWN 10040.0

// NodeMCU onboard A0 voltage divider resistance to ground (220 kOhm + 100 kOhm = 320000.0 Ohms).
#define R_NODEMCU_A0   320000.0

// Equivalent parallel resistance (R1 * R2) / (R1 + R2) seen at the A0 junction (~9734.6 Ohms).
// The compiler evaluates this constant expression at compile time with zero runtime CPU overhead.
#define R_FIXED        ((R_EXT_PULLDOWN * R_NODEMCU_A0) / (R_EXT_PULLDOWN + R_NODEMCU_A0))

// ---------- Hardware & PID Constants ----------
#define PIN_HEATER 5 // GPIO 5 (D1)
//#define R_FIXED    9734.6  // 100k external pulldown in parallel with NodeMCU's 220k+100k A0 divider
#define R_NOMINAL  100000.0
#define T_NOMINAL  25.0
#define B_COEFF    3950.0
// Calibrated NodeMCU A0 full-scale range (adjusted from nominal 3.2V to remove +2C ADC offset)
#define ADC_INPUT_RANGE_VOLTAGE 3.13   // NodeMCU A0: (220k + 100k) / 100k
// Measured voltage at the NodeMCU 3.3V supply pin
#define THERMISTOR_SUPPLY_VOLTAGE 3.345

#define T_MIN_SAFE 0.0
#define T_MAX_SAFE 90
#define TEMP_REPORT_INTERVAL_SEC 1
#define CONTROL_INTERVAL_MS 100
#define TEMP_REPORT_INTERVAL_TICKS ((TEMP_REPORT_INTERVAL_SEC * 1000U) / CONTROL_INTERVAL_MS)
#define PWM_SLEW_PER_SEC 10

float Kp = 12.0;
float Ki = 0.15;
float setpoint = 110.0;

float integral = 0.0;
static float heat_start_temp = 0.0;
static uint8 heat_start_temp_valid = 0;
static float applied_pwm_output = 0.0;

static os_timer_t pid_timer;
static uint8 temp_report_ticks = 0;

// ---------- Partition Table ----------
#define OTA_PARTITION_SIZE 0xE0000

static const partition_item_t part_table[] = {
    {SYSTEM_PARTITION_BOOTLOADER, 0x000000, 0x001000},
    {SYSTEM_PARTITION_OTA_1,      0x001000, OTA_PARTITION_SIZE},
    {SYSTEM_PARTITION_OTA_2,      0x101000, OTA_PARTITION_SIZE},
    {SYSTEM_PARTITION_RF_CAL,     0x3FB000, 0x001000},
    {SYSTEM_PARTITION_PHY_DATA,   0x3FC000, 0x001000},
    {SYSTEM_PARTITION_SYSTEM_PARAMETER, 0x3FD000, 0x003000},
};

/**
 * Register the firmware partition table before normal initialization.
 *
 * Takes no arguments and returns no value. Stays in an infinite loop if
 * registration fails.
 */
void ICACHE_FLASH_ATTR user_pre_init(void)
{
    if (!system_partition_table_regist(part_table,
            sizeof(part_table) / sizeof(part_table[0]),
            SPI_FLASH_SIZE_MAP)) {
        os_printf("Partition table registration failed\n");
        while (1) {}
    }
}

// ---------- Thermistor Read ----------
/**
 * Read the ADC and convert the thermistor voltage to temperature.
 *
 * Takes no arguments; reads the ADC directly.
 * @return Temperature in degrees Celsius, or -273.15 when the reading is invalid.
 */
float ICACHE_FLASH_ATTR read_thermistor(void) {
    // system_adc_read() returns 0-1023
    int adc = system_adc_read();
    //os_printf( "ADC Reading: %d\n", (int)adc);
    float voltage = adc * (ADC_INPUT_RANGE_VOLTAGE / 1023.0);
    if (voltage <= 0.0 || voltage >= THERMISTOR_SUPPLY_VOLTAGE) return -273.15;

    // Wiring: 3.3 V -> NTC -> ADC junction -> 9.5 kOhm -> GND.
    float rTherm = R_FIXED * (THERMISTOR_SUPPLY_VOLTAGE / voltage - 1.0);
    if (rTherm <= 0) return -273.15;

    float steinhart = rTherm / R_NOMINAL;
    steinhart = log(steinhart);
    steinhart /= B_COEFF;
    steinhart += 1.0 / (T_NOMINAL + 273.15);
    steinhart = 1.0 / steinhart;
    steinhart -= 273.15;

    return steinhart;
}

// ---------- PID & Control Loop ----------
/**
 * Run one temperature-control step and update heater PWM.
 *
 * @param arg Timer callback context; unused. The timer currently passes NULL.
 * Returns no value.
 */
void ICACHE_FLASH_ATTR pid_loop(void *arg) {
    float temp = read_thermistor();
    uint8 report_now = (++temp_report_ticks >= TEMP_REPORT_INTERVAL_TICKS);
    if (report_now) temp_report_ticks = 0;

    // Safety Check
    if (temp < T_MIN_SAFE || temp > T_MAX_SAFE) {
        applied_pwm_output = 0.0;
        heater_pwm_force_off(); // Immediately switch GPIO off and reset PWM frame state.
        integral = 0.0;
                os_printf("Temp: %d.%d C\n",(int)temp, (int)((temp - (int)temp) * 100));
        if (report_now) os_printf("SAFETY CUTOFF ACTIVE!\n");
        return;
    }

    // Capture the starting temperature once so the approach taper stays fixed for this heating run.
    if (!heat_start_temp_valid) {
        heat_start_temp = temp;
        heat_start_temp_valid = 1;
    }

    // Use full power for the first 80% of the rise, then smoothly taper over the final 20%.
    float heating_range = setpoint - heat_start_temp;
    float taper_width = heating_range * 0.2;
    float curve_output = 0.0;
    if (heating_range > 0.0 && taper_width > 0.0) {
        float taper_start = setpoint - taper_width;
        if (temp <= taper_start) {
            curve_output = 255.0;
        } else if (temp < setpoint) {
            float remaining = (setpoint - temp) / taper_width;
            float smooth_curve = remaining * remaining * (3.0 - 2.0 * remaining);
            curve_output = 255.0 * smooth_curve;
        }
    }

    // PI correction supplies hold power at target and reduces output above target.
    float dt = CONTROL_INTERVAL_MS / 1000.0; // Elapsed seconds between PI updates.
    float error = setpoint - temp; // Positive error means the bed is below target.
    float candidateIntegral = integral + error * dt; // Propose adding this step's error.
    float integral_limit = Ki > 0.0 ? 255.0 / Ki : 0.0; // Allow integral to represent up to full-scale hold power.
    if (candidateIntegral > integral_limit) candidateIntegral = integral_limit; // Bound positive integral accumulation.
    if (candidateIntegral < 0.0) candidateIntegral = 0.0; // Keep heating integral nonnegative.

    float overTargetCorrection = error < 0.0 ? Kp * error : 0.0;
    float candidateOutput = curve_output + overTargetCorrection + Ki * candidateIntegral;
    if ((candidateOutput >= 0.0 && candidateOutput <= 255.0) ||
        (candidateOutput > 255.0 && error < 0.0) ||
        (candidateIntegral < integral)) { // Accept in-range output or unwind integral saturation.
        integral = candidateIntegral;
    }

    float output = curve_output + overTargetCorrection + Ki * integral;
    if (output > 255.0) output = 255.0; // Keep PI output within its 0-255 range.
    if (output < 0.0)   output = 0.0;

    float max_change = PWM_SLEW_PER_SEC * dt; // Limit command changes to 10 output points per second.
    if (output > applied_pwm_output) {
        applied_pwm_output += max_change;
        if (applied_pwm_output > output) applied_pwm_output = output;
    } else if (output < applied_pwm_output) {
        applied_pwm_output -= max_change;
        if (applied_pwm_output < output) applied_pwm_output = output;
    }

    // Convert the 0-255 control output to 0-100 percent for the PWM module.
    uint8 duty_percent =
        (uint8)((applied_pwm_output / 255.0) * 100.0 + 0.5);
    heater_pwm_set_duty(duty_percent);

    if (report_now) {
        os_printf("Temp: %d.%d C, PWM target/applied: %d/%d\n",
                  (int)temp, (int)((temp - (int)temp) * 100),
                  (int)output, (int)applied_pwm_output);
    }
}

// ---------- Entry Point ----------
/**
 * Initialize UART, GPIO heater PWM, and the 100 ms temperature-control timer.
 *
 * Takes no arguments and returns no value.
 */
void user_init(void)
{
    uart_div_modify(0, UART_CLK_FREQ / 74880); // Match the ESP8266 ROM boot log baud rate.
    os_printf("\nNonOS Heatbed Controller Started\n");

    // Start an independent 20 Hz GPIO PWM timer (50 x 1 ms ticks).
    heater_pwm_init(PIN_HEATER);

    // Update temperature control every 100 ms.
    os_timer_setfn(&pid_timer, (os_timer_func_t *)pid_loop, NULL);
    os_timer_arm(&pid_timer, CONTROL_INTERVAL_MS, 1);
}