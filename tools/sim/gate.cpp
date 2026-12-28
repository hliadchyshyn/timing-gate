// The finish gate's logic on a PC, for tools/sim/server.js.
// One JSON message per line: from the phone on stdin, to the phone on stdout.
#include <poll.h>
#include <unistd.h>

#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>

#include "finish_gate.h"

struct DiskFiles : Files {
  std::string folder;
  explicit DiskFiles(std::string f) : folder(std::move(f)) {}
  bool read(const char* path, std::string& out) override {
    std::ifstream file(folder + path);
    out.assign(std::istreambuf_iterator<char>(file), {});
    return file.is_open();
  }
  bool replace(const char* path, const std::string& text) override { return bool(std::ofstream(folder + path) << text); }
  bool append(const char* path, const std::string& text) override {
    return bool(std::ofstream(folder + path, std::ios::app) << text);
  }
};

struct Console : FinishGate::Outputs {
  bool testStart = false;
  void sendToPhones(const std::string& json) override { std::cout << json << std::endl; }
  void showTime(uint32_t ms) override { std::cerr << "panel: " << (ms ? formatTime(ms) : "dark") << std::endl; }
  void play(Sound sound) override { std::cerr << "buzzer: " << (sound == Sound::Finish ? "finish" : "error") << std::endl; }
  void apply(const Config&) override {}
  bool requestTestStart() override { return testStart = true; }
};

int main(int, char** argv) {
  using namespace std::chrono;
  const auto zero = steady_clock::now() - seconds(1);
  const auto clock = [&] { return uint64_t(duration_cast<microseconds>(steady_clock::now() - zero).count()); };
  DiskFiles files(argv[1]);
  Console console;
  FinishGate gate(files, console);
  gate.begin();

  GateHealth start, finish;
  start.online = finish.online = true;
  start.clockErrorUs = 400;
  start.batteryMv = 3900;
  finish.batteryMv = 3350;  // low, to see the warning

  std::string input;
  for (;;) {
    pollfd in{STDIN_FILENO, POLLIN, 0};
    if (poll(&in, 1, 5) > 0) {
      char chunk[1024];
      const ssize_t size = read(STDIN_FILENO, chunk, sizeof chunk);
      if (size <= 0) return 0;
      input.append(chunk, size);
      for (size_t end; (end = input.find('\n')) != std::string::npos; input.erase(0, end + 1))
        gate.fromPhone(input.substr(0, end), clock());
    }
    const uint64_t now = clock();
    if (console.testStart) gate.startCrossed(now, now);
    console.testStart = false;
    gate.setHealth(start, finish, now);
    gate.tick(now);
  }
}
