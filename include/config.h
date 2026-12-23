#pragma once

#include "th_shared.h"

// Info-level logging (costs awake time). Use the esp32c6-debug env.
#ifndef TH_DEBUG
#define TH_DEBUG 0
#endif

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
// Board: Seeed XIAO ESP32-C6.
// AHT21 I2C pins are in th_shared.h (SDA = D2/GPIO2, SCL = D1/GPIO1).

// Optional push-button (to GND) that wakes the main core and opens a long BLE
// window. Must be an LP GPIO; on the XIAO that leaves D0 (GPIO0).
// Fit an external pull-up (100k to 3V3). Set to -1 to disable.
#define PIN_WAKE_BUTTON    0

// Battery sense: VBAT through a 10M/10M divider (hardware/th-logger.kicad_sch)
// to GPIO6, the MTCK pad on the back of the XIAO (ADC1 channel 6). It must be
// an ADC pin; D0..D2 are taken. Battery mV = ADC mV * NUM / DEN.
#define PIN_BAT_SENSE      6
#define BAT_DIVIDER_NUM    2
#define BAT_DIVIDER_DEN    1

// XIAO ESP32-C6 RF switch: GPIO3 LOW powers it, GPIO14 selects the antenna
// (LOW = on-board ceramic, HIGH = U.FL connector).
#define PIN_RF_SWITCH_EN   3
#define PIN_RF_ANT_SELECT  14
#define USE_EXTERNAL_ANTENNA 0

// ---------------------------------------------------------------------------
// BLE availability (the dominant power cost - tune for your battery)
// ---------------------------------------------------------------------------
// The LP core wakes the main core after every N readings to advertise for
// BLE_WINDOW_AFTER_WAKE_MS (and move readings to flash). 6 = once an hour.
// 0 = never: BLE only after a D0 button press (lowest power). Readings still
// reach flash about once a day, when the LP staging buffer is nearly full.
#define BLE_WAKE_EVERY_N_READINGS     0
#define BLE_WINDOW_AFTER_WAKE_MS      30000
// Advertise for this long after a button press or power-on.
#define BLE_WINDOW_BUTTON_MS          60000
// Go to sleep once a connected client has made no requests for this long.
#define BLE_MAX_IDLE_MS               30000
// Advertising interval (units of 0.625 ms). 160 = 100 ms.
#define BLE_ADV_INTERVAL              160

// Default advertised name; change it per unit over BLE or USB (`name <text>`).
#define BLE_DEVICE_NAME    "TH-Logger"
// Longest name allowed (it must fit the 31-byte scan response with its 2-byte header).
#define BLE_NAME_MAX_LEN   24

// Records per history page. 9 + 60 * 8 = 489 bytes (< 512 byte ATT limit).
#define HISTORY_PAGE_SIZE  60
// Battery readings per Battery page. 9 + 60 * 6 = 369 bytes. A page scans at
// most BATTERY_SCAN_MAX records, so a client steps over old readings without
// battery values in a bounded number of reads.
#define BATTERY_PAGE_SIZE  60
#define BATTERY_SCAN_MAX   2048

// Any unix time before this is considered "clock not set" (2020-01-01).
#define MIN_VALID_EPOCH    1577836800UL
