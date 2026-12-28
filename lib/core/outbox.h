#pragma once
#include <cstdint>
#include <deque>

// Crossings the start gate still has to deliver. Only the oldest is in flight
// and the next waits for its receipt, so they arrive in order and the finish
// gate can recognise a repeat by the last id alone.
class Outbox {
 public:
  struct Item {
    uint32_t id;
    uint64_t at;  // start gate's clock
  };
  static constexpr size_t kLimit = 4;
  static constexpr uint32_t kKeepUs = 3000000;
  static constexpr uint32_t kRepeatUs = 30000;

  explicit Outbox(uint32_t firstId = 1) : nextId_(firstId) {}

  // False if full. The new one is lost: the earliest is what starts a run.
  bool put(uint64_t at) {
    if (items_.size() == kLimit) return false;
    items_.push_back({nextId_++, at});
    return true;
  }

  // The crossing to transmit now, or nullptr if there is nothing or it is too soon to repeat.
  const Item* due(uint64_t now) {
    while (!items_.empty() && now > items_.front().at + kKeepUs) drop();
    if (items_.empty() || (sentAt_ && now < sentAt_ + kRepeatUs)) return nullptr;
    sentAt_ = now;
    return &items_.front();
  }

  void received(uint32_t id) {
    if (!items_.empty() && items_.front().id == id) drop();
  }

 private:
  void drop() {
    items_.pop_front();
    sentAt_ = 0;
  }
  std::deque<Item> items_;
  uint32_t nextId_;
  uint64_t sentAt_ = 0;  // 0 = the front one hasn't been transmitted
};
