#pragma once

#include "application.hpp"

#include "esp_log.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "wifi_credentials.local.hpp"

static const char *TAG = "Application";

Application::Application() : tcpServer_(wifi_, garland_, 8080) {}

void Application::init() {
  ESP_ERROR_CHECK(nvs_flash_init());

  wifi_.init(wifi_credentials::ssid, wifi_credentials::password);
  wifi_.start();

  if (!garland_.start()) {
    ESP_LOGE(TAG, "Failed to start garland controller");
    ESP_ERROR_CHECK(ESP_FAIL);
  }

  if (!tcpServer_.start()) {
    ESP_LOGE(TAG, "Failed to start TCP server");
    ESP_ERROR_CHECK(ESP_FAIL);
  }
}

void Application::run() {
  ESP_LOGI(TAG, "Task: %u", static_cast<unsigned>(uxTaskGetNumberOfTasks()));

  while (true) {
    ESP_LOGI(TAG, "Network: %s, heap: %u, stack HWM: %u",
             wifi_.isConnected() ? "UP" : "DOWN",
             static_cast<unsigned>(esp_get_free_heap_size()),
             static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));

    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}