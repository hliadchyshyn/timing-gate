#pragma once
#include <array>
#include <cstdint>
#include <optional>

// Difference between the start gate's clock and ours, from request/reply pairs.
//
// The reply is assumed to have been stamped halfway through the round trip, so
// it is wrong by at most half of it. An older sample is also wrong by however
// far the two crystals have drifted apart since. The sample with the smallest
// sum of the two wins.
class ClockOffset {
 public:
  struct Estimate {
    int64_t offsetUs;  // start clock minus our clock
    uint32_t errorUs;  // upper bound
  };

  void add(uint64_t sentAt, uint64_t remoteAt, uint64_t receivedAt) {
    if (receivedAt < sentAt) return;
    const uint64_t halfTrip = (receivedAt - sentAt) / 2;
    samples_[next_] = {receivedAt, int64_t(remoteAt) - int64_t(sentAt + halfTrip), uint32_t(halfTrip), true};
    next_ = (next_ + 1) % samples_.size();
  }

  std::optional<Estimate> at(uint64_t now) const {
    std::optional<Estimate> best;
    for (const Sample& s : samples_) {
      if (!s.used) continue;
      const uint64_t age = now > s.takenAt ? now - s.takenAt : 0;
      const uint64_t error = s.halfTripUs + age * kDriftPpm / 1000000;
      if (error > kMaxErrorUs) continue;
      if (!best || error < best->errorUs) best = Estimate{s.offsetUs, uint32_t(error)};
    }
    return best;
  }

  void clear() { samples_ = {}; }

 private:
  static constexpr uint32_t kDriftPpm = 40;      // two crystals, 20 ppm each
  static constexpr uint32_t kMaxErrorUs = 2000;  // worse than this is not worth timing with

  struct Sample {
    uint64_t takenAt = 0;
    int64_t offsetUs = 0;
    uint32_t halfTripUs = 0;
    bool used = false;
  };
  std::array<Sample, 16> samples_{};  // 4 s of beacons
  size_t next_ = 0;
};
