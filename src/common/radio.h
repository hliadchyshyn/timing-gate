#pragma once
#include <Arduino.h>
#include <esp_wifi_types.h>

#include <cstring>

// ESP-NOW messages between the gates.
//
//   Beacon     finish -> everyone, 4 times a second
//   Reply      start -> finish, to each beacon: gives the clocks' difference
//   Crossing   start -> finish, repeated until there is a Receipt
//   Receipt    finish -> start
//   TestStart  finish -> start: the phone's test button
//
// Every message carries its own gate's times; only the finish gate converts.
namespace radio {

constexpr uint8_t kChannel = 1;
constexpr uint32_t kBeaconEveryMs = 250;
constexpr uint64_t kSilenceUs = 1500000;  // no word for this long: out of reach

struct __attribute__((packed)) Header {
  uint32_t project = 0x45544147;  // "GATE"
  uint8_t version = 1;            // raise when any message changes
  uint8_t type;
  explicit Header(uint8_t t) : type(t) {}
};

struct __attribute__((packed)) Beacon : Header {
  static constexpr uint8_t kType = 1;
  uint64_t sentAt = 0;
  bool ready = false;
  bool inverted = false;
  Beacon() : Header(kType) {}
};

struct __attribute__((packed)) Reply : Header {
  static constexpr uint8_t kType = 2;
  uint64_t beaconSentAt = 0;
  uint64_t receivedAt = 0;
  uint64_t blockedSince = 0;  // 0 = the beam is clear
  bool stuck = false;
  uint16_t batteryMv = 0;
  Reply() : Header(kType) {}
};

struct __attribute__((packed)) Crossing : Header {
  static constexpr uint8_t kType = 3;
  uint32_t id = 0;
  uint64_t at = 0;
  Crossing() : Header(kType) {}
};

struct __attribute__((packed)) Receipt : Header {
  static constexpr uint8_t kType = 4;
  uint32_t id = 0;
  Receipt() : Header(kType) {}
};

struct __attribute__((packed)) TestStart : Header {
  static constexpr uint8_t kType = 5;
  TestStart() : Header(kType) {}
};

struct Address {
  uint8_t bytes[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};  // everyone
  bool operator==(const Address& o) const { return memcmp(bytes, o.bytes, sizeof bytes) == 0; }
};

struct Received {
  uint64_t at;  // when it arrived, stamped in the radio's callback
  Address from;
  uint8_t size;
  uint8_t data[48];

  // Fills out and returns true if this is a message of type M.
  template <class M>
  bool get(M& out) const {
    static_assert(sizeof(M) <= sizeof(data));
    const M blank;
    if (size != sizeof(M) || memcmp(data, &blank, sizeof(Header)) != 0) return false;
    memcpy(&out, data, sizeof(M));
    return true;
  }
};

// Wi-Fi must already be on, using the given interface.
bool begin(wifi_interface_t interface);
bool receive(Received& out);  // false if nothing has arrived
void send(const Address& to, const void* data, size_t size);

template <class M>
void send(const Address& to, const M& message) {
  send(to, &message, sizeof(M));
}

}  // namespace radio
