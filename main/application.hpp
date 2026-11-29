#pragma once

#include "garland_controller.hpp"
#include "tcp_server.hpp"
#include "wifi_manager.hpp"


class Application {
public:
  Application();
  void init();
  void run();

private:
  WifiManager wifi_;
  GarlandController garland_;
  TcpServer tcpServer_;
};