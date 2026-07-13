#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "driver/gpio.h"

#include "bsp_board.h"
#include "tca9555_driver.h"
#include "mic_speech.h"
#include "audio_player.h"

#define RELAY_UP      GPIO_NUM_4
#define RELAY_DOWN    GPIO_NUM_5

#define RELAY_ON      0
#define RELAY_OFF     1

static const char *TAG = "VOICE";

static void relay_stop(void)
{
    gpio_set_level(RELAY_UP, RELAY_OFF);
    gpio_set_level(RELAY_DOWN, RELAY_OFF);

    ESP_LOGI(TAG, "STOP - Both relays OFF");
}

static void relay_up(void)
{
    /* Safety interlock: switch Relay 2 OFF before Relay 1 ON. */
    gpio_set_level(RELAY_DOWN, RELAY_OFF);
    gpio_set_level(RELAY_UP, RELAY_ON);

    ESP_LOGI(TAG, "UP - Relay 1 ON");
}

static void relay_down(void)
{
    /* Safety interlock: switch Relay 1 OFF before Relay 2 ON. */
    gpio_set_level(RELAY_UP, RELAY_OFF);
    gpio_set_level(RELAY_DOWN, RELAY_ON);

    ESP_LOGI(TAG, "DOWN - Relay 2 ON");
}

static void Speech_event_callback(esp_sr_rec_event_t event,
                                  esp_sr_evt_data_t evt_data,
                                  void *user_data)
{
    (void)user_data;

    switch (event)
    {
        case ESP_SR_EVT_AWAKEN:
            ESP_LOGI(TAG, "Wake word detected");

            /* Non-blocking: the callback returns immediately. */
            audio_player_play(AUDIO_PROMPT_YES);

            ESP_LOGI(TAG, "ClimateCraft Voice Activated - Listening");
            break;

        case ESP_SR_EVT_CMD:
            ESP_LOGI(TAG, "Command ID = %d", evt_data.sr_cmd);

            switch (evt_data.sr_cmd)
            {
                case 0:
                    /* Start motion immediately; voice plays in audio task. */
                    relay_up();
                    audio_player_play(AUDIO_PROMPT_MOVING_UP);
                    break;

                case 1:
                    relay_down();
                    audio_player_play(AUDIO_PROMPT_MOVING_DOWN);
                    break;

                case 2:
                    /* Safety first: stop motor immediately. */
                    relay_stop();
                    audio_player_play(AUDIO_PROMPT_STOPPED);
                    break;

                default:
                    ESP_LOGW(TAG, "Unknown command ID: %d", evt_data.sr_cmd);
                    relay_stop();
                    break;
            }
            break;

        case ESP_SR_EVT_CMD_TIMEOUT:
            ESP_LOGI(TAG, "Voice session timeout");
            break;

        default:
            break;
    }
}

void app_main(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask =
            (1ULL << RELAY_UP) |
            (1ULL << RELAY_DOWN),

        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    ESP_ERROR_CHECK(gpio_config(&io_conf));

    relay_stop();

    /*
     * Keep this setting because wake-word recognition is working with it.
     * The corrected bsp_board.c converts each mono 16-bit prompt into
     * stereo 32-bit data for the shared I2S hardware.
     */
    ESP_ERROR_CHECK(esp_board_init(16000, 2, 16));
    ESP_ERROR_CHECK(esp_audio_set_play_vol(100));

    tca9555_driver_init();

    ESP_ERROR_CHECK(audio_player_init());

    vTaskDelay(pdMS_TO_TICKS(300));

    ESP_ERROR_CHECK(audio_player_play(AUDIO_PROMPT_WELCOME));

vTaskDelay(pdMS_TO_TICKS(3000));

relay_stop();

Speech_Init();

    ESP_ERROR_CHECK(
        Speech_register_callback(Speech_event_callback)
    );

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "ClimateCraft Voice Controller Ready");
    ESP_LOGI(TAG, "Command ID 0 = Move Up");
    ESP_LOGI(TAG, "Command ID 1 = Move Down");
    ESP_LOGI(TAG, "Command ID 2 = Stop");
    ESP_LOGI(TAG, "========================================");
}
