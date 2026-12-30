#include "weather_pane.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace esphome::weather_pane {

namespace ui = tessera::ui;
using tessera::Font;

enum Value { TEMPERATURE, HUMIDITY, PRESSURE, WIND };

// The options that replace a value of the weather entity, and where that entity has it.
static constexpr struct {
  const char *option, *attribute, *unit;
} VALUES[] = {{"temperature", "temperature", "temperature_unit"},
              {"humidity", "humidity", nullptr},
              {"pressure", "pressure", "pressure_unit"},
              {"wind", "wind_speed", "wind_speed_unit"}};

// A screen built without pictures (the CYD) leaves the 350 KB of images out of its flash.
#if defined(USE_ESP32) && !defined(SCREEN_PICTURES)
#define PICTURE_OF(image) nullptr
#else
#define PICTURE_OF(image) (&image)
#endif

// Home Assistant's conditions: the picture by day and by night, and Tessera's icon for a screen without pictures.
static constexpr struct {
  const char *condition;
  const Image *day, *night;
  uint32_t icon;
} CONDITIONS[] = {
    {"clear-night", PICTURE_OF(CLEAR_NIGHT), PICTURE_OF(CLEAR_NIGHT), 0xF0594},
    {"cloudy", PICTURE_OF(CLOUDY), PICTURE_OF(CLOUDY), 0xF0590},
    {"exceptional", PICTURE_OF(EXCEPTIONAL), PICTURE_OF(EXCEPTIONAL), 0},
    {"fog", PICTURE_OF(FOG), PICTURE_OF(FOG), 0xF0591},
    {"hail", PICTURE_OF(HAIL), PICTURE_OF(HAIL), 0xF0592},
    {"lightning", PICTURE_OF(LIGHTNING), PICTURE_OF(LIGHTNING), 0xF0593},
    {"lightning-rainy", PICTURE_OF(LIGHTNING_RAINY), PICTURE_OF(LIGHTNING_RAINY), 0xF067E},
    {"partlycloudy", PICTURE_OF(PARTLYCLOUDY_SUN), PICTURE_OF(PARTLYCLOUDY_MOON), 0xF0595},
    {"pouring", PICTURE_OF(POURING), PICTURE_OF(POURING), 0xF0596},
    {"rainy", PICTURE_OF(RAINY), PICTURE_OF(RAINY), 0xF0597},
    {"snowy", PICTURE_OF(SNOWY), PICTURE_OF(SNOWY), 0xF0598},
    {"snowy-rainy", PICTURE_OF(SNOWY_RAINY), PICTURE_OF(SNOWY_RAINY), 0xF067F},
    {"sunny", PICTURE_OF(SUNNY), PICTURE_OF(CLEAR_NIGHT), 0xF0599},
    {"windy", PICTURE_OF(WINDY), PICTURE_OF(WINDY), 0xF059D},
    {"windy-variant", PICTURE_OF(WINDY), PICTURE_OF(WINDY), 0xF059D},
};

static float number_of(JsonVariantConst v) {
  if (v.is<float>()) return v.as<float>();
  const char *text = v | "";
  char *end = nullptr;
  const float n = std::strtof(text, &end);
  return end != text ? n : NAN;
}

static float metres_per_second(const std::string &unit) {
  if (unit == "m/s") return 1.0f;
  if (unit == "km/h") return 1.0f / 3.6f;
  if (unit == "mph" || unit == "mi/h") return 0.44704f;
  if (unit == "kn") return 0.514444f;
  if (unit == "ft/s") return 0.3048f;
  return 0;
}

void WeatherTile::create(const tessera::TileContext &c) {
  width_ = c.width;
  height_ = c.height;
  for (int i = 0; i < LINES; ++i) own_[i] = *(c.options[VALUES[i].option] | "") != '\0';
  const char *unit = c.options["wind_unit"] | "auto";
  if (std::strcmp(unit, "auto") != 0) std::snprintf(wind_unit_, sizeof(wind_unit_), "%s", unit);

  if (ui::pictures()) {
    image_obj_ = lv_image_create(c.parent);
    lv_obj_remove_flag(image_obj_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(image_obj_, LV_OBJ_FLAG_HIDDEN);
  }
  icon_ = ui::label(c.parent, Font::ICON, theme::INK);
  lv_obj_set_style_text_align(icon_, LV_TEXT_ALIGN_CENTER, 0);
  for (auto &line : line_) {
    line = ui::label(c.parent, Font::BODY, theme::INK);
    lv_obj_set_style_text_align(line, LV_TEXT_ALIGN_RIGHT, 0);
  }
  note_ = ui::text(c.parent, Font::BODY, theme::MUTED);
  lv_obj_set_size(note_, width_, LV_SIZE_CONTENT);
  lv_obj_set_style_text_align(note_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(note_, LV_ALIGN_CENTER, 0, 0);
  show_note("choose");
}

void WeatherTile::show_note(const char *key) {
  if (key) ui::set_text(note_, plugin_->text(key));
  lv_obj_set_flag(note_, LV_OBJ_FLAG_HIDDEN, key == nullptr);
  for (auto *line : line_) lv_obj_set_flag(line, LV_OBJ_FLAG_HIDDEN, key != nullptr);
  if (key) {
    lv_obj_add_flag(icon_, LV_OBJ_FLAG_HIDDEN);
    if (image_obj_) lv_obj_add_flag(image_obj_, LV_OBJ_FLAG_HIDDEN);
  }
}

void WeatherTile::on_state(JsonObjectConst data) {
  const char *state = data["state"] | "";
  if (!*state) {
    condition_[0] = '\0';
    show_note("choose");
    return;
  }
  show_note(nullptr);

  JsonObjectConst weather = data["attributes"], entities = data["entities"];
  for (int i = 0; i < LINES; ++i) {
    float value;
    std::string unit;
    if (own_[i]) {
      // The person's own sensor. While it has no value the line says so: never the weather's value in its place.
      JsonObjectConst sensor = entities[VALUES[i].option];
      value = number_of(sensor["state"]);
      unit = sensor["attributes"]["unit_of_measurement"] | "";
    } else {
      value = number_of(weather[VALUES[i].attribute]);
      if (VALUES[i].unit) unit = weather[VALUES[i].unit] | "";
    }
    int decimals = i == TEMPERATURE || i == WIND ? 1 : 0;
    if (i == TEMPERATURE) unit = "°";
    if (i == HUMIDITY) unit = "%";
    if (i == PRESSURE && (unit == "inHg" || unit == "psi")) decimals = 2;
    if (i == WIND && *wind_unit_) {
      const float from = metres_per_second(unit), to = metres_per_second(wind_unit_);
      if (from > 0 && to > 0) {
        value = value * from / to;
        unit = wind_unit_;
      }
    }
    char text[40];
    if (std::isfinite(value)) {
      if (std::fabs(value) < 0.5f * std::pow(10.0f, -decimals)) value = 0;  // never "-0.0"
      std::snprintf(text, sizeof(text), "%.*f%s%s", decimals, value, unit.empty() ? "" : " ", unit.c_str());
    } else {
      std::snprintf(text, sizeof(text), "-%s%s", unit.empty() ? "" : " ", unit.c_str());
    }
    ui::set_text(line_[i], text);
    has_[i] = std::isfinite(value);
  }
  std::snprintf(condition_, sizeof(condition_), "%s", state);
  night_ = std::strcmp(entities["sun"]["state"] | "", "below_horizon") == 0;
  layout();
  paint();
}

// The largest of the screen's fonts that takes four lines and leaves the picture its room.
void WeatherTile::layout() {
  Font font = Font::BODY;
  int widest = 0;
  for (Font f : {Font::VALUE, Font::HEADLINE, Font::BODY_LARGE, Font::BODY}) {
    font = f;
    widest = 0;
    bool covered = true;
    for (auto *line : line_) {
      const char *text = lv_label_get_text(line);
      widest = std::max(widest, ui::text_width(text, f));
      covered = covered && ui::covers(text, f);
    }
    if (covered && LINES * ui::line_height(f) <= height_ && widest <= width_ * 55 / 100) break;
  }
  const int high = ui::line_height(font), w = std::min(width_, widest + 2);
  for (int i = 0; i < LINES; ++i) {
    ui::set_font(line_[i], font);
    lv_obj_set_width(line_[i], w);
    lv_obj_set_pos(line_[i], width_ - w, i * (height_ - high) / (LINES - 1));
  }
  text_w_ = w;
}

void WeatherTile::show_weather(const char *condition, bool night) {
  const Image *image = nullptr;
  uint32_t icon = 0;
  for (const auto &c : CONDITIONS)
    if (std::strcmp(c.condition, condition) == 0) {
      image = night ? c.night : c.day;
      icon = night && std::strcmp(condition, "sunny") == 0 ? 0xF0594 : c.icon;
    }
  const int room = std::max(1, width_ - text_w_ - ui::px(8));
  if (image_obj_ && image) {
    int w, h;
    const bool light = lv_color_luminance(ui::card_color()) > 128;
    Picture::fit(*image, std::min(room, height_ * 3 / 2), height_, w, h);
    if (image != image_ || light != drawn_light_ || w != drawn_w_ || h != drawn_h_) {
      // LVGL keeps no copy of a picture in memory (its image cache is off), so new pixels only need a redraw.
      lv_image_set_src(image_obj_, picture_.draw(*image, w, h, light));
      lv_obj_set_size(image_obj_, w, h);
      lv_obj_invalidate(image_obj_);
      image_ = image;
      drawn_w_ = w;
      drawn_h_ = h;
      drawn_light_ = light;
    }
    lv_obj_set_pos(image_obj_, (room - w) / 2, (height_ - h) / 2);
  }
  const bool pictured = image_obj_ && image;
  if (image_obj_) lv_obj_set_flag(image_obj_, LV_OBJ_FLAG_HIDDEN, !pictured);
  lv_obj_set_flag(icon_, LV_OBJ_FLAG_HIDDEN, pictured);
  if (!pictured) {
    // No picture: Tessera's own icon, or a grey cloud for a condition it has no picture for ("exceptional").
    ui::set_text(icon_, ui::icon(icon ? icon : 0xF0590));
    ui::set_color(icon_, icon ? theme::INK : theme::MUTED);
    const int high = ui::line_height(Font::ICON), w = std::min(room, 2 * high);
    lv_obj_set_width(icon_, w);
    lv_obj_set_pos(icon_, (room - w) / 2, (height_ - high) / 2);
  }
}

void WeatherTile::paint() {
  ui::set_color(note_, theme::MUTED);
  for (int i = 0; i < LINES; ++i) ui::set_color(line_[i], has_[i] ? theme::INK : theme::MUTED);
  if (*condition_) show_weather(condition_, night_);
}

void WeatherTile::on_theme() { paint(); }

void WeatherPane::setup() {
  add_tile("weather", [this]() { return new WeatherTile(this); });
}

}  // namespace esphome::weather_pane
