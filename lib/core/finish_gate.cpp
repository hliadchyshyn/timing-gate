#include "finish_gate.h"

#include <algorithm>
#include <cstdio>

#include "beam_filter.h"

namespace {

const char kConfigPath[] = "/config.json";
const uint64_t kShowUs = 60000000;
const uint64_t kGatesEveryUs = 2000000;
const size_t kListedRuns = 20;

std::string toString(const JsonDocument& doc) {
  std::string text;
  serializeJson(doc, text);
  return text;
}

void describe(const Run& run, JsonObject json) {
  json["id"] = run.id;
  json["number"] = run.number;
  json["ms"] = run.ms;
  json["distance"] = run.distance;
  json["mode"] = toText(run.mode);
  json["epoch"] = run.epoch;
}

void describe(const GateHealth& gate, JsonObject json) {
  json["online"] = gate.online;
  json["blocked"] = gate.blocked;
  json["stuck"] = gate.stuck;
  json["clockErrorUs"] = gate.clockErrorUs;
  json["batteryMv"] = gate.batteryMv;
}

bool looksDifferent(const GateHealth& a, const GateHealth& b) {
  return a.online != b.online || a.blocked != b.blocked || a.stuck != b.stuck || a.batteryMv != b.batteryMv;
}

}  // namespace

std::string formatTime(uint32_t ms) {
  const uint32_t hundredths = (ms + 5) / 10;
  char text[16];
  snprintf(text, sizeof text, "%lu.%02lu", (unsigned long)(hundredths / 100), (unsigned long)(hundredths % 100));
  return text;
}

void FinishGate::begin() {
  log_.load();
  std::string text;
  JsonDocument saved;
  if (files_.read(kConfigPath, text) && !deserializeJson(saved, text)) config_.update(saved.as<JsonObjectConst>());
  // If the settings were lost, don't add to a session that is already in the log.
  for (const Run& run : log_.all()) config_.session = std::max(config_.session, run.session);
  out_.apply(config_);
}

// ---- the run

void FinishGate::startCrossed(uint64_t at, uint64_t now) {
  if (!timer_.start(at, now)) return;
  show(0, now);
  sendStatus(now);
}

void FinishGate::finishCrossed(uint64_t at, uint64_t now) {
  const auto ms = timer_.finish(at, config_.minimumMs());
  if (!ms) return;
  Run run;
  run.epoch = epochAtZeroMs_ ? uint32_t((epochAtZeroMs_ + now / 1000) / 1000) : 0;
  run.session = config_.session;
  run.distance = config_.distance;
  run.mode = config_.mode;
  run.ms = *ms;
  const bool saved = log_.add(run);
  out_.play(Sound::Finish);
  show(*ms, now);
  sendStatus(now);
  if (!saved) sendError("Забіг не збережено: помилка пам'яті");
}

void FinishGate::drop(uint64_t now) {
  if (!timer_.cancel()) return;
  sendStatus(now);
}

void FinishGate::tick(uint64_t now) {
  const auto change = timer_.tick(now, config_.timeoutMs, config_.pauseMs);
  if (change == RaceTimer::Change::TimedOut) out_.play(Sound::Error);
  if (change != RaceTimer::Change::None) sendStatus(now);
  if (shownMs_ && now > shownAt_ + kShowUs) show(0, now);
}

void FinishGate::setHealth(const GateHealth& start, const GateHealth& finish, uint64_t now) {
  const bool news = looksDifferent(start, start_) || looksDifferent(finish, finish_);
  start_ = start;
  finish_ = finish;
  if (news || now > gatesSentAt_ + kGatesEveryUs) sendGates(now);

  // The crossing that started this run never ended: the gate was knocked over.
  const uint64_t startedAt = timer_.startedAt();
  const uint64_t apart = start_.blockedSince > startedAt ? start_.blockedSince - startedAt : startedAt - start_.blockedSince;
  if (start_.stuck && apart < BeamFilter::kRestUs && timer_.phase() == RaceTimer::Phase::Running) {
    out_.play(Sound::Error);
    drop(now);
  }
}

void FinishGate::show(uint32_t ms, uint64_t now) {
  if (ms != shownMs_) out_.showTime(ms);
  shownMs_ = ms;
  shownAt_ = now;
}

// ---- the phone

void FinishGate::fromPhone(const std::string& text, uint64_t now) {
  JsonDocument json;
  if (deserializeJson(json, text)) return sendError("Неправильне повідомлення");
  const std::string action = json["do"] | "";

  if (action == "hello") {
    const uint64_t epochMs = json["epochMs"] | uint64_t(0);
    if (epochMs > now / 1000) epochAtZeroMs_ = epochMs - now / 1000;
    sendStatus(now);
    sendGates(now);
  } else if (action == "setup" || action == "settings") {
    change(json["values"], now);
  } else if (action == "session") {
    JsonDocument next;
    next["session"] = config_.session + 1;
    change(next.as<JsonObjectConst>(), now);
  } else if (action == "cancel") {
    drop(now);
  } else if (action == "delete") {
    removeRun(json["id"] | 0u, now);
  } else if (action == "history") {
    sendHistory();
  } else if (action == "testStart") {
    if (!out_.requestTestStart()) sendError("Стартові ворота не під'єднано");
  } else if (action == "testFinish") {
    finishCrossed(now, now);
  } else {
    sendError("Невідома команда");
  }
}

void FinishGate::change(JsonObjectConst fields, uint64_t now) {
  // The distance decides the minimum time, so nothing changes under a runner.
  const char* problem = timer_.phase() == RaceTimer::Phase::Running ? "Спершу завершіть забіг" : config_.update(fields);
  if (!problem) {
    JsonDocument doc;
    config_.write(doc.to<JsonObject>());
    if (!files_.replace(kConfigPath, toString(doc))) problem = "Налаштування не збережено: помилка пам'яті";
    out_.apply(config_);
  }
  sendStatus(now);
  if (problem) sendError(problem);
}

void FinishGate::removeRun(uint32_t id, uint64_t now) {
  const auto& runs = log_.all();
  const bool newest = !runs.empty() && runs.back().id == id;
  if (!log_.remove(id)) return sendError("Не вдалося видалити забіг, спробуйте ще раз");
  if (newest) show(0, now);  // the panel only ever shows the newest one
  sendStatus(now);
}

uint32_t FinishGate::bestOfSession() const {
  const Run* best = nullptr;
  int compared = 0;
  for (const Run& run : log_.all()) {
    if (run.session != config_.session || run.distance != config_.distance || run.mode != config_.mode) continue;
    compared++;
    if (!best || run.ms < best->ms) best = &run;
  }
  return compared > 1 ? best->id : 0;
}

void FinishGate::sendStatus(uint64_t now) {
  static const char* const kPhases[] = {"ready", "running", "finished"};
  JsonDocument doc;
  doc["type"] = "status";
  doc["phase"] = kPhases[int(timer_.phase())];
  if (timer_.phase() == RaceTimer::Phase::Running) doc["elapsedMs"] = (now - timer_.startedAt()) / 1000;
  doc["minimumMs"] = config_.minimumMs();
  doc["bestId"] = bestOfSession();
  config_.write(doc["config"].to<JsonObject>());
  JsonArray list = doc["runs"].to<JsonArray>();  // this session, newest first
  const auto& runs = log_.all();
  for (auto run = runs.rbegin(); run != runs.rend() && list.size() < kListedRuns; ++run)
    if (run->session == config_.session) describe(*run, list.add<JsonObject>());
  out_.sendToPhones(toString(doc));
}

void FinishGate::sendGates(uint64_t now) {
  gatesSentAt_ = now;
  JsonDocument doc;
  doc["type"] = "gates";
  describe(start_, doc["start"].to<JsonObject>());
  describe(finish_, doc["finish"].to<JsonObject>());
  out_.sendToPhones(toString(doc));
}

void FinishGate::sendHistory() {
  JsonDocument doc;
  doc["type"] = "history";
  JsonArray list = doc["runs"].to<JsonArray>();
  const auto& runs = log_.all();
  for (auto run = runs.rbegin(); run != runs.rend(); ++run) describe(*run, list.add<JsonObject>());
  out_.sendToPhones(toString(doc));
}

void FinishGate::sendError(const char* text) {
  JsonDocument doc;
  doc["type"] = "error";
  doc["text"] = text;
  out_.sendToPhones(toString(doc));
}
