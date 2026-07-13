#include "relay.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "Relay";

// CHANGE THESE GPIOs based on your wiring
#define RELAY_UP_GPIO      GPIO_NUM_16
#define RELAY_DOWN_GPIO    GPIO_NUM_17

// Most relay modules are active LOW. Change to 0 if your relay is active HIGH.
#define RELAY_ACTIVE_LOW   1

static int relay_on_level(void)  { return RELAY_ACTIVE_LOW ? 0 : 1; }
static int relay_off_level(void) { return RELAY_ACTIVE_LOW ? 1 : 0; }

void relay_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << RELAY_UP_GPIO) | (1ULL << RELAY_DOWN_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    relay_stop();
    ESP_LOGI(TAG, "Relay initialized. UP GPIO=%d, DOWN GPIO=%d", RELAY_UP_GPIO, RELAY_DOWN_GPIO);
}

void relay_stop(void)
{
    gpio_set_level(RELAY_UP_GPIO, relay_off_level());
    gpio_set_level(RELAY_DOWN_GPIO, relay_off_level());
    ESP_LOGI(TAG, "STOP: both relays OFF");
}

void relay_up(void)
{
    gpio_set_level(RELAY_DOWN_GPIO, relay_off_level());
    gpio_set_level(RELAY_UP_GPIO, relay_on_level());
    ESP_LOGI(TAG, "UP: relay UP ON, relay DOWN OFF");
}

void relay_down(void)
{
    gpio_set_level(RELAY_UP_GPIO, relay_off_level());
    gpio_set_level(RELAY_DOWN_GPIO, relay_on_level());
    ESP_LOGI(TAG, "DOWN: relay DOWN ON, relay UP OFF");
}
