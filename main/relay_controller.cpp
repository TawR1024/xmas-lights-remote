#include "relay_controller.hpp"
#include "driver/gpio.h"
#include "freeRTOS/FreeRTOS.h"
#include <cerrno>
#include <esp_log.h>

#define RELAY_PIN GPIO_NUM_0

static const char *TAG = "RELAY";

bool checkGPIO(esp_err_t result, const char *operation) {
  if (result == ESP_OK) {
    return true;
  }

  ESP_LOGE(TAG, "%s failed: %s", operation, esp_err_to_name(result));
  return false;
}

bool RelayController::start() {
  if (!turn_off()) { // set initial OFF level (HIGH);
    return false;
  }

  gpio_config_t config{};
  config.pin_bit_mask = 1ULL << RELAY_PIN;
  config.mode = GPIO_MODE_OUTPUT;
  config.pull_up_en = GPIO_PULLUP_ENABLE;
  config.pull_down_en = GPIO_PULLDOWN_DISABLE;
  config.intr_type = GPIO_INTR_DISABLE;

  return (checkGPIO(gpio_config(&config), "cofigure relay GPIO"));
}

// Relay active-low mode

bool RelayController::turn_on() {
  return checkGPIO(gpio_set_level(RELAY_PIN, 0), "relay  on");
}

bool RelayController::turn_off() {
  return checkGPIO(gpio_set_level(RELAY_PIN, 1), "relay  off");
}