#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/gpio.h"

#include "bsp_board.h"
#include "tca9555_driver.h"
#include "mic_speech.h"

#include "welcome.h"
#include "yes.h"
#include "moving_up.h"
#include "moving_down.h"
#include "stopped.h"

#define RELAY_UP      GPIO_NUM_4
#define RELAY_DOWN    GPIO_NUM_5

/* Relay board is LOW-triggered. */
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

static void play_voice(const int16_t *pcm_data,
                       unsigned int pcm_length,
                       const char *voice_name)
{
    esp_err_t result = esp_audio_play(
        pcm_data,
        (int)pcm_length,
        portMAX_DELAY
    );

    if (result == ESP_OK)
    {
        ESP_LOGI(TAG, "%s voice played successfully", voice_name);
    }
    else
    {
        ESP_LOGE(
            TAG,
            "%s voice playback failed: %s",
            voice_name,
            esp_err_to_name(result)
        );
    }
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

            play_voice(
                yes_pcm,
                yes_pcm_len,
                "Yes"
            );

            ESP_LOGI(TAG, "ClimateCraft Voice Activated - Listening");
            break;

        case ESP_SR_EVT_CMD:
            ESP_LOGI(TAG, "Command ID = %d", evt_data.sr_cmd);

            switch (evt_data.sr_cmd)
            {
                case 0:
                    play_voice(
                        moving_up_pcm,
                        moving_up_pcm_len,
                        "Moving up"
                    );

                    relay_up();
                    break;

                case 1:

    play_voice(
        moving_down_pcm,
        moving_down_pcm_len,
        "Moving Down"
    );

    relay_down();
    break;

                case 2:

    play_voice(
        stopped_pcm,
        stopped_pcm_len,
        "Stopped"
    );

    relay_stop();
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

    /* Keep both relays OFF during startup. */
    relay_stop();

    /*
     * Source voice prompts:
     * 16 kHz, mono, 16-bit PCM.
     *
     * The board driver converts this source format to the shared
     * I2S hardware format used by the microphone and speaker codecs.
     */
   ESP_ERROR_CHECK(esp_board_init(16000, 2, 16));

    ESP_ERROR_CHECK(esp_audio_set_play_vol(100));

    tca9555_driver_init();

    /* Allow the ES8311 speaker codec and amplifier to become ready. */
    vTaskDelay(pdMS_TO_TICKS(300));

    ESP_LOGI(TAG, "Playing startup voice...");

    play_voice(
        welcome_pcm,
        welcome_pcm_len,
        "Welcome"
    );

    /* Brief pause before starting microphone processing. */
    vTaskDelay(pdMS_TO_TICKS(300));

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
