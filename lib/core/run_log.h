#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "files.h"
#include "mode.h"

struct Run {
  uint32_t id = 0;
  uint32_t epoch = 0;  // seconds since 1970, 0 if no phone has told us the date
  uint32_t session = 0;
  uint16_t distance = 0;
  uint16_t number = 0;  // within the session
  uint32_t ms = 0;
  Mode mode = Mode::Fly;
};

// Every run, kept as a CSV file that the phone downloads as it is.
// New columns go at the end.
class RunLog {
 public:
  static constexpr const char* kPath = "/runs.csv";

  explicit RunLog(Files& files) : files_(files) {}
  void load();

  // Fills in id and number. False if it couldn't be saved; it is still in all().
  bool add(Run run);
  bool remove(uint32_t id);

  const std::vector<Run>& all() const { return runs_; }

 private:
  Files& files_;
  std::vector<Run> runs_;
  uint32_t nextId_ = 1;  // shortcut: deleting the newest run and restarting reuses its id
};
