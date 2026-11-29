#pragma once

#include <esp_event.h>
#include <esp_wifi.h>

#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>

class WifiManager final {
public:
  WifiManager() = default;
  WifiManager(const WifiManager &) = delete;
  WifiManager &operator=(const WifiManager &) = delete;

  void init(const char *ssid, const char *password);
  void start();
  bool isConnected() const;
  bool waitConnected(TickType_t timeout) const;

private:
  static constexpr EventBits_t ConnectedBit = BIT0;

  EventGroupHandle_t events_ = nullptr;

  static void eventHandler(void *arg, esp_event_base_t eventBase,
                           int32_t eventID, void *eventData);
};