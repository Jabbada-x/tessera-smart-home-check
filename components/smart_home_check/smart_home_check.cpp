#include "smart_home_check.h"
#include "rules.h"
#include <algorithm>
#include <cstdio>

namespace esphome::smart_home_check {
namespace ui = tessera::ui;
using tessera::Font;
using tessera::Tone;
using tessera::Text;

struct Row {
  Text name;
  Result result;
  uint32_t opened_at{};
};
enum class Display { ISSUES, ALL, SUMMARY };
constexpr Tone tones[] = {Tone::GOOD, Tone::BUSY, Tone::NORMAL, Tone::ALERT};

struct Panel {
  SmartHomeCheck *plugin;
  Text ids[16];
  Row rows[16];
  int width{}, height{}, count{}, issues{}, page{}, slots{}, gap{}, line{};
  bool details{}, show_duration{};
  Display display{Display::ISSUES};
  uint32_t clock{};
  int unknown{};
  int value_width{}, status_width{};
  lv_obj_t *heading{}, *status{}, *summary{}, *stripe{}, *names[16]{}, *values[16]{};
  Text title;

  explicit Panel(SmartHomeCheck *p) : plugin(p) {}
  void create(lv_obj_t *parent, int w, int h, bool full) {
    details = full;
    clock = tessera::epoch();
    width = w;
    height = h;
    gap = std::max(2, ui::px(4));
    line = ui::line_height(Font::BODY);
    int top = line + 2 * gap;
    int step = line + gap;
    slots = std::clamp((h - top) / step, 0, 16);
    auto label = [&](int x, int y, int size) {
      auto *obj = ui::label(parent, Font::BODY, theme::INK);
      lv_obj_set_pos(obj, x, y);
      lv_obj_set_width(obj, size);
      lv_obj_set_height(obj, line);
      lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
      return obj;
    };
    status_width = std::min(w / 2, ui::text_width("16/16 OK · 16?", Font::BODY) + gap);
    heading = label(0, 0, w - status_width - gap);
    status = label(w - status_width, 0, status_width);
    lv_obj_set_style_text_align(status, LV_TEXT_ALIGN_RIGHT, 0);
    stripe = ui::block(parent, theme::TRACK);
    lv_obj_set_pos(stripe, 0, line + gap / 2);
    lv_obj_set_size(stripe, w, gap);
    summary = ui::label(parent, Font::TITLE, theme::INK);
    lv_obj_set_width(summary, w);
    lv_obj_set_style_text_align(summary, LV_TEXT_ALIGN_CENTER, 0);
    value_width = std::min(w / 2, ui::px(show_duration ? 145 : 112));
    for (int i = 0; i < slots; ++i) {
      names[i] = label(0, top + i * step, w - value_width - gap);
      values[i] = label(w - value_width, top + i * step, value_width);
      lv_obj_set_style_text_align(values[i], LV_TEXT_ALIGN_RIGHT, 0);
    }
    update(JsonObjectConst{});
  }

  void update(JsonObjectConst data) {
    count = issues = unknown = 0;
    for (int i = 0; i < 16; ++i) {
      if (ids[i].empty()) continue;
      char key[12];
      snprintf(key, sizeof(key), "check%02d", i+1);
      auto item = data["entities"][key];
      std::string_view id(ids[i].c_str());
      Row &row = rows[count++];
      row.name = item["name"] | ids[i].c_str();
      if (row.name.empty()) row.name = ids[i];
      row.result = evaluate(id.substr(0, id.find('.')), item["attributes"]["device_class"] | "",
                            item["state"] | "", item["wait"] | (data["wait"] | ""),
                            (data["stale"] | false) || (item["stale"] | false));
      row.opened_at = item["attributes"]["opened_at"] | uint32_t{0};
      if (row.result.level == UNKNOWN) ++unknown;
      if (row.result.level != OK) ++issues;
    }
    // Stable ordering within a priority, without temporary heap allocation.
    for (int i = 1; i < count; ++i)
      for (int j = i; j > 0 && rows[j].result.level > rows[j-1].result.level; --j)
        std::swap(rows[j], rows[j-1]);
    draw();
  }

  int pages() const { return slots ? std::max(1, (count + slots - 1) / slots) : 1; }
  void tick(uint32_t now) {
    if (!show_duration || now == clock) return;
    clock = now;
    draw();
  }

  std::string row_value(const Row &row) const {
    std::string value = plugin->text(row.result.key);
    uint32_t minutes;
    if (!show_duration || std::string_view(row.result.key) != "open" ||
        !opening_minutes(row.opened_at, clock, minutes)) return value;

    char elapsed[40];
    if (minutes == 0) snprintf(elapsed, sizeof(elapsed), "<1 %s", plugin->text("duration_min"));
    else if (minutes < 60) snprintf(elapsed, sizeof(elapsed), "%u %s", unsigned(minutes), plugin->text("duration_min"));
    else if (minutes < 1440)
      snprintf(elapsed, sizeof(elapsed), "%u %s", unsigned(minutes / 60), plugin->text("duration_hour"));
    else snprintf(elapsed, sizeof(elapsed), "%u %s", unsigned(minutes / 1440), plugin->text("duration_day"));
    value += " · ";
    value += elapsed;
    return ui::text_width(value, Font::BODY) <= value_width ? value : elapsed;
  }

  void draw() {
    page %= pages();
    Level level = count ? rows[0].result.level : UNKNOWN;
    char indicator[24]{};
    if (details && pages() > 1)
      snprintf(indicator, sizeof(indicator), "%d/%d >", page + 1, pages());
    else if (unknown) {
      snprintf(indicator, sizeof(indicator), "%d/%d OK · %d?", count - issues, count, unknown);
      if (ui::text_width(indicator, Font::BODY) > status_width)
        snprintf(indicator, sizeof(indicator), "%d/%d · %d?", count - issues, count, unknown);
      if (ui::text_width(indicator, Font::BODY) > status_width)
        snprintf(indicator, sizeof(indicator), "%d?", unknown);
    } else if (count) {
      snprintf(indicator, sizeof(indicator), "%d/%d OK", count - issues, count);
    }
    ui::set_text(heading, title.c_str());
    ui::set_text(status, indicator);
    ui::set_color(heading, theme::INK);
    ui::set_tone(status, tones[level], theme::INK);
    ui::set_fill(stripe, tones[level], theme::MUTED);
    const int visible = details || display == Display::ALL ? count :
                        display == Display::ISSUES ? issues : 0;
    std::string message;
    if (!count) message = plugin->text("select");
    else if (!visible) {
      if (!issues) message = plugin->text("ok");
      else if (level == CRITICAL) message = plugin->text("summary_critical");
      else if (level == UNKNOWN) message = plugin->text("summary_unknown");
      else message = plugin->text("summary_note");
    }
    Font font = ui::text_width(message, Font::TITLE) <= width &&
                ui::line_height(Font::TITLE) <= height - line - 2 * gap ? Font::TITLE : Font::BODY;
    ui::set_font(summary, font);
    lv_obj_set_y(summary, std::max(line+2*gap, (height+line+2*gap-ui::line_height(font))/2));
    ui::set_text(summary, message);
    ui::set_tone(summary, tones[level], theme::INK);
    for (int i = 0; i < slots; ++i) {
      int j = page * slots + i;
      ui::set_text(names[i], j < visible ? rows[j].name.c_str() : "");
      ui::set_color(names[i], theme::INK);
      ui::set_text(values[i], j < visible ? row_value(rows[j]) : "");
      if (j < visible) ui::set_tone(values[i], tones[rows[j].result.level], theme::MUTED);
    }
  }
};

class CheckTile : public tessera::Tile {
 public:
  explicit CheckTile(SmartHomeCheck *p) : panel(p) {}
  void create(const tessera::TileContext &c) override {
    tile = c.tile;
    const std::string_view profile = c.options["profile"] | "";
    if (profile == "home") panel.title = panel.plugin->text("profile_home");
    else if (profile == "away") panel.title = panel.plugin->text("profile_away");
    else if (profile == "night") panel.title = panel.plugin->text("profile_night");
    else panel.title = c.name;
    for (int i=0; i<16; ++i) {
      char key[12];
      snprintf(key, sizeof(key), "check%02d", i+1);
      panel.ids[i] = c.options[key] | "";
    }
    const std::string_view display = c.options["display"] | "";
    if (display == "all") panel.display = Display::ALL;
    else if (display == "summary") panel.display = Display::SUMMARY;
    panel.show_duration = c.options["show_duration"] | false;
    const char *selected_script = c.options["script"] | "";
    if (std::string_view(selected_script).substr(0, 7) == "script." && selected_script[7]) script = selected_script;
    panel.create(c.parent, c.width, c.height, false);
  }
  void on_state(JsonObjectConst data) override {
    script_name = data["entities"]["script"]["name"] | script.c_str();
    panel.update(data);
  }
  void on_tick(uint32_t epoch) override { panel.tick(epoch); }
  void on_theme() override { panel.draw(); }
  void on_tap() override {
    // The card reads the choices of the tapped tile from this snapshot.
    std::copy_n(panel.ids, 16, panel.plugin->selected);
    panel.plugin->selected_title = panel.title;
    panel.plugin->selected_script = script;
    panel.plugin->selected_script_name = script_name.empty() ? script : script_name;
    panel.plugin->selected_duration = panel.show_duration;
    tessera::open_card(panel.plugin->plugin_id(), "details", "", tile);
  }
 private:
  Panel panel;
  Text script;
  Text script_name;
  int tile{};
};

static lv_obj_t *button(lv_obj_t *parent, int x, int y, int w, int h, const char *text, bool primary) {
  auto *block = ui::block(parent, primary ? theme::ACCENT : theme::TRACK);
  lv_obj_set_pos(block, x, y);
  lv_obj_set_size(block, w, h);
  ui::takes_taps(block);
  auto *label = ui::label(block, Font::BODY, primary ? theme::ON_ACCENT : theme::INK);
  lv_obj_set_width(label, w);
  lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
  ui::set_text(label, text);
  lv_obj_center(label);
  return block;
}

static void retheme_button(lv_obj_t *block, bool primary) {
  ui::set_fill(block, Tone::NORMAL, primary ? theme::ACCENT : theme::TRACK);
  ui::set_color(lv_obj_get_child(block, 0), primary ? theme::ON_ACCENT : theme::INK);
}

class Details : public tessera::Card {
 public:
  explicit Details(SmartHomeCheck *p) : panel(p) {}
  void open(const tessera::CardContext &c) override {
    std::copy_n(panel.plugin->selected, 16, panel.ids);
    panel.title = panel.plugin->selected_title;
    panel.show_duration = panel.plugin->selected_duration;
    tile = c.tile;
    width = c.width;
    height = c.height;
    if (!panel.plugin->selected_script.empty()) {
      const int button_height = std::max(ui::mm(9), ui::line_height(Font::BODY) + ui::px(8));
      script_y = height - button_height;
      script_button = button(c.parent, 0, script_y, width, button_height, panel.plugin->text("run_script"), false);
    }
    panel.create(c.parent, width, script_button ? script_y - ui::px(4) : height, true);
  }
  void on_state(JsonObjectConst data) override { panel.update(data); }
  void on_tick(uint32_t epoch) override { panel.tick(epoch); }
  void on_theme() override {
    panel.draw();
    if (script_button) retheme_button(script_button, false);
  }
  void on_tap() override {
    const auto point = tessera::tap_point();
    if (script_button && point.x >= 0 && point.x < width && point.y >= script_y && point.y < height) {
      tessera::open_card(panel.plugin->plugin_id(), "script_confirm", "", tile,
                         panel.plugin->text("confirm_script"));
      return;
    }
    ++panel.page;
    panel.draw();
  }
 private:
  Panel panel;
  lv_obj_t *script_button{};
  int tile{}, width{}, height{}, script_y{};
};

class ScriptConfirm : public tessera::Card {
 public:
  explicit ScriptConfirm(SmartHomeCheck *plugin) : plugin_(plugin) {}
  void open(const tessera::CardContext &c) override {
    tile_ = c.tile;
    script_ = plugin_->selected_script;
    width_ = c.width;
    gap_ = ui::px(8);
    key_y_ = ui::line_height(Font::TITLE) + 2 * gap_;
    key_height_ = std::max(ui::mm(9), ui::line_height(Font::BODY) + gap_);
    const int half = (width_ - gap_) / 2;
    message_ = ui::text(c.parent, Font::BODY, theme::INK);
    lv_obj_set_size(message_, width_, key_y_ - gap_);
    ui::set_text(message_, plugin_->selected_script_name.c_str());
    cancel_ = button(c.parent, 0, key_y_, half, key_height_, plugin_->text("cancel"), false);
    run_ = button(c.parent, half + gap_, key_y_, width_ - half - gap_, key_height_, plugin_->text("run"), true);
  }
  void on_theme() override {
    ui::set_color(message_, theme::INK);
    retheme_button(cancel_, false);
    retheme_button(run_, true);
  }
  void on_tap() override {
    const auto point = tessera::tap_point();
    if (finished_ || point.y < key_y_ || point.y >= key_y_ + key_height_ ||
        point.x < 0 || point.x >= width_) return;
    const int half = (width_ - gap_) / 2;
    if (point.x < half) {
      on_back();
      return;
    }
    if (point.x < half + gap_ || script_.empty()) return;
    finished_ = true;
    const bool sent = tessera::action("script.turn_on", script_.c_str());
    ui::set_text(message_, plugin_->text(sent ? "sent" : "send_failed"));
    lv_obj_add_flag(cancel_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(run_, LV_OBJ_FLAG_HIDDEN);
  }
  bool on_back() override {
    tessera::open_card(plugin_->plugin_id(), "details", "", tile_);
    return true;
  }
 private:
  SmartHomeCheck *plugin_;
  Text script_;
  lv_obj_t *message_{}, *cancel_{}, *run_{};
  int tile_{}, width_{}, gap_{}, key_y_{}, key_height_{};
  bool finished_{};
};

void SmartHomeCheck::setup() {
  add_tile("check", [this]() { return new CheckTile(this); });
  add_card("details", [this]() { return new Details(this); });
  add_card("script_confirm", [this]() { return new ScriptConfirm(this); });
}
}
