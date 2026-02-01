#include <Arduino.h>
#include "i2c_bsp.h"
#include "qmi8658c.h"
#include "adc_bsp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

// Глобальные переменные для данных с защитой мьютексом
static SemaphoreHandle_t data_mutex = NULL;
static float acc_data[3] = {0, 0, 0};
static float temp_data = 0;
static float battery_voltage = 0;

// Задача для опроса IMU (100Hz = каждые 10ms)
void imu_task(void* parameter)
{
  float acc[3];
  float gyro[3];
  float temp;
  
  for(;;) {
    // Чтение данных с датчика
    qmi8658_read_xyz(acc, gyro);
    temp = qmi8658_readTemp();
    
    // Сохранение данных в глобальные переменные с защитой мьютексом
    if (xSemaphoreTake(data_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
      acc_data[0] = acc[0];
      acc_data[1] = acc[1];
      acc_data[2] = acc[2];
      temp_data = temp;
      xSemaphoreGive(data_mutex);
    }
    
    // Вывод данных акселерометра (м/с²)
    Serial.print("Accel: ");
    Serial.print(acc[0], 3);
    Serial.print(", ");
    Serial.print(acc[1], 3);
    Serial.print(", ");
    Serial.print(acc[2], 3);
    
    Serial.print(" | Gyro: ");
    // Вывод данных гироскопа (рад/с)
    Serial.print(gyro[0], 3);
    Serial.print(", ");
    Serial.print(gyro[1], 3);
    Serial.print(", ");
    Serial.print(gyro[2], 3);
    
    Serial.print(" | Temp: ");
    Serial.println(temp, 2);
    
    // Задержка 10ms для 100Hz
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// Задача для опроса ADC (1Hz = каждые 1000ms)
void adc_task(void* parameter)
{
  float batteryVoltage = 0;
  int adcRaw = 0;
  
  for(;;) {
    adc_get_value(&batteryVoltage, &adcRaw);
    
    // Сохранение данных в глобальные переменные с защитой мьютексом
    if (xSemaphoreTake(data_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
      battery_voltage = batteryVoltage;
      xSemaphoreGive(data_mutex);
    }
    
    Serial.print("Battery: ");
    Serial.print(batteryVoltage, 2);
    Serial.print("V (ADC: ");
    Serial.print(adcRaw);
    Serial.println(")");
    
    // Задержка 1000ms для 1Hz
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  
  Serial.println("=== ESP32-S3 AMOLED 1.64 - System Init ===");
  
  // Создание мьютекса для защиты данных
  data_mutex = xSemaphoreCreateMutex();
  if (data_mutex == NULL) {
    Serial.println("Failed to create data mutex!");
    while(1) {
      delay(1000);
    }
  }
  
  // Инициализация I2C (для IMU)
  I2C_master_Init();
  delay(100);
  
  // Инициализация QMI8658
  if (qmi8658_init()) {
    Serial.println("QMI8658 initialized successfully");
  } else {
    Serial.println("QMI8658 initialization failed!");
    while(1) {
      delay(1000);
    }
  }
  
  // Инициализация ADC для мониторинга АКБ
  adc_bsp_init();
  Serial.println("ADC initialized");
  
  // Создание FreeRTOS задач
  // Задача IMU: приоритет 2, стек 3000 байт
  xTaskCreate(imu_task, "imu_task", 3000, NULL, 2, NULL);
  
  // Задача ADC: приоритет 1, стек 2000 байт (ниже приоритет, т.к. реже опрашивается)
  xTaskCreate(adc_task, "adc_task", 2000, NULL, 1, NULL);
  
  Serial.println("FreeRTOS tasks created");
  Serial.println("=== System Ready ===");
}

void loop() {
  // В FreeRTOS loop() может быть пустым или использоваться для низкоприоритетных задач
  // Все основные задачи выполняются в отдельных FreeRTOS задачах
  vTaskDelay(pdMS_TO_TICKS(1000));
}
