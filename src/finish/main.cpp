// FINISH GATE. Joins the board's hardware to FinishGate (lib/core), which
// makes the decisions.
#include <LittleFS.h>
#include <WiFi.h>
#include <esp_timer.h>

#include <optional>

#include "buzzer.h"
#include "clock_offset.h"
#include "finish_gate.h"
#include "flash_files.h"
#include "inputs.h"
#include "led.h"
#include "panel.h"
#include "pins.h"
#include "radio.h"
#include "web.h"

static BeamInput beam;
static Button button;
static Buzzer buzzer;
static Panel panel;
static ClockOffset startClock;

static std::optional<radio::Address> startGate;
static uint64_t replyAt = 0;
static radio::Reply lastReply;
static std::optional<uint32_t> lastCrossing;

static bool startOnline(uint64_t now) { return startGate && now < replyAt + radio::kSilenceUs && startClock.at(now); }

class Board : public FinishGate::Outputs {
  void sendToPhones(const std::string& json) override { web::sendToAll(json); }
  void showTime(uint32_t ms) override { panel.show(ms); }
  void play(Sound sound) override {
    if (sound == Sound::Finish) buzzer.beep(1, 350);
    else buzzer.beep(3, 150);
  }
  void apply(const Config& config) override {
    beam.setInverted(config.invert);
    panel.setBrightness(config.brightness);
  }
  bool requestTestStart() override {
    if (!startOnline(esp_timer_get_time())) return false;
    radio::send(*startGate, radio::TestStart());
    return true;
  }
};

static FlashFiles files;
static Board board;
static FinishGate gate(files, board);

static void handle(const radio::Received& message) {
  radio::Reply reply;
  radio::Crossing crossing;
  if (message.get(reply)) {
    if (!startGate || !(*startGate == message.from)) {
      startGate = message.from;
      startClock.clear();
      Serial.println("Start gate found");
    }
    startClock.add(reply.beaconSentAt, reply.receivedAt, message.at);
    lastReply = reply;
    replyAt = message.at;
  } else if (message.get(crossing)) {
    const uint64_t now = esp_timer_get_time();
    const auto clock = startClock.at(now);
    if (!clock) return;  // no receipt, so it comes again once the clocks agree
    const uint32_t id = crossing.id;  // a packed field can't be referred to directly
    radio::Receipt receipt;
    receipt.id = id;
    radio::send(message.from, receipt);
    if (lastCrossing == id) return;  // the receipt was lost
    lastCrossing = id;
    const uint64_t at = crossing.at - clock->offsetUs;
    Serial.printf("Start crossed at %llu us, +-%lu us\n", at, (unsigned long)clock->errorUs);
    gate.startCrossed(at, now);
  }
}

static void sendBeacon() {
  static uint32_t sentAt = 0;
  if (millis() - sentAt < radio::kBeaconEveryMs) return;
  sentAt = millis();
  radio::Beacon beacon;
  beacon.ready = gate.ready();
  beacon.inverted = gate.config().invert;
  beacon.sentAt = esp_timer_get_time();
  radio::send(radio::Address(), beacon);
}

static void reportHealth(const BeamFilter& filter, uint64_t now) {
  GateHealth start, finish;
  const auto clock = startClock.at(now);
  start.online = startOnline(now);
  if (start.online) {
    start.blocked = lastReply.blockedSince != 0;
    start.stuck = lastReply.stuck;
    start.blockedSince = start.blocked ? lastReply.blockedSince - clock->offsetUs : 0;
    start.clockErrorUs = clock->errorUs;
    start.batteryMv = lastReply.batteryMv;
  }
  finish.online = true;
  finish.blocked = filter.blocked();
  finish.stuck = filter.stuck(now);
  finish.batteryMv = batteryMv();
  gate.setHealth(start, finish, now);
  showLight(!start.online ? Light::Searching : finish.blocked ? Light::Blocked : gate.ready() ? Light::Ready : Light::Waiting);
}

void setup() {
  Serial.begin(115200);
  buzzer.begin();
  panel.begin();
  beam.begin(pins::kBeam);
  button.begin(pins::kBootButton);
  if (!LittleFS.begin(true)) Serial.println("No file system: runs won't be saved");
  gate.begin();

  const Config& config = gate.config();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(config.ssid.c_str(), config.password.c_str(), radio::kChannel);
  if (!radio::begin(WIFI_IF_AP)) Serial.println("Radio failed to start");
  web::begin();
  Serial.printf("Finish gate: Wi-Fi \"%s\", http://%s\n", config.ssid.c_str(), WiFi.softAPIP().toString().c_str());
}

void loop() {
  BeamFilter& filter = beam.update();
  sendBeacon();
  radio::Received message;
  while (radio::receive(message)) handle(message);
  web::receive([](const std::string& text) { gate.fromPhone(text, esp_timer_get_time()); });

  const uint64_t now = esp_timer_get_time();
  if (const auto at = filter.crossing(now)) {
    Serial.printf("Finish crossed at %llu us\n", *at);
    gate.finishCrossed(*at, now);
  }
  if (button.pressed()) gate.finishCrossed(now, now);
  gate.tick(now);
  reportHealth(filter, now);
  panel.update();
  buzzer.update();
  delay(1);  // lets the web server's task run
}
