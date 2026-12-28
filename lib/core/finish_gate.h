#pragma once
#include <cstdint>
#include <string>

#include "config.h"
#include "files.h"
#include "race_timer.h"
#include "run_log.h"

// Hundredths of a second, rounded like formatTime() in web/src/format.js.
std::string formatTime(uint32_t ms);

enum class Sound : uint8_t { Finish, Error };

struct GateHealth {
  bool online = false;
  bool blocked = false;
  bool stuck = false;          // blocked for so long that it isn't a runner
  uint64_t blockedSince = 0;   // finish gate's clock
  uint32_t clockErrorUs = 0;
  uint16_t batteryMv = 0;      // 0 = not measured
};

// What the finish gate decides, without any hardware: it turns crossings and
// messages from the phone into runs, sounds and the time on the panel.
//
// Phone to gate:  {"do": "hello" | "setup" | "session" | "cancel" | "delete" |
//                  "settings" | "history" | "testStart" | "testFinish", ...}
// Gate to phones: {"type": "status" | "gates" | "history" | "error", ...}
//
// Times are microseconds of the finish gate's clock.
class FinishGate {
 public:
  class Outputs {
   public:
    virtual ~Outputs() = default;
    virtual void sendToPhones(const std::string& json) = 0;
    virtual void showTime(uint32_t ms) = 0;  // 0 = dark
    virtual void play(Sound) = 0;
    virtual void apply(const Config&) = 0;
    virtual bool requestTestStart() = 0;  // false if the start gate is out of reach
  };

  FinishGate(Files& files, Outputs& out) : files_(files), out_(out), log_(files) {}

  void begin();
  void startCrossed(uint64_t at, uint64_t now);
  void finishCrossed(uint64_t at, uint64_t now);
  void setHealth(const GateHealth& start, const GateHealth& finish, uint64_t now);
  void fromPhone(const std::string& json, uint64_t now);
  void tick(uint64_t now);

  bool ready() const { return timer_.phase() == RaceTimer::Phase::Ready && !start_.stuck && !finish_.stuck; }
  const Config& config() const { return config_; }
  const RunLog& log() const { return log_; }

 private:
  void change(JsonObjectConst fields, uint64_t now);
  void removeRun(uint32_t id, uint64_t now);
  void drop(uint64_t now);
  void show(uint32_t ms, uint64_t now);
  uint32_t bestOfSession() const;
  void sendStatus(uint64_t now);
  void sendGates(uint64_t now);
  void sendHistory();
  void sendError(const char* text);

  Files& files_;
  Outputs& out_;
  RunLog log_;
  Config config_;
  RaceTimer timer_;
  GateHealth start_, finish_;
  uint64_t gatesSentAt_ = 0;
  uint32_t shownMs_ = 0;
  uint64_t shownAt_ = 0;
  uint64_t epochAtZeroMs_ = 0;  // the date when our clock read 0; 0 = unknown
};
