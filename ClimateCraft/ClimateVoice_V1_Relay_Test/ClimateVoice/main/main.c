#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "relay.h"

static const char *TAG = "ClimateVoice";

static void trim_upper(char *s)
{
    size_t len = strlen(s);
    while (len && (s[len - 1] == '\n' || s[len - 1] == '\r' || s[len - 1] == ' ')) {
        s[--len] = 0;
    }
    for (size_t i = 0; s[i]; i++) s[i] = (char)toupper((unsigned char)s[i]);
}

void app_main(void)
{
    ESP_LOGI(TAG, "ClimateCraft Voice Controller V1 started");
    ESP_LOGI(TAG, "Type UP / DOWN / STOP in serial monitor to test relay logic");

    relay_init();

    char line[32];
    while (1) {
        printf("\nCommand> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) != NULL) {
            trim_upper(line);

            if (strcmp(line, "UP") == 0) {
                relay_up();
            } else if (strcmp(line, "DOWN") == 0) {
                relay_down();
            } else if (strcmp(line, "STOP") == 0) {
                relay_stop();
            } else if (strlen(line) > 0) {
                ESP_LOGW(TAG, "Unknown command: %s. Use UP, DOWN, STOP", line);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
