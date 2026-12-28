#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>

// One run at a time: ready, running, finished, and ready again after a pause.
class RaceTimer {
 public:
  enum class Phase : uint8_t { Ready, Running, Finished };
  enum class Change : uint8_t { None, TimedOut, ReadyAgain };

  bool start(uint64_t at, uint64_t now) {
    // Radio can deliver a crossing late: one from before the last finish is stale.
    if (phase_ != Phase::Ready || at <= finishedAt_) return false;
    startedAt_ = std::min(at, now);
    phase_ = Phase::Running;
    return true;
  }

  // The time in milliseconds, or nothing if this crossing can't be the runner.
  std::optional<uint32_t> finish(uint64_t at, uint32_t minimumMs) {
    if (phase_ != Phase::Running || at < startedAt_ + minimumMs * 1000ULL) return std::nullopt;
    finishedAt_ = at;
    phase_ = Phase::Finished;
    return uint32_t((at - startedAt_ + 500) / 1000);
  }

  bool cancel() {
    if (phase_ != Phase::Running) return false;
    phase_ = Phase::Ready;
    return true;
  }

  Change tick(uint64_t now, uint32_t timeoutMs, uint32_t pauseMs) {
    if (phase_ == Phase::Running && now > startedAt_ + timeoutMs * 1000ULL) {
      phase_ = Phase::Ready;
      return Change::TimedOut;
    }
    if (phase_ == Phase::Finished && now > finishedAt_ + pauseMs * 1000ULL) {
      phase_ = Phase::Ready;
      return Change::ReadyAgain;
    }
    return Change::None;
  }

  Phase phase() const { return phase_; }
  uint64_t startedAt() const { return startedAt_; }

 private:
  Phase phase_ = Phase::Ready;
  uint64_t startedAt_ = 0, finishedAt_ = 0;
};
