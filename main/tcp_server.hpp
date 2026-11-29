#pragma once

#include <cstddef>
#include <cstdint>


#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "garland_controller.hpp"
#include "wifi_manager.hpp"


class TcpServer final {
public:
  TcpServer(WifiManager &wifi, GarlandController &controller, uint16_t port);
  TcpServer(const TcpServer &) = delete;
  TcpServer &operator=(const TcpServer &) = delete;

  bool start();

private:
  static constexpr size_t BufferSize = 128;
  static constexpr size_t CommandSize = 32;

  WifiManager &wifi_;
  GarlandController &controller_;

  uint16_t port_;

  TaskHandle_t task_ = nullptr;

  static void taskEntry(void *arg);
  void run();

  int createListener();
  void serve(int listener);
  void handleClient(int client);
  const char *handleCommand(const char *command);
  bool sendAll(int client, const char *data);
};