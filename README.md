# ESP8266 NonOS Heatbed Controller

Firmware for an ESP8266 board running the Espressif ESP8266 NonOS SDK. This repository is a starting point for projects targeting the same board and wiring; read this file before changing hardware assumptions or flashing firmware.

> **Hardware safety:** This firmware controls a high-current heating load. Never connect a heater directly to an ESP8266 pin. Use a correctly rated external driver, independent thermal protection, and a fuse. Test with the heater power disconnected first. Firmware is not a safety device.

## Board and wiring assumptions

The code is configured for a NodeMCU-style ESP8266 board:

| Function | Connection / assumption |
| --- | --- |
| Heater control | GPIO5 (NodeMCU D1) to an external MOSFET/driver input |
| Temperature sensor | 100 kOhm NTC thermistor, B=3950, connected from the measured 3.345 V supply to A0 |
| ADC divider | 10.04 kOhm external resistor from A0 to ground, in parallel with the NodeMCU A0 board divider |
| ADC calibration | 3.13 V full-scale ADC input range used by the firmware |
| Flash | 4 MB flash, NonOS SDK partition map 6, two OTA partitions |
| UART | 115200 baud for firmware log output |

These are firmware assumptions, not universal ESP8266 specifications. ESP-12 modules, bare ESP8266 modules, and different NodeMCU revisions may have different A0 input ranges and dividers. Verify the exact board schematic, resistor values, sensor wiring, supply voltage, and driver polarity before powering the circuit. The thermistor measurement and GPIO polarity must be recalibrated if your hardware differs.

In the current source, the temperature setpoint is 110 C but the safety cutoff is 90 C (`setpoint` and `T_MAX_SAFE` in `user/user_main.c`). Resolve this mismatch for your application before using the heater; do not increase the safety limit just to make the setpoint reachable. The controller parameters, sensor calibration, pin, and cutoff are all project-specific.

## Repository map

- `user/user_main.c` — board setup, ADC/thermistor conversion, temperature control, safety cutoff, and application entry point.
- `user/heater_pwm.c` / `user/heater_pwm.h` — timer-based GPIO PWM output.
- `user/user_config.h` — SDK configuration and placeholder Wi-Fi credentials. Replace placeholders only if your application needs Wi-Fi; never commit real credentials.
- `Makefile` — firmware build, flash, and erase targets.
- `.github/copilot-instructions.md` — hardware and safety context for coding assistants working from this repository.

## Build environment

This project uses the **ESP8266 NonOS SDK** and the **Xtensa LX106 GCC toolchain**; it is not an ESP-IDF project and cannot be built with the standard ESP-IDF workflow.

Install or locate:

1. The ESP8266 NonOS SDK, including its `include`, `lib`, `ld`, and `bin` directories.
2. The `xtensa-lx106-elf-gcc` toolchain, available on `PATH` in the shell that runs Make.
3. GNU Make and Python 3, with `esptool` installed for image creation and flashing (`python -m pip install esptool`).
4. A Git Bash/MSYS-compatible shell on Windows, or a Unix-like shell with the equivalent tools.

Set `SDK_BASE` to your SDK directory and make sure the compiler and Python are available:

```sh
make SDK_BASE=/path/to/ESP8266_NONOS_SDK
```

On Windows, run Make from Git Bash/MSYS and use a path form accepted by that environment, for example:

```sh
make SDK_BASE=/d/esp/ESP8266_NONOS_SDK
```

For a fresh clone, copy `Makefile.local.example` to `Makefile.local`, then edit the paths for your computer:

```sh
cp Makefile.local.example Makefile.local
```

Set `SDK_BASE` to the ESP8266 **NonOS** SDK and `XTENSA` to the matching NonOS compiler prefix (the path before `gcc`, ending in `xtensa-lx106-elf-`). Do not mix in the ESP8266 RTOS SDK or its toolchain. `Makefile.local` is ignored by Git, so personal paths are not published. The default SDK location is `$HOME/ESP8266_NONOS_SDK` if you do not create a local file. A successful build writes `bin/heatbed.bin` and `heatbed.out`; these are generated artifacts and are not tracked in Git.

## Flashing

**Confirm the serial port, flash size, partition layout, and connected board before running either command.** The flash target erases/writes flash addresses and uses SDK boot/init data files.

Build and flash (replace `COM5` with your board's serial port):

```sh
make flash ESPPORT=COM5
```

If needed, set the baud rate explicitly:

```sh
make flash ESPPORT=COM5 ESPBAUD=460800
```

To erase the device instead:

```sh
make erase_flash ESPPORT=COM5
```

The Makefile currently assumes the SDK's `boot_v1.7.bin`, `esp_init_data_default_v08.bin`, and `blank.bin` files and the project's 4 MB/map-6 OTA layout. Do not change flash map, flash size, partition offsets, or image addresses independently; they must remain consistent with the board and SDK.

## Adapting this template

Before making a new board project, inspect the pin and sensor definitions, analog input range, calibration values, control limits, flash map, and `Makefile`. Update the board assumptions in this README when those change. Keep credentials out of source control, build with warnings enabled, and validate output behavior with the heater disconnected before connecting any powered load.

## Reusable starter template

For a clean, heater-free NonOS starter, use the separate [ESP8266 NonOS Board Template](https://github.com/chimaeraa/esp8266-nonos-board-template). It has a minimal application entry point and setup notes without the heatbed-specific sensor or control logic.
