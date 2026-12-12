#pragma once
#include <string_view>

namespace esphome::smart_home_check {
enum Level { OK, NOTE, UNKNOWN, CRITICAL };
struct Result {
  Level level;
  const char *key;
};

inline Result evaluate(std::string_view domain, std::string_view type, std::string_view state) {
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
}
