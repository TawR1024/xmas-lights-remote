#pragma once
#include "esp_event.h"
#include "relay_controller.hpp"

enum class GarlandCommand {
  TurnOn,
  TurnOff,
  GetStatus,
};

struct GarlandReply {
  bool isOn;
};

class GarlandController final {
public:
  bool start();
  bool execute(GarlandCommand command, GarlandReply &reply);

private:
  static void taskEntry(void *arg);
  void run();
  void turn_on();
  void turn_off();
  bool isOn() const;

  RelayController relay_;

  QueueHandle_t commands_ = nullptr;
  QueueHandle_t relies_ = nullptr;
  bool state_ = false;
};
