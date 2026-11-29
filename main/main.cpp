#include "application.hpp"
#include "esp_log.h"

extern "C" void app_main() {
  ESP_LOGI("MAIN", "1. Enter app_main");

  Application app;

  ESP_LOGI("MAIN", "2. Application constructed");

  app.init();

  ESP_LOGI("MAIN", "3. Application initialized");
  ESP_LOGI("MAIN", "Application size: %u bytes",
           static_cast<unsigned>(sizeof(Application)));

  app.run();
}