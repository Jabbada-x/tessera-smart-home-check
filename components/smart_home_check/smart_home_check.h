#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::smart_home_check {

// The plugin: an ESPHome component and a tessera::Plugin. It registers its tile types in setup().
class SmartHomeCheck : public Component, public tessera::Plugin {
 public:
  tessera::Text selected[16];
  tessera::Text selected_title;
  tessera::Text selected_script;
  tessera::Text selected_script_name;
  bool selected_duration{};
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
};

}  // namespace esphome::smart_home_check
