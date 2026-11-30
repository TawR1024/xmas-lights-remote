#include "garland_controller.hpp"
#include "esp_log.h"

static const char *TAG = "GarlandController";

void GarlandController::run() {
  while (true) {
    GarlandCommand command{};
    if (xQueueReceive(commands_, &command, portMAX_DELAY) != pdPASS) {
      continue;
    }

    switch (command) {
    case GarlandCommand::TurnOn:
      turn_on();
      break;
    case GarlandCommand::TurnOff:
      turn_off();
      break;
    case GarlandCommand::GetStatus:
      break;
    }
    const GarlandReply reply{isOn()};
    xQueueSend(relies_, &reply, portMAX_DELAY);
  }
}

bool GarlandController::execute(GarlandCommand command,
                                GarlandReply &reply) { // runs inside TCP server
  if (xQueueSend(commands_, &command, 0) != pdPASS) {
    return false;
  }

  return xQueueReceive(relies_, &reply, portMAX_DELAY) == pdPASS;
}

bool GarlandController::start() {
  if (commands_ != nullptr || relies_ != nullptr) {
    return false;
  }

  if (!relay_.start()) {
    return false;
  }

  commands_ = xQueueCreate(1, sizeof(GarlandCommand));
  if (commands_ == nullptr) {
    return false;
  }

  relies_ = xQueueCreate(1, sizeof(GarlandReply));
  if (relies_ == nullptr) {
    return false;
  }

  if (xTaskCreate(&GarlandController::taskEntry, "garland", 2048, this, 5,
                  nullptr) == pdPASS) {
    return true;
  }

  vQueueDelete(relies_);
  vQueueDelete(commands_);
  relies_ = nullptr;
  commands_ = nullptr;
  return false;
}

void GarlandController::taskEntry(void *arg) {
  auto *self = static_cast<GarlandController *>(arg);
  self->run();
  vTaskDelete(nullptr);
}

void GarlandController::turn_on() {
  if (!relay_.turn_on()) {
    ESP_LOGE(TAG, "Failed to turn on garland");
    return;
  }

  state_ = true;
  ESP_LOGI(TAG, "Garland turned on");
}

void GarlandController::turn_off() {
  if (!relay_.turn_off()) {
    ESP_LOGE(TAG, "Failed to turn off garland");
    return;
  }
  state_ = false;
  ESP_LOGI(TAG, "Garland turned off");
}

bool GarlandController::isOn() const { return state_; }