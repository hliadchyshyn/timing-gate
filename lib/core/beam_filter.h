#pragma once
#include <cstdint>
#include <optional>
#include <utility>

// Decides which interruptions of the beam are a runner. The reported time is
// always the first moment of the interruption, so filtering costs no accuracy.
class BeamFilter {
 public:
  static constexpr uint32_t kNoiseUs = 3000;    // anything shorter is interference
  static constexpr uint32_t kRestUs = 200000;   // after a crossing: arm, then body
  static constexpr uint32_t kStuckUs = 2000000; // misaligned, or something in the way

  // Report the beam's state, with the time it changed. Repeats are harmless.
  void set(bool blocked, uint64_t at) {
    if (blocked == blocked_) return;
    if (!blocked) judge(at);  // it may have ended before anyone called crossing()
    blocked_ = blocked;
    since_ = at;
    judged_ = false;
  }

  // The next crossing, once.
  std::optional<uint64_t> crossing(uint64_t now) {
    judge(now);
    return std::exchange(found_, std::nullopt);
  }

  bool blocked() const { return blocked_; }
  uint64_t blockedSince() const { return blocked_ ? since_ : 0; }
  bool stuck(uint64_t now) const { return blocked_ && now > since_ + kStuckUs; }

 private:
  void judge(uint64_t now) {
    if (!blocked_ || judged_ || now < since_ + kNoiseUs) return;
    judged_ = true;
    if (last_ && since_ < *last_ + kRestUs) return;
    last_ = since_;
    if (!found_) found_ = since_;  // unread: the earlier one matters more
  }

  bool blocked_ = false;
  bool judged_ = false;  // this interruption has been dealt with
  uint64_t since_ = 0;
  std::optional<uint64_t> last_, found_;
};
