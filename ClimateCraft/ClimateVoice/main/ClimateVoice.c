#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define RELAY1 GPIO_NUM_4
#define RELAY2 GPIO_NUM_5

static const char *TAG = "RelayTest";

void app_main(void)
{
    gpio_reset_pin(RELAY1);
    gpio_reset_pin(RELAY2);

    gpio_set_direction(RELAY1, GPIO_MODE_OUTPUT);
    gpio_set_direction(RELAY2, GPIO_MODE_OUTPUT);

    // OFF initially (most relay boards are active LOW)
    gpio_set_level(RELAY1, 1);
    gpio_set_level(RELAY2, 1);

    ESP_LOGI(TAG, "Relay Test Started");

    while (1)
    {
        ESP_LOGI(TAG, "Relay 1 ON");
        gpio_set_level(RELAY1, 0);
        vTaskDelay(pdMS_TO_TICKS(2000));

        ESP_LOGI(TAG, "Relay 1 OFF");
        gpio_set_level(RELAY1, 1);
        vTaskDelay(pdMS_TO_TICKS(1000));

        ESP_LOGI(TAG, "Relay 2 ON");
        gpio_set_level(RELAY2, 0);
        vTaskDelay(pdMS_TO_TICKS(2000));

        ESP_LOGI(TAG, "Relay 2 OFF");
        gpio_set_level(RELAY2, 1);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    }