# Instructions for coding assistants

Read `README.md` before changing firmware. This repository targets a NodeMCU-style ESP8266 using the ESP8266 NonOS SDK; it is not an ESP-IDF project.

- Treat the board, sensor, ADC calibration, GPIO, flash map, partitions, and heater limits in `README.md` and `user/user_main.c` as hardware-specific assumptions. Do not guess replacements; ask for exact board and circuit details when they are missing.
- Heater control is safety-critical. Never remove or weaken the cutoff, imply that firmware alone makes a heater safe, or recommend directly driving a heater from an ESP8266 GPIO. Preserve independent hardware thermal protection and advise disconnected-load testing after control changes.
- Keep setpoint and maximum-safe-temperature behavior consistent. The current source's 110 C setpoint exceeds its 90 C cutoff; point this out rather than silently changing either value.
- Do not add real Wi-Fi credentials, serial identifiers, or machine-specific toolchain paths to tracked files.
- Preserve the ESP8266 NonOS build and partition layout unless the user specifically requests a migration and provides the target hardware/SDK details.
- After firmware changes, build with the repository Makefile when the SDK/toolchain are available. Clearly report when the hardware toolchain is unavailable; do not claim a successful build or hardware test without running it.
