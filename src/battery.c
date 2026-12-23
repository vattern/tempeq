#include "battery.h"

#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

#include "config.h"

static const char *TAG = "battery";

#define SAMPLES 8

void battery_park_pin(void) {
  // GPIO6 is an LP IO: configured through the LP IO mux it keeps this state in deep sleep.
  rtc_gpio_init(PIN_BAT_SENSE);
  rtc_gpio_set_direction(PIN_BAT_SENSE, RTC_GPIO_MODE_DISABLED);
  rtc_gpio_pullup_dis(PIN_BAT_SENSE);
  rtc_gpio_pulldown_dis(PIN_BAT_SENSE);
}

uint16_t battery_read_mv(void) {
  uint16_t result = TH_BAT_NONE;
  adc_unit_t unit;
  adc_channel_t channel;
  if (adc_oneshot_io_to_channel(PIN_BAT_SENSE, &unit, &channel) != ESP_OK) {
    ESP_LOGE(TAG, "GPIO%d has no ADC channel", PIN_BAT_SENSE);
    return result;
  }

  rtc_gpio_deinit(PIN_BAT_SENSE);  // back to the digital IO mux for the ADC driver

  adc_oneshot_unit_handle_t adc = NULL;
  adc_cali_handle_t cali = NULL;
  adc_oneshot_unit_init_cfg_t unit_cfg = {.unit_id = unit, .ulp_mode = ADC_ULP_MODE_DISABLE};
  // 12 dB: the divided voltage is up to 2.1 V (4.2 V battery).
  adc_oneshot_chan_cfg_t chan_cfg = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};
  adc_cali_curve_fitting_config_t cali_cfg = {
      .unit_id = unit, .chan = channel, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};

  if (adc_oneshot_new_unit(&unit_cfg, &adc) != ESP_OK ||
      adc_oneshot_config_channel(adc, channel, &chan_cfg) != ESP_OK ||
      adc_cali_create_scheme_curve_fitting(&cali_cfg, &cali) != ESP_OK) {
    ESP_LOGE(TAG, "ADC setup failed");
    goto done;
  }

  // The ADC's config_channel set the pad to analog with no pulls; make sure.
  gpio_pullup_dis(PIN_BAT_SENSE);
  gpio_pulldown_dis(PIN_BAT_SENSE);

  int sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    int raw;
    if (adc_oneshot_read(adc, channel, &raw) != ESP_OK) goto done;
    sum += raw;
  }
  int mv;
  if (adc_cali_raw_to_voltage(cali, sum / SAMPLES, &mv) != ESP_OK) goto done;
  mv = mv * BAT_DIVIDER_NUM / BAT_DIVIDER_DEN;
  if (mv >= 0 && mv < TH_BAT_PENDING) result = (uint16_t)mv;
  ESP_LOGI(TAG, "Battery %d mV", mv);

done:
  if (cali) adc_cali_delete_scheme_curve_fitting(cali);
  if (adc) adc_oneshot_del_unit(adc);
  battery_park_pin();
  return result;
}
