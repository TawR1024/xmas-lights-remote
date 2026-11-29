
#include "tcp_server.hpp"

#include <cerrno>
#include <cstring>

#include "esp_log.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"

static const char *TAG = "TcpServer";

TcpServer::TcpServer(WifiManager &wifi, GarlandController &controller,
                     uint16_t port)
    : wifi_(wifi), controller_(controller), port_(port) {}

bool TcpServer::start() {
  if (task_ != nullptr) {
    return false;
  }

  BaseType_t result =
      xTaskCreate(&TcpServer::taskEntry, "tcp_server", 4096, this, 5, &task_);

  return result == pdPASS;
}

void TcpServer::taskEntry(void *arg) {
  auto *self = static_cast<TcpServer *>(arg);

  self->run();

  vTaskDelete(nullptr);
}

void TcpServer::run() {
  while (!stopRequested_.load()) {
    if (!wifi_.waitConnected(pdMS_TO_TICKS(5000))) {
      continue;
    }

    if (stopRequested_.load()) {
      break;
    }

    {
      SocketOwner listener = createListener();
      if (listener.getFD() >= 0) {
        serve(listener.getFD());
      }
    }

    if (!stopRequested_.load()) {
      vTaskDelay(pdMS_TO_TICKS(1000));
    }
  }
}

SocketOwner TcpServer::createListener() {
  SocketOwner listener{socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)};

  if (listener.getFD() < 0) {
    ESP_LOGE(TAG, "socket failed %d", errno);
    return listener;
  }

  int reuse = 1;
  if (setsockopt(listener.getFD(), SOL_SOCKET, SO_REUSEADDR, &reuse,
                 sizeof(reuse)) < 0) {
    ESP_LOGW(TAG, "SO_REUSEADDR failed: %d", errno);
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port_);
  address.sin_addr.s_addr = htonl(INADDR_ANY);

  if (bind(listener.getFD(), reinterpret_cast<sockaddr *>(&address),
           sizeof(address)

               ) > 0) {
    ESP_LOGE(TAG, "bind failed %d", errno);
    return SocketOwner{-1};
  }

  if (listen(listener.getFD(), 2) < 0) {
    ESP_LOGE(TAG, "listener failed: %d", errno);
    return SocketOwner{-1};
  }

  ESP_LOGI(TAG, "Listening on port %u", static_cast<unsigned>(port_));

  return listener;
}

void TcpServer::serve(int listener) {
  while (wifi_.isConnected() && !stopRequested_.load()) {
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(listener, &readSet);
    timeval timeout{};
    timeout.tv_sec = 1;

    int ready = select(listener + 1, &readSet, nullptr, nullptr, &timeout);

    if (stopRequested_.load() || !wifi_.isConnected()) {
      break;
    }

    if (ready == 0) {
      continue;
    }
    if (ready < 0) {
      if (errno == EINTR) {
        continue;
      }
      ESP_LOGE(TAG, "select failed: %d", errno);
      break;
    }

    sockaddr_in peer{};
    socklen_t peerSize = sizeof(peer);

    const int client =
        accept(listener, reinterpret_cast<sockaddr *>(&peer), &peerSize);

    if (client < 0) {
      ESP_LOGI(TAG, "accept failed: %d", errno);
      continue;
    }

    {
      SocketOwner connection{client};

      ESP_LOGI(TAG, "Client connected: %s:%u", inet_ntoa(peer.sin_addr),
               static_cast<unsigned>(ntohs(peer.sin_port)));

      handleClient(connection.getFD());
    } // socket arrea

    ESP_LOGI(TAG, "Client disconected, stack HWM %u",
             static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  }
}

void TcpServer::handleClient(int client) {
  timeval timeout{};
  timeout.tv_sec = 5;

  if (setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) <
          0 ||
      setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) <
          0) {
    ESP_LOGE(TAG, "Socket timeout setup failed");
    return;
  }

  char buffer[BufferSize];
  char command[CommandSize];

  size_t length = 0;
  bool overflow = false;

  if (!sendAll(client, "XMAS LIGHTS READY\n")) {
    return;
  }

  while (wifi_.isConnected()) {
    int received = recv(client, buffer, sizeof(buffer), 0);

    if (stopRequested_.load()) {
      return;
    }

    if (received == 0) {
      return;
    }

    if (received < 0) {
      const int error = errno;
      if (error == EINTR) {
        continue;
      }

      if (error == EAGAIN || error == EWOULDBLOCK) {
        ESP_LOGI(TAG, "Client idle timeout");
        return;
      }

      if (error == ECONNRESET) {
        ESP_LOGI(TAG, "Connection reset by peer");
        return;
      }

      ESP_LOGW(TAG, "recv failed: %d (%s)", error, std::strerror(error));
      return;
    }

    for (int i = 0; i < received; ++i) {
      char ch = buffer[i];

      if (ch == '\n') {
        if (overflow) {
          if (!sendAll(client, "ERROR: invalid command\n")) {
            return;
          }
        } else {
          if (length > 0 &&
              command[length - 1] == '\r') { // for windows bASED clients;
            --length;
          }

          command[length] = '\0';

          if (!sendAll(client, handleCommand(command))) {
            return;
          }
        }

        length = 0;
        overflow = false;

        continue;
      }

      if (overflow) {
        continue;
      }

      if (ch == '\0' || length >= sizeof(command) - 1) {
        overflow = true;
        continue;
      }

      command[length++] = ch;
    }
  }
}

const char *TcpServer::handleCommand(const char *command) {
  ESP_LOGI(TAG, "Command: %s", command);

  if (std::strcmp(command, "PING") == 0) {
    return "PONG\n";
  }

  if (std::strcmp(command, "ON") == 0) {
    GarlandReply reply{};
    if (!controller_.execute(GarlandCommand::TurnOn, reply)) {
      return "ERROR: controller unavailable\n";
    }
    return "ON\n";
  }

  if (std::strcmp(command, "OFF") == 0) {
    GarlandReply reply{};
    if (!controller_.execute(GarlandCommand::TurnOff, reply)) {
      return "ERROR: controller unavailable\n";
    }
    return "OFF\n";
  }

  if (std::strcmp(command, "STATUS") == 0) {
    GarlandReply reply{};
    if (!controller_.execute(GarlandCommand::GetStatus, reply)) {
      return "ERROR: controller unavailable\n";
    }
    return (reply.isOn ? "ON\n" : "OFF\n");
  }

  return "ERROR: unknown command\n";
}

bool TcpServer::sendAll(int client, const char *data) {
  size_t length = std::strlen(data);
  size_t offset = 0;

  while (offset < length) {
    if (stopRequested_.load()) {
      return false;
    }
    int sent = send(client, data + offset, length - offset, 0);

    if (sent < 0 && errno == EINTR) {
      continue;
    }

    if (sent <= 0) {
      ESP_LOGW(TAG, "send failed: %d", errno);
      return false;
    }

    offset += static_cast<size_t>(sent);
  }

  return true;
}
