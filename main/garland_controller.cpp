#include "garland_controller.hpp"
#include "esp_log.h"

static const char *TAG = "GarlandController";

void GarlandController::turn_on() {
  state_ = true;
  ESP_LOGI(TAG, "Garland turned on");
}

void GarlandController::turn_off() {
  state_ = false;
  ESP_LOGI(TAG, "Garland turned off");
}

bool GarlandController::isOn() const { return state_; }