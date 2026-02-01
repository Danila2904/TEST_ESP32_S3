#include <stdio.h>
#include <stdlib.h>
#include "adc_bsp.h"
#include "esp_log.h"
#include "driver/adc.h"
#include "esp_adc_cal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define ADC_Calibrate

#define ADC1_CHANNEL ADC1_CHANNEL_3  // GPIO3 для ESP32-S3
#define ADC_WIDTH ADC_WIDTH_BIT_12
#define ADC_ATTEN ADC_ATTEN_DB_12    // 0-3.3V

#ifdef ADC_Calibrate
static esp_adc_cal_characteristics_t *adc_chars;
#endif

void adc_bsp_init(void)
{
  // Настройка ширины ADC (12 бит = 0-4095)
  adc1_config_width(ADC_WIDTH);
  
  // Настройка канала и затухания (12dB = 0-3.3V)
  adc1_config_channel_atten(ADC1_CHANNEL, ADC_ATTEN);

#ifdef ADC_Calibrate
  // Характеристики калибровки
  adc_chars = (esp_adc_cal_characteristics_t*)calloc(1, sizeof(esp_adc_cal_characteristics_t));
  esp_adc_cal_value_t val_type = esp_adc_cal_characterize(
    ADC_UNIT_1, 
    ADC_ATTEN, 
    ADC_WIDTH, 
    1100,  // Vref по умолчанию
    adc_chars
  );
  
  if (val_type == ESP_ADC_CAL_VAL_EFUSE_TP) {
    ESP_LOGI("ADC", "Characterized using Two Point Value");
  } else if (val_type == ESP_ADC_CAL_VAL_EFUSE_VREF) {
    ESP_LOGI("ADC", "Characterized using eFuse Vref");
  } else {
    ESP_LOGI("ADC", "Characterized using Default Vref");
  }
#endif
}

void adc_get_value(float *value, int *data)
{
  int adc_raw = adc1_get_raw(ADC1_CHANNEL);
  
  if (adc_raw >= 0) {
    *data = adc_raw;
    
#ifdef ADC_Calibrate
    // Калиброванное напряжение в милливольтах
    uint32_t voltage = esp_adc_cal_raw_to_voltage(adc_raw, adc_chars);
    // Преобразование в вольты с учетом делителя (умножение на 3)
    *value = 0.001 * voltage * 3;
#else
    // Простое преобразование без калибровки
    *value = ((float)adc_raw * 3.3 / 4096.0) * 3;
#endif
  } else {
    *value = 0;
    *data = 0;
  }
}

/*demo*/
void adc_example(void* parmeter)
{
  adc_bsp_init();
  int adcdata = 0;
  float _vol = 0;
  for(;;)
  {
    adc_get_value(&_vol, &adcdata);
    printf("adc value:%d,system voltage:%f\n", adcdata, _vol);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
