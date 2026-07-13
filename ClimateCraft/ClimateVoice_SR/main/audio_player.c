#include "audio_player.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "esp_log.h"

#include "bsp_board.h"
#include "welcome.h"
#include "yes.h"
#include "moving_up.h"
#include "moving_down.h"
#include "stopped.h"

#define AUDIO_QUEUE_LENGTH     8
#define AUDIO_TASK_STACK_SIZE  6144
#define AUDIO_TASK_PRIORITY    4

static const char *TAG = "AUDIO_PLAYER";
static QueueHandle_t s_audio_queue = NULL;

static void play_prompt(audio_prompt_t prompt)
{
    const int16_t *pcm_data = NULL;
    unsigned int pcm_length = 0;
    const char *prompt_name = "Unknown";

    switch (prompt)
    {
        case AUDIO_PROMPT_WELCOME:
            pcm_data = welcome_pcm;
            pcm_length = welcome_pcm_len;
            prompt_name = "Welcome";
            break;

        case AUDIO_PROMPT_YES:
            pcm_data = yes_pcm;
            pcm_length = yes_pcm_len;
            prompt_name = "Yes";
            break;

        case AUDIO_PROMPT_MOVING_UP:
            pcm_data = moving_up_pcm;
            pcm_length = moving_up_pcm_len;
            prompt_name = "Moving up";
            break;

        case AUDIO_PROMPT_MOVING_DOWN:
            pcm_data = moving_down_pcm;
            pcm_length = moving_down_pcm_len;
            prompt_name = "Moving down";
            break;

        case AUDIO_PROMPT_STOPPED:
            pcm_data = stopped_pcm;
            pcm_length = stopped_pcm_len;
            prompt_name = "Stopped";
            break;

        default:
            ESP_LOGW(TAG, "Unknown prompt ID: %d", (int)prompt);
            return;
    }

    ESP_LOGI(TAG, "Playing: %s", prompt_name);

    esp_err_t result = esp_audio_play(
        pcm_data,
        (int)pcm_length,
        portMAX_DELAY
    );

    if (result == ESP_OK)
    {
        ESP_LOGI(TAG, "Finished: %s", prompt_name);
    }
    else
    {
        ESP_LOGE(
            TAG,
            "Playback failed for %s: %s",
            prompt_name,
            esp_err_to_name(result)
        );
    }
}

static void audio_player_task(void *argument)
{
    (void)argument;

    audio_prompt_t prompt;

    while (true)
    {
        if (xQueueReceive(s_audio_queue, &prompt, portMAX_DELAY) == pdTRUE)
        {
            play_prompt(prompt);
        }
    }
}

esp_err_t audio_player_init(void)
{
    if (s_audio_queue != NULL)
    {
        return ESP_OK;
    }

    s_audio_queue = xQueueCreate(
        AUDIO_QUEUE_LENGTH,
        sizeof(audio_prompt_t)
    );

    if (s_audio_queue == NULL)
    {
        ESP_LOGE(TAG, "Failed to create audio queue");
        return ESP_ERR_NO_MEM;
    }

    BaseType_t task_result = xTaskCreatePinnedToCore(
        audio_player_task,
        "audio_player",
        AUDIO_TASK_STACK_SIZE,
        NULL,
        AUDIO_TASK_PRIORITY,
        NULL,
        0
    );

    if (task_result != pdPASS)
    {
        vQueueDelete(s_audio_queue);
        s_audio_queue = NULL;

        ESP_LOGE(TAG, "Failed to create audio task");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Audio playback task ready");
    return ESP_OK;
}

esp_err_t audio_player_play(audio_prompt_t prompt)
{
    if (s_audio_queue == NULL)
    {
        ESP_LOGE(TAG, "Audio player is not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    if (xQueueSend(s_audio_queue, &prompt, 0) != pdTRUE)
    {
        ESP_LOGW(TAG, "Audio queue is full; prompt dropped");
        return ESP_ERR_TIMEOUT;
    }

    return ESP_OK;
}
