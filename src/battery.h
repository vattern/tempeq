#pragma once
#include <stdint.h>

// Battery voltage through the 10M/10M divider on PIN_BAT_SENSE (see config.h).

// Leave the sense pin floating: no pull-up/down, input and output off. The
// divider is 5 MOhm, so even the chip's weak pulls would wreck the reading.
// Call early on every wake; the setting holds through deep sleep.
void battery_park_pin(void);

// Measure the battery. Returns millivolts, or TH_BAT_NONE if the ADC failed.
// Takes a few milliseconds; leaves the pin parked.
uint16_t battery_read_mv(void);
