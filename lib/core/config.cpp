#include "config.h"

namespace {

// Leaves target alone if the field is absent. False if it isn't a number in range.
template <class T>
bool take(JsonVariantConst field, T& target, long low, long high) {
  if (field.isNull()) return true;
  if (!field.is<long>()) return false;
  const long value = field.as<long>();
  if (value < low || value > high) return false;
  target = T(value);
  return true;
}

bool take(JsonVariantConst field, std::string& target, size_t low, size_t high) {
  if (field.isNull()) return true;
  if (!field.is<const char*>()) return false;
  std::string value = field.as<const char*>();
  if (value.size() < low || value.size() > high) return false;
  target = std::move(value);
  return true;
}

}  // namespace

const char* Config::update(JsonObjectConst json) {
  Config next = *this;
  if (!take(json["session"], next.session, 1, 1000000000)) return "Неправильний номер тренування";
  if (!take(json["distance"], next.distance, 1, 400)) return "Дистанція має бути 1–400 м";
  if (!json["mode"].isNull() && !fromText(json["mode"] | "", next.mode)) return "Невідомий режим";
  if (!take(json["timeoutMs"], next.timeoutMs, 5000, 120000)) return "Скасування забігу: 5–120 с";
  if (!take(json["pauseMs"], next.pauseMs, 500, 30000)) return "Пауза після фінішу: 0,5–30 с";
  if (!take(json["brightness"], next.brightness, 0, 15)) return "Яскравість: 0–15";
  if (!take(json["ssid"], next.ssid, 1, 32)) return "Назва мережі: 1–32 байти, кирилична літера займає 2";
  if (!take(json["password"], next.password, 8, 63)) return "Пароль мережі: 8–63 символи";
  next.invert = json["invert"] | next.invert;
  *this = next;
  return nullptr;
}

void Config::write(JsonObject json) const {
  json["session"] = session;
  json["distance"] = distance;
  json["mode"] = toText(mode);
  json["timeoutMs"] = timeoutMs;
  json["pauseMs"] = pauseMs;
  json["brightness"] = brightness;
  json["invert"] = invert;
  json["ssid"] = ssid;
  json["password"] = password;
}
