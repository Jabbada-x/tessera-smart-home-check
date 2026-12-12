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
};
constexpr Tone tones[] = {Tone::GOOD, Tone::BUSY, Tone::NORMAL, Tone::ALERT};

struct Panel {
  SmartHomeCheck *plugin;
  Text ids[16];
  Row rows[16];
  int width{}, height{}, count{}, issues{}, page{}, slots{}, gap{}, line{};
  bool details{};
  lv_obj_t *heading{}, *status{}, *summary{}, *stripe{}, *names[16]{}, *values[16]{};
  Text title;

  explicit Panel(SmartHomeCheck *p) : plugin(p) {}
  void create(lv_obj_t *parent, int w, int h, bool full) {
    details = full;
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
    const int status_width = std::min(w / 3, ui::px(70));
    heading = label(0, 0, w - status_width - gap);
    status = label(w - status_width, 0, status_width);
    lv_obj_set_style_text_align(status, LV_TEXT_ALIGN_RIGHT, 0);
    stripe = ui::block(parent, theme::TRACK);
    lv_obj_set_pos(stripe, 0, line + gap / 2);
    lv_obj_set_size(stripe, w, gap);
    summary = ui::label(parent, Font::TITLE, theme::INK);
    lv_obj_set_width(summary, w);
    lv_obj_set_style_text_align(summary, LV_TEXT_ALIGN_CENTER, 0);
    int right = std::min(w / 2, ui::px(108));
    for (int i = 0; i < slots; ++i) {
      names[i] = label(0, top + i * step, w - right - gap);
      values[i] = label(w - right, top + i * step, right);
      lv_obj_set_style_text_align(values[i], LV_TEXT_ALIGN_RIGHT, 0);
    }
    update(JsonObjectConst{});
  }

  void update(JsonObjectConst data) {
    count = issues = 0;
    for (int i = 0; i < 16; ++i) {
      if (ids[i].empty()) continue;
      char key[12];
      snprintf(key, sizeof(key), "check%02d", i+1);
      auto item = data["entities"][key];
      std::string_view id(ids[i].c_str());
      Row &row = rows[count++];
      row.name = item["name"] | ids[i].c_str();
      if (row.name.empty()) row.name = ids[i];
      row.result = evaluate(id.substr(0, id.find('.')), item["attributes"]["device_class"] | "", item["state"] | "");
      if (row.result.level != OK) ++issues;
    }
    // Stable ordering within a priority, without temporary heap allocation.
    for (int i = 1; i < count; ++i)
      for (int j = i; j > 0 && rows[j].result.level > rows[j-1].result.level; --j)
        std::swap(rows[j], rows[j-1]);
    draw();
  }

  int pages() const { return slots ? std::max(1, (count + slots - 1) / slots) : 1; }
  void draw() {
    page %= pages();
    Level level = count ? rows[0].result.level : UNKNOWN;
    char indicator[24]{};
    if (details && pages() > 1)
      snprintf(indicator, sizeof(indicator), "%d/%d >", page + 1, pages());
    else if (count)
      snprintf(indicator, sizeof(indicator), "%d/%d OK", count - issues, count);
    ui::set_text(heading, title.c_str());
    ui::set_text(status, indicator);
    ui::set_color(heading, theme::INK);
    ui::set_tone(status, tones[level], theme::INK);
    ui::set_fill(stripe, tones[level], theme::MUTED);
    int visible = details ? count : issues;
    char message[96]{};
    if (!count) snprintf(message, sizeof(message), "%s", plugin->text("select"));
    else if (!visible) snprintf(message, sizeof(message), "%s", plugin->text("ok"));
    Font font = ui::text_width(count ? plugin->text("ok") : plugin->text("select"), Font::TITLE) <= width &&
                ui::line_height(Font::TITLE) <= height-line-2*gap ? Font::TITLE : Font::BODY;
    ui::set_font(summary, font);
    lv_obj_set_y(summary, std::max(line+2*gap, (height+line+2*gap-ui::line_height(font))/2));
    ui::set_text(summary, message);
    ui::set_tone(summary, tones[level], theme::INK);
    for (int i = 0; i < slots; ++i) {
      int j = page * slots + i;
      ui::set_text(names[i], j < visible ? rows[j].name.c_str() : "");
      ui::set_color(names[i], theme::INK);
      ui::set_text(values[i], j < visible ? plugin->text(rows[j].result.key) : "");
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
    panel.create(c.parent, c.width, c.height, false);
  }
  void on_state(JsonObjectConst data) override { panel.update(data); }
  void on_theme() override { panel.draw(); }
  void on_tap() override {
    // CardContext has no options. Snapshot the tapped tile's selection.
    std::copy_n(panel.ids, 16, panel.plugin->selected);
    panel.plugin->selected_title = panel.title;
    tessera::open_card(panel.plugin->plugin_id(), "details", "", tile);
  }
 private:
  Panel panel;
  int tile{};
};

class Details : public tessera::Card {
 public:
  explicit Details(SmartHomeCheck *p) : panel(p) {}
  void open(const tessera::CardContext &c) override {
    std::copy_n(panel.plugin->selected, 16, panel.ids);
    panel.title = panel.plugin->selected_title;
    panel.create(c.parent, c.width, c.height, true);
  }
  void on_state(JsonObjectConst data) override { panel.update(data); }
  void on_theme() override { panel.draw(); }
  void on_tap() override { ++panel.page; panel.draw(); }
 private:
  Panel panel;
};

void SmartHomeCheck::setup() {
  add_tile("check", [this]() { return new CheckTile(this); });
  add_card("details", [this]() { return new Details(this); });
}
}
