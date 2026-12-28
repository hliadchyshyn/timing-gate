#include "radio.h"

#include <esp_now.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <freertos/queue.h>

namespace radio {
namespace {

QueueHandle_t inbox;
wifi_interface_t interface;

void onArrival(const esp_now_recv_info_t* info, const uint8_t* data, int size) {
  Received message;
  message.at = esp_timer_get_time();  // first of all: the clock sync depends on it
  if (size < int(sizeof(Header)) || size > int(sizeof message.data)) return;
  memcpy(message.from.bytes, info->src_addr, sizeof message.from.bytes);
  memcpy(message.data, data, size);
  message.size = size;
  xQueueSend(inbox, &message, 0);  // full: lost, like any radio message can be
}

}  // namespace

bool begin(wifi_interface_t used) {
  interface = used;
  inbox = xQueueCreate(16, sizeof(Received));
  esp_wifi_set_ps(WIFI_PS_NONE);  // sleeping would delay messages and spoil the clock sync
  return inbox && esp_now_init() == ESP_OK && esp_now_register_recv_cb(onArrival) == ESP_OK;
}

bool receive(Received& out) { return xQueueReceive(inbox, &out, 0) == pdTRUE; }

void send(const Address& to, const void* data, size_t size) {
  if (!esp_now_is_peer_exist(to.bytes)) {
    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, to.bytes, sizeof to.bytes);
    peer.ifidx = interface;
    esp_now_add_peer(&peer);
  }
  esp_now_send(to.bytes, static_cast<const uint8_t*>(data), size);
}

}  // namespace radio
