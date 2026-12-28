// START GATE. Notes when its beam is crossed and passes that on to the finish
// gate, which does everything else.
#include <WiFi.h>
#include <esp_timer.h>
#include <esp_wifi.h>

#include <optional>

#include "inputs.h"
#include "led.h"
#include "outbox.h"
#include "pins.h"
#include "radio.h"

static BeamInput beam;
static Button button;
static std::optional<Outbox> outbox;

static radio::Address finishGate;  // known once a beacon has arrived
static uint64_t beaconAt = 0;
static bool ready = false;

static void crossed(uint64_t at) {
  Serial.printf("Crossed at %llu us\n", at);
  if (!outbox->put(at)) Serial.println("Lost: too many undelivered crossings");
}

static void handle(const radio::Received& message, const BeamFilter& filter) {
  radio::Beacon beacon;
  radio::Receipt receipt;
  radio::TestStart test;
  if (message.get(beacon)) {
    radio::Reply reply;
    reply.beaconSentAt = beacon.sentAt;
    reply.receivedAt = message.at;
    reply.blockedSince = filter.blockedSince();
    reply.stuck = filter.stuck(message.at);
    reply.batteryMv = batteryMv();
    radio::send(message.from, reply);
    finishGate = message.from;
    beaconAt = message.at;
    ready = beacon.ready;
    beam.setInverted(beacon.inverted);
  } else if (message.get(receipt)) {
    outbox->received(receipt.id);
  } else if (message.get(test)) {
    crossed(message.at);
  }
}

void setup() {
  Serial.begin(115200);
  beam.begin(pins::kBeam);
  button.begin(pins::kBootButton);
  WiFi.mode(WIFI_STA);
  esp_wifi_set_channel(radio::kChannel, WIFI_SECOND_CHAN_NONE);
  if (!radio::begin(WIFI_IF_STA)) Serial.println("Radio failed to start");
  // A random first id, so that after a restart it isn't taken for a repeat.
  outbox.emplace(esp_random());
  Serial.println("Start gate");
}

void loop() {
  BeamFilter& filter = beam.update();
  radio::Received message;
  while (radio::receive(message)) handle(message, filter);

  const uint64_t now = esp_timer_get_time();
  const auto at = filter.crossing(now);
  // Until the first beacon we don't know if the sensor is inverted.
  if (at && beaconAt) crossed(*at);
  if (button.pressed()) crossed(now);

  const bool online = beaconAt && now < beaconAt + radio::kSilenceUs;
  if (online) {
    if (const Outbox::Item* item = outbox->due(now)) {
      radio::Crossing crossing;
      crossing.id = item->id;
      crossing.at = item->at;
      radio::send(finishGate, crossing);
    }
  }
  showLight(!online ? Light::Searching : filter.blocked() ? Light::Blocked : ready ? Light::Ready : Light::Waiting);
}
