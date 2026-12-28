// Tests of lib/core. Run with test/run.sh
#include <cstdio>
#include <functional>
#include <map>

#include "beam_filter.h"
#include "clock_offset.h"
#include "finish_gate.h"
#include "outbox.h"

namespace {

constexpr uint64_t ms = 1000, s = 1000 * ms;
int checks = 0, failed = 0;

void report(bool ok, const char* what, int line) {
  checks++;
  if (ok) return;
  failed++;
  printf("line %d: %s\n", line, what);
}
#define EXPECT(condition) report((condition), #condition, __LINE__)

struct MemoryFiles : Files {
  std::map<std::string, std::string> content;
  bool broken = false;
  bool read(const char* path, std::string& out) override {
    if (!content.count(path)) return false;
    out = content[path];
    return true;
  }
  bool replace(const char* path, const std::string& text) override {
    if (!broken) content[path] = text;
    return !broken;
  }
  bool append(const char* path, const std::string& text) override {
    if (!broken) content[path] += text;
    return !broken;
  }
};

// A finish gate with everything around it faked, and a clock we move by hand.
struct Bench : FinishGate::Outputs {
  MemoryFiles& files;
  FinishGate gate{files, *this};
  uint64_t now = 100 * s;
  uint32_t panel = 0;
  int errorSounds = 0;
  bool startReachable = true;
  std::map<std::string, JsonDocument> last;  // by message type

  explicit Bench(MemoryFiles& f) : files(f) { gate.begin(); }

  void sendToPhones(const std::string& text) override {
    JsonDocument doc;
    deserializeJson(doc, text);
    const std::string type = doc["type"];
    last[type] = doc;
  }
  void showTime(uint32_t t) override { panel = t; }
  void play(Sound sound) override { errorSounds += sound == Sound::Error; }
  void apply(const Config&) override {}
  bool requestTestStart() override { return startReachable; }

  void phone(const char* text) {
    last.erase("error");
    gate.fromPhone(text, now);
  }
  bool refused() { return last.count("error") > 0; }
  std::string phase() { return last["status"]["phase"]; }
  void start() { gate.startCrossed(now, now + 2 * ms); }
  void finishAfter(uint64_t us) {
    now += us;
    gate.finishCrossed(now, now);
  }
  void wait(uint64_t us) {
    now += us;
    gate.tick(now);
  }
  void run(uint64_t us) {
    start();
    finishAfter(us);
    wait(3 * s);
  }
};

void clockOffset() {
  ClockOffset clock;
  EXPECT(!clock.at(0));
  const int64_t ahead = 7 * int64_t(s);
  // Slow and lopsided trips, and one quick one.
  clock.add(10 * s, 10 * s + 3 * ms + ahead, 10 * s + 3500);
  clock.add(11 * s, 11 * s + 400 + ahead, 11 * s + 900);
  clock.add(12 * s, 12 * s + 200 + ahead, 12 * s + 3 * ms);
  const auto e = clock.at(12 * s + 3 * ms);
  EXPECT(e.has_value());
  EXPECT(std::abs(e->offsetUs - ahead) <= int64_t(e->errorUs));
  EXPECT(std::abs(e->offsetUs - ahead) == 50);  // from the quick one
  EXPECT(e->errorUs == 450 + 40);               // half its trip, plus a second of drift
  EXPECT(!clock.at(100 * s));  // too long ago to trust
  clock.clear();
  EXPECT(!clock.at(12 * s));

  ClockOffset slow;
  slow.add(0, 10 * ms, 20 * ms);
  EXPECT(!slow.at(20 * ms));

  // The other clock may well be behind ours.
  ClockOffset behind;
  behind.add(50 * s, 1 * s, 50 * s + 200);
  EXPECT(behind.at(50 * s + 200)->offsetUs == int64_t(1 * s) - int64_t(50 * s + 100));
}

void beamFilter() {
  BeamFilter beam;
  beam.set(true, 1 * s);  // 1 ms of interference
  beam.set(false, 1 * s + 1 * ms);
  EXPECT(!beam.crossing(1 * s + 50 * ms));

  beam.set(true, 2 * s);
  EXPECT(!beam.crossing(2 * s + 2 * ms));  // can't tell yet
  EXPECT(beam.crossing(2 * s + 3 * ms) == 2 * s);
  EXPECT(!beam.crossing(2 * s + 4 * ms));
  beam.set(false, 2 * s + 40 * ms);

  beam.set(true, 2 * s + 199 * ms);  // the same runner's body
  beam.set(false, 2 * s + 230 * ms);
  EXPECT(!beam.crossing(2 * s + 240 * ms));
  beam.set(true, 2 * s + 260 * ms);  // over by the time anyone asks
  beam.set(false, 2 * s + 300 * ms);
  EXPECT(beam.crossing(3 * s) == 2 * s + 260 * ms);

  beam.set(true, 5 * s);  // two before anyone asks: the first
  beam.set(false, 5 * s + 50 * ms);
  beam.set(true, 6 * s);
  EXPECT(beam.crossing(6 * s + 10 * ms) == 5 * s);
  EXPECT(beam.blockedSince() == 6 * s);
  EXPECT(!beam.stuck(8 * s));
  EXPECT(beam.stuck(8 * s + 1));
}

void outbox() {
  Outbox box(10);
  EXPECT(!box.due(1 * s));
  for (int i = 0; i < 4; i++) EXPECT(box.put(1 * s + i * 100 * ms));
  EXPECT(!box.put(2 * s));

  uint64_t now = 2 * s;
  EXPECT(box.due(now)->id == 10);
  EXPECT(!box.due(now + 29 * ms));
  EXPECT(box.due(now + 30 * ms)->id == 10);
  box.received(11);  // not the one in flight
  EXPECT(box.due(now + 60 * ms)->id == 10);
  box.received(10);
  EXPECT(box.due(now + 61 * ms)->id == 11);  // at once
  box.received(10);                          // a late duplicate receipt
  EXPECT(box.due(now + 100 * ms)->id == 11);
  EXPECT(box.due(4 * s + 250 * ms)->id == 13);  // 11 and 12 are over 3 s old
  EXPECT(!box.due(5 * s));
}

void timing() {
  MemoryFiles files;
  Bench b(files);
  b.phone(R"({"do":"setup","values":{"distance":10}})");
  b.finishAfter(0);  // nobody is running
  EXPECT(b.gate.log().all().empty());

  b.start();
  EXPECT(b.phase() == "running");
  b.finishAfter(699 * ms);  // too soon for 10 m, and doesn't hide the runner
  EXPECT(b.phase() == "running");
  b.gate.startCrossed(b.now, b.now);  // a second start changes nothing
  b.finishAfter(601 * ms + 499);
  EXPECT(b.phase() == "finished");
  EXPECT(b.gate.log().all().back().ms == 1300);

  b.gate.startCrossed(b.now + 1 * s, b.now + 1 * s);  // still in the pause
  EXPECT(b.phase() == "finished");
  const uint64_t finishedAt = b.now;
  b.wait(2 * s + 1);
  EXPECT(b.phase() == "ready");
  b.gate.startCrossed(finishedAt - 1, b.now);  // delivered late, from the last run
  EXPECT(b.phase() == "ready");

  b.start();
  b.wait(30 * s);
  EXPECT(b.phase() == "running");
  b.wait(1);
  EXPECT(b.phase() == "ready" && b.errorSounds == 1);

  b.gate.startCrossed(b.now + 5 * ms, b.now);  // a clock estimate slightly in the future
  b.finishAfter(1 * s);
  EXPECT(b.gate.log().all().back().ms == 1000);
}

void panel() {
  EXPECT(formatTime(2507) == "2.51");
  EXPECT(formatTime(2504) == "2.50");
  EXPECT(formatTime(2505) == "2.51");
  EXPECT(formatTime(2996) == "3.00");
  EXPECT(formatTime(12034) == "12.03");

  MemoryFiles files;
  Bench b(files);
  b.start();
  EXPECT(b.panel == 0);
  b.finishAfter(5 * s);
  EXPECT(b.panel == 5000);
  b.wait(60 * s);
  EXPECT(b.phase() == "ready" && b.panel == 5000);
  b.wait(1);
  EXPECT(b.panel == 0);

  b.run(4 * s);
  EXPECT(b.panel == 4000);
  b.start();
  EXPECT(b.panel == 0);
  b.phone(R"({"do":"cancel"})");
  EXPECT(b.phase() == "ready" && b.panel == 0);

  b.run(4 * s);
  b.phone(R"({"do":"delete","id":1})");  // an older run
  EXPECT(b.panel == 4000);
  b.phone(R"({"do":"delete","id":3})");  // the one on the panel
  EXPECT(b.panel == 0);
}

void sessions() {
  MemoryFiles files;
  Bench b(files);
  b.phone(R"({"do":"hello","epochMs":1765555200000})");
  b.phone(R"({"do":"setup","values":{"distance":10,"mode":"beam"}})");
  b.run(1900 * ms);
  EXPECT(b.last["status"]["bestId"] == 0);  // nothing to compare with
  b.run(1800 * ms);
  b.run(1850 * ms);
  EXPECT(b.last["status"]["bestId"] == 2);
  EXPECT(b.last["status"]["runs"].size() == 3);
  EXPECT(b.last["status"]["runs"][0]["ms"] == 1850);

  b.phone(R"({"do":"setup","values":{"mode":"fly"}})");
  b.run(1100 * ms);
  EXPECT(b.last["status"]["bestId"] == 0);  // different modes aren't compared
  b.phone(R"({"do":"setup","values":{"mode":"beam"}})");
  EXPECT(b.last["status"]["bestId"] == 2);

  b.phone(R"({"do":"delete","id":2})");
  EXPECT(!b.refused() && b.last["status"]["bestId"] == 3);
  b.phone(R"({"do":"delete","id":2})");
  EXPECT(b.refused());
  b.run(1700 * ms);
  EXPECT(b.gate.log().all().back().number == 5);  // numbers aren't reused

  b.phone(R"({"do":"session"})");
  EXPECT(b.last["status"]["runs"].size() == 0);
  b.run(1950 * ms);
  EXPECT(b.last["status"]["bestId"] == 0);  // never compared with earlier sessions
  EXPECT(b.gate.log().all().back().number == 1);
  b.phone(R"({"do":"history"})");
  EXPECT(b.last["history"]["runs"].size() == 5);

  EXPECT(files.content["/runs.csv"].rfind("id,epoch,session,player,distance,runNo,timeMs,mode\n1,1765555", 0) == 0);
  EXPECT(files.content["/runs.csv"].find(",1,1,10,1,1900,beam\n") != std::string::npos);

  Bench again(files);  // after a restart
  again.phone(R"({"do":"hello"})");
  EXPECT(again.gate.log().all().size() == 5);
  EXPECT(again.gate.config().session == 2 && again.gate.config().distance == 10);
  EXPECT(again.last["status"]["runs"].size() == 1);
  again.run(2 * s);
  EXPECT(again.gate.log().all().back().id == 7 && again.gate.log().all().back().number == 2);
}

void settings() {
  MemoryFiles files;
  Bench b(files);
  b.phone(R"({"do":"settings","values":{"timeoutMs":20000,"password":"longenough","invert":true}})");
  EXPECT(!b.refused());
  for (const char* bad : {R"({"distance":0})", R"({"distance":401})", R"({"distance":"ten"})", R"({"mode":"gun"})",
                          R"({"password":"short"})", R"({"ssid":""})", R"({"brightness":16})", R"({"pauseMs":0})"}) {
    b.phone((std::string(R"({"do":"settings","values":)") + bad + "}").c_str());
    EXPECT(b.refused());
  }
  b.phone(R"({"do":"settings","values":{"brightness":9,"distance":0}})");
  EXPECT(b.gate.config().brightness == 4);  // all or nothing
  b.phone("not json");
  EXPECT(b.refused());
  b.phone(R"({"do":"dance"})");
  EXPECT(b.refused());

  b.start();
  b.phone(R"({"do":"setup","values":{"distance":20}})");
  EXPECT(b.refused() && b.gate.config().distance == 30);
  b.phone(R"({"do":"cancel"})");

  Bench again(files);
  EXPECT(again.gate.config().timeoutMs == 20000 && again.gate.config().invert);
  EXPECT(again.gate.config().password == "longenough");

  b.startReachable = false;
  b.phone(R"({"do":"testStart"})");
  EXPECT(b.refused());

  files.broken = true;  // flash failure: say so, but keep the time on screen
  b.last.clear();
  b.start();
  b.finishAfter(5 * s);
  EXPECT(b.refused() && b.last["status"]["runs"][0]["ms"] == 5000);
}

void damagedFiles() {
  MemoryFiles files;
  files.content["/runs.csv"] = "id,epoch\n4,0,3,1,10,1,1500,fly\nrubbish\n5,0,3,1,10,2,1600,gun\n9,0,3,1,10,3,1400,beam\n";
  files.content["/config.json"] = "{oops";
  Bench b(files);
  EXPECT(b.gate.log().all().size() == 2);
  EXPECT(b.gate.config().session == 3);
  b.run(5 * s);
  EXPECT(b.gate.log().all().back().id == 10);
}

void knockedGate() {
  MemoryFiles files;
  Bench b(files);
  GateHealth start, finish;
  start.online = finish.online = true;
  b.gate.setHealth(start, finish, b.now);
  EXPECT(b.gate.ready());
  EXPECT(b.last["gates"]["start"]["online"] == true);

  b.start();
  start.blocked = true;
  start.blockedSince = b.now + 300;  // the clocks never agree exactly
  b.gate.setHealth(start, finish, b.now + 1 * s);
  EXPECT(b.phase() == "running");
  start.stuck = true;
  b.gate.setHealth(start, finish, b.now + 2 * s);
  EXPECT(b.phase() == "ready" && !b.gate.ready() && b.errorSounds == 1);

  start = {};
  b.wait(10 * s);
  b.start();
  start.blocked = start.stuck = true;  // someone stands in the beam during a real run
  start.blockedSince = b.now + 1 * s;
  b.gate.setHealth(start, finish, b.now + 3 * s);
  EXPECT(b.phase() == "running");
}

}  // namespace

int main() {
  for (auto test : {clockOffset, beamFilter, outbox, timing, panel, sessions, settings, damagedFiles, knockedGate}) test();
  printf("%d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
