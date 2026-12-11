#ifndef __USER_CONFIG_H__
#define __USER_CONFIG_H__

// -------------------------------------------------------
// Hardware Configuration
// -------------------------------------------------------
// 4MB Flash with 1MB + 1MB OTA partitions
#define SPI_FLASH_SIZE_MAP 6

// -------------------------------------------------------
// Wi-Fi Configuration (Not strictly needed for heatbed,
// but required by some SDK headers)
// -------------------------------------------------------
#define SSID "YOUR_WIFI_SSID"
#define PASSWORD "YOUR_WIFI_PASSWORD"

// -------------------------------------------------------
// SDK Features
// -------------------------------------------------------
#define USE_OPTIMIZE_PRINTF

#endif