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
| UART | 74880 baud for firmware log output |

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
2. The matching Xtensa LX106 GCC toolchain; set `XTENSA` to its compiler prefix.
3. GNU Make and Python 3, with `esptool` installed for flashing (`python -m pip install esptool`).
4. A Git Bash/MSYS-compatible shell on Windows, or a Unix-like shell with the equivalent tools.

Set the NonOS SDK, compiler prefix, and Python interpreter for your system. For repeat builds, copy the example to the ignored local config and edit its paths:

```sh
cp Makefile.local.example Makefile.local
make
```

Alternatively, pass the paths directly to Make:

```sh
make SDK_BASE=/path/to/ESP8266_NONOS_SDK \
     XTENSA=/path/to/xtensa-lx106-elf/bin/xtensa-lx106-elf- \
     PYTHON=python3
```

On Windows, run Make from Git Bash/MSYS and use paths it understands, such as `/d/path/to/ESP8266_NONOS_SDK`. `XTENSA` is the compiler prefix ending in `xtensa-lx106-elf-`. Install esptool into the selected Python for flashing. A successful build writes `bin/heatbed.bin` and `heatbed.out`; these are generated artifacts and are not tracked in Git.
The workspace starts `bash` by command name; if your Git Bash/MSYS executable is not on `PATH`, edit the workspace terminal profile or use that shell directly.

For VS Code, copy `ESP8266-NONOS-HeatBead.example.code-workspace` to `ESP8266-NONOS-HeatBead.code-workspace` and set its terminal path and `PATH` entries for your MSYS2 installation. The copied workspace and `Makefile.local` are ignored, so machine-specific paths stay local.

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

The Makefile builds an SDK-compatible `user1` image and assumes the SDK's `boot_v1.7.bin`, `esp_init_data_default_v08.bin`, and `blank.bin` files and the project's 4 MB/map-6 OTA layout. It writes the bootloader at `0x00000`, user1 at `0x001000`, blank sectors at `0x0FE000` and `0x3FE000`, and init data at `0x3FC000`. These offsets follow the ESP8266 NonOS SDK documentation; do not change them independently.

To recover from a full chip erase, build and flash with the board's serial port selected:

```sh
make erase_flash ESPPORT=COM5
make flash ESPPORT=COM5
```

The flash target rebuilds the firmware and writes all required boot, application, initialization, and blank-sector images. `0x101000` is reserved for a separately generated `user2` OTA image.

The application serial output uses 74880 baud. Some serial monitors toggle DTR/RTS when opened and can put the ESP8266 into UART download mode; disable auto-reset or DTR/RTS if reset prints `boot mode:(1,...)` instead of starting the application.

## Adapting this template

Before making a new board project, inspect the pin and sensor definitions, analog input range, calibration values, control limits, flash map, and `Makefile`. Update the board assumptions in this README when those change. Keep credentials out of source control, build with warnings enabled, and validate output behavior with the heater disconnected before connecting any powered load.

## Use as a GitHub template

After this repository has been pushed to GitHub, open its **Settings → General** page and enable **Template repository**. Future projects can then use **Use this template** to create their own repository with the board documentation and starter firmware.
