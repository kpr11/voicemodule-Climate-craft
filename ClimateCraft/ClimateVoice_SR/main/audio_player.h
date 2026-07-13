#pragma once

#include "esp_err.h"

typedef enum
{
    AUDIO_PROMPT_WELCOME = 0,
    AUDIO_PROMPT_YES,
    AUDIO_PROMPT_MOVING_UP,
    AUDIO_PROMPT_MOVING_DOWN,
    AUDIO_PROMPT_STOPPED
} audio_prompt_t;

/* Create the queue and start the dedicated playback task. */
esp_err_t audio_player_init(void);

/* Queue one prompt for non-blocking playback. */
esp_err_t audio_player_play(audio_prompt_t prompt);
