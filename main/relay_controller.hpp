#pragma once

class RelayController {
public:
  bool start();
  bool turn_on();
  bool turn_off();

  RelayController() = default;
  RelayController(const RelayController &) = delete;
  RelayController &operator=(const RelayController &) = delete;
};