#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"
#include "picture.h"
#include <string>

namespace esphome::weather_pane {

class WeatherPane : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
};

// The weather's picture on the left; temperature, humidity, pressure and wind under each other on the right.
class WeatherTile : public tessera::Tile {
 public:
  explicit WeatherTile(const tessera::Plugin *plugin) : plugin_(plugin) {}
  void create(const tessera::TileContext &c) override;
  void on_state(JsonObjectConst data) override;
  void on_theme() override;

 private:
  static constexpr int LINES = 4;

  void show_note(const char *key);
  void show_weather(const char *condition, bool night);
  void layout();
  void paint();

  const tessera::Plugin *plugin_;
  int width_ = 0, height_ = 0;
  bool night_ = false;
  bool has_[LINES] = {};       // whether the value is known now
  char condition_[24] = {};    // "" until a weather entity is chosen
  bool own_[LINES] = {};       // a sensor of the person's own was chosen for this value
  char wind_unit_[8] = {};     // "" for the unit Home Assistant gives
  const Image *image_{};       // what the picture shows
  int drawn_w_ = 0, drawn_h_ = 0;
  int text_w_ = 0;             // the room the values take on the right
  bool drawn_light_ = false;
  Picture picture_;
  lv_obj_t *image_obj_{}, *icon_{}, *note_{};
  lv_obj_t *line_[LINES] = {};
};

}  // namespace esphome::weather_pane
