#pragma once
#include <cstdint>
#include <string_view>

namespace esphome::smart_home_check {
enum Level { OK, NOTE, UNKNOWN, CRITICAL };
struct Result {
  Level level;
  const char *key;
};

inline Result evaluate(std::string_view domain, std::string_view type, std::string_view state,
                       std::string_view wait = {}, bool stale = false) {
  if (wait == "too_large") return {UNKNOWN, "too_large"};
  if (wait == "wrong_entity") return {UNKNOWN, "wrong_entity"};
  if (stale) return {UNKNOWN, "stale"};
  if (state.empty()) return {UNKNOWN, "no_data"};
  if (state == "unavailable") return {UNKNOWN, "unavailable"};
  if (domain == "lock") {
    if (state == "locked") return {OK, "locked"};
    if (state == "unlocked") return {CRITICAL, "unlocked"};
    if (state == "open") return {CRITICAL, "open"};
    if (state == "jammed") return {CRITICAL, "check"};
  } else if (domain == "cover") {
    if (state == "closed") return {OK, "closed"};
    if (state == "open") return {CRITICAL, "open"};
  } else if (domain == "binary_sensor" || domain == "light" || domain == "switch" || domain == "input_boolean") {
    bool contact = domain == "binary_sensor" && (type == "door" || type == "window" ||
                   type == "garage_door" || type == "opening");
    bool alarm = domain == "binary_sensor" && (type == "smoke" || type == "gas" ||
                 type == "carbon_monoxide" || type == "moisture" || type == "problem" || type == "safety");
    if (state == "off") return {OK, contact ? "closed" : "off"};
    if (state == "on") {
      if (contact) return {CRITICAL, "open"};
      if (alarm) return {CRITICAL, "alarm"};
      if (type == "lock") return {CRITICAL, "unlocked"};
      return {NOTE, "active"};
    }
  }
  return {UNKNOWN, "unknown"};
}

inline bool opening_minutes(uint32_t opened_at, uint32_t now, uint32_t &minutes) {
  // Reject unset clocks, invalid epochs and timestamps in the future.
  constexpr uint32_t earliest = 946684800;  // 2000-01-01 UTC
  if (opened_at < earliest || opened_at > now) return false;
  minutes = (now - opened_at) / 60;
  return true;
}
}
