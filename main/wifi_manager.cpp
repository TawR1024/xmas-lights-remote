#include "wifi_manager.hpp"

#include "esp_log.h"
#include "lwip/inet.h"
#include "tcpip_adapter.h"
#include <cstring>

static const char *TAG = "WifiManager";

void WifiManager::init(const char *ssid, const char *password) {
  events_ = xEventGroupCreate();
  configASSERT(events_ != nullptr);

  ESP_LOGI(TAG, "EventGroup initialized: bits: 0x%08x, mask=0x%08x",
           static_cast<unsigned>(xEventGroupGetBits(events_)),
           static_cast<unsigned>(ConnectedBit));

  tcpip_adapter_init();

  ESP_ERROR_CHECK(esp_event_loop_create_default());

  wifi_init_config_t initConfig = WIFI_INIT_CONFIG_DEFAULT();

  ESP_ERROR_CHECK(esp_wifi_init(&initConfig));

  ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                             &WifiManager::eventHandler, this));

  ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                             &WifiManager::eventHandler, this));

  wifi_config_t config{};

  configASSERT(std::strlen(ssid) <= sizeof(config.sta.ssid));

  configASSERT(std::strlen(password) <= sizeof(config.sta.password));

  std::memcpy(config.sta.ssid, ssid, std::strlen(ssid));
  std::memcpy(config.sta.password, password, std::strlen(password));

  config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
  ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));

  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

  ESP_ERROR_CHECK(esp_wifi_set_config(ESP_IF_WIFI_STA, &config));

  ESP_LOGI(TAG, "WIFI initialized");
}

void WifiManager::start() { ESP_ERROR_CHECK(esp_wifi_start()); }

bool WifiManager::isConnected() const {
  EventBits_t bits = xEventGroupGetBits(events_);
  return (bits & ConnectedBit) != 0;
}

bool WifiManager::waitConnected(TickType_t timeout) const {
  EventBits_t bits =
      xEventGroupWaitBits(events_, ConnectedBit, pdFALSE, pdTRUE, timeout);

  return (bits & ConnectedBit) != 0;
}

void WifiManager::eventHandler(void *arg, esp_event_base_t eventBase,
                               int32_t eventID, void *eventData) {
  auto *self = static_cast<WifiManager *>(arg);

  if (eventBase == WIFI_EVENT) {
    switch (eventID) {
    case WIFI_EVENT_STA_START:
      ESP_LOGI(TAG, "Connection...");
      esp_wifi_connect();
      break;
    case WIFI_EVENT_STA_CONNECTED:
      ESP_LOGI(TAG, "Associated with AP");
      break;
    case WIFI_EVENT_STA_DISCONNECTED:
      xEventGroupClearBits(self->events_, ConnectedBit);
      ESP_LOGW(TAG, "Disconected. Reconnecting...");
      esp_wifi_connect();
      break;
    default:
      break;
    }
  }

  if (eventBase == IP_EVENT && eventID == IP_EVENT_STA_GOT_IP) {
    auto *event = static_cast<ip_event_got_ip_t *>(eventData);
    ESP_LOGI(TAG, "IP adress: %s", ipaddr_ntoa(&event->ip_info.ip));
    xEventGroupSetBits(self->events_, ConnectedBit);
  }
}
