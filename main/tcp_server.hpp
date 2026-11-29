#pragma once

#include <cstddef>
#include <cstdint>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "garland_controller.hpp"
#include "wifi_manager.hpp"
#include <atomic>
#include <unistd.h>


class SocketOwner final {
public:
  explicit SocketOwner(int fd) noexcept : fd_(fd) {}

  ~SocketOwner() noexcept {
    if (fd_ >= 0) {
      ::close(fd_);
    }
  }

  SocketOwner(const SocketOwner &) = delete;
  SocketOwner &operator=(const SocketOwner &) = delete;
  SocketOwner(SocketOwner &&other) noexcept : fd_(other.fd_) { other.fd_ = -1; }

  int getFD() const noexcept { return fd_; }

private:
  int fd_;
};

class TcpServer final {
public:
  TcpServer(WifiManager &wifi, GarlandController &controller, uint16_t port);
  TcpServer(const TcpServer &) = delete;
  TcpServer &operator=(const TcpServer &) = delete;

  void requestStop() noexcept;

  bool start();

private:
  std::atomic<bool> stopRequested_{false};
  static constexpr size_t BufferSize = 128;
  static constexpr size_t CommandSize = 32;

  WifiManager &wifi_;
  GarlandController &controller_;

  uint16_t port_;

  TaskHandle_t task_ = nullptr;

  static void taskEntry(void *arg);
  void run();

  SocketOwner createListener();
  void serve(int listener);
  void handleClient(int client);
  const char *handleCommand(const char *command);
  bool sendAll(int client, const char *data);
};
