#include "../components/smart_home_check/rules.h"
#include <cassert>
#include <initializer_list>
using namespace esphome::smart_home_check;
int main() {
  for (auto domain : {"lock","cover","binary_sensor","switch","light","input_boolean"})
    for (auto value : {"unknown","unavailable","","bad"})
      assert(evaluate(domain,"",value).level == UNKNOWN);
  for (auto type : {"door","window","opening","garage_door","moisture","smoke","gas","carbon_monoxide","safety","problem","lock"}) {
    assert(evaluate("binary_sensor",type,"on").level == CRITICAL);
    assert(evaluate("binary_sensor",type,"off").level == OK);
  }
  for (auto domain : {"light","switch","binary_sensor","input_boolean"}) {
    assert(evaluate(domain,"","on").level == NOTE);
    assert(evaluate(domain,"","off").level == OK);
  }
  assert(evaluate("lock","","locked").level == OK);
  assert(evaluate("lock","","jammed").level == CRITICAL);
  assert(evaluate("lock","","unlocked").level == CRITICAL);
  assert(evaluate("cover","","closed").level == OK);
  assert(evaluate("cover","","open").level == CRITICAL);
  assert(evaluate("cover","","opening").level == UNKNOWN);
  assert(std::string_view(evaluate("binary_sensor", "window", "").key) == "no_data");
  assert(std::string_view(evaluate("binary_sensor", "window", "unavailable").key) == "unavailable");
  assert(std::string_view(evaluate("binary_sensor", "window", "unknown").key) == "unknown");
  assert(std::string_view(evaluate("binary_sensor", "window", "", "too_large").key) == "too_large");
  assert(evaluate("binary_sensor", "window", "off", "", true).level == UNKNOWN);
  uint32_t minutes = 0;
  assert(opening_minutes(1790000000, 1790000180, minutes) && minutes == 3);
  assert(!opening_minutes(1790000001, 1790000000, minutes));
  assert(!opening_minutes(0, 1790000000, minutes));
  assert(!opening_minutes(1790000000, 0, minutes));
  static_assert(CRITICAL > UNKNOWN && UNKNOWN > NOTE && NOTE > OK);
}
