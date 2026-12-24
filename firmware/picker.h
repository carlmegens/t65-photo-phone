// Helpers for the kid phone screen (t65-photo-phone.yaml).
// The phonebook comes from Home Assistant (sensor.voip_phonebook, roster_json);
// this file extracts the names and puts the faces on screen.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "esphome/components/contact_photos/contact_photos.h"

#include "esp_heap_caps.h"
#include "esp_memory_utils.h"
#include "esp_timer.h"

namespace picker {

static const int FACE = 288;      // face diameter in pixels (ContactPhotos::SMALL)
static const int SCREEN = 466;       // tile size along the swipe = screen size
static const size_t MAX_CONTACTS = 12;

// The photos from Home Assistant; set in on_boot in t65-photo-phone.yaml.
// (Not an ESPHome global: main.cpp declares those before this file.)
// A contact without a photo gets a circle with its initial.
inline esphome::contact_photos::ContactPhotos *&ha_photos() {
  static esphome::contact_photos::ContactPhotos *source = nullptr;
  return source;
}

// Drawing statistics: frames per second, and how long drawing and sending to the
// display take. Logged every second while something moves.
struct Stats {
  uint32_t frames;
  int64_t render_us;  // drawing + sending
  int64_t send_us;  // sending only
  int64_t render_start;
  int64_t send_start;
};
inline Stats &stats() {
  static Stats m{};
  return m;
}
inline void on_draw_event(lv_event_t *e) {
  Stats &m = stats();
  const int64_t now = esp_timer_get_time();
  switch (lv_event_get_code(e)) {
    case LV_EVENT_RENDER_START:
      m.render_start = now;
      break;
    case LV_EVENT_FLUSH_START:
      m.send_start = now;
      break;
    case LV_EVENT_FLUSH_FINISH:
      m.send_us += now - m.send_start;
      break;
    case LV_EVENT_RENDER_READY:
      m.render_us += now - m.render_start;
      m.frames++;
      break;
    default:
      break;
  }
}
// Logs the free internal memory and where the draw buffer lives.
// Useful when choosing an LVGL buffer_size.
inline void log_memory(lv_display_t *d) {
  lv_draw_buf_t *buf = lv_display_get_buf_active(d);
  const bool is_internal = buf != nullptr && esp_ptr_internal(buf->data);
  ESP_LOGI("picker", "Memory: internal free %u KB, largest DMA block %u KB, draw buffer %u KB in %s",
           (unsigned) (heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
           (unsigned) (heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024),
           (unsigned) (buf != nullptr ? buf->data_size / 1024 : 0), is_internal ? "internal RAM" : "PSRAM");
}

// Call from the 1 s interval.
inline void log_stats() {
  static bool registered = false;
  if (!registered) {
    lv_display_t *d = lv_display_get_default();
    if (d == nullptr)
      return;
    lv_display_add_event_cb(d, on_draw_event, LV_EVENT_ALL, nullptr);
    registered = true;
  }
  static uint32_t seconds = 0;
  if (++seconds % 600 == 30)  // after 30 s (the log is connected by then), then every 10 minutes
    log_memory(lv_display_get_default());
  Stats &m = stats();
  if (m.frames >= 5) {  // ignores the blinking ring of an incoming call
    ESP_LOGI("picker", "Frames: %u per second, drawing %.1f ms, sending %.1f ms per frame", (unsigned) m.frames,
             (m.render_us - m.send_us) / 1000.0 / m.frames, m.send_us / 1000.0 / m.frames);
  }
  m.frames = 0;
  m.render_us = 0;
  m.send_us = 0;
}

// Reads the plain contacts from roster_json, in phonebook order.
// Phones and automations ("Kid picks") are skipped.
// Returns false on broken JSON; names is left unchanged in that case.
inline bool read_contacts(const std::string &json, std::vector<std::string> &names) {
  JsonDocument doc = esphome::json::parse_json(json);
  JsonArray list = doc["contacts"].as<JsonArray>();
  if (list.isNull())
    return false;
  std::vector<std::string> updated;
  for (JsonObject c : list) {
    const char *kind = c["metadata"]["endpoint_kind"] | "";
    bool enabled = c["enabled"] | true;
    const char *name = c["name"] | "";
    if (!enabled || strcmp(kind, "contact") != 0 || name[0] == '\0')
      continue;
    updated.emplace_back(name);
    if (updated.size() >= MAX_CONTACTS)
      break;
  }
  names = std::move(updated);
  return true;
}

// Initial for a contact without a photo ("Anna Example" -> 'A').
inline char initial_of(const std::string &name) {
  for (char c : name) {
    if (c >= 'a' && c <= 'z')
      return c - 'a' + 'A';
    if (c >= 'A' && c <= 'Z')
      return c;
  }
  return '?';
}

inline uint32_t color_for(int index) {
  static const uint32_t colors[] = {0x3B82F6, 0xA855F7, 0xF97316, 0x14B8A6, 0xEC4899, 0x84CC16, 0xEAB308};
  return colors[index % 7];
}

// Puts a round face of size x size in parent: the photo if there is one, otherwise a
// colored circle with the initial. Not clickable: the tap goes to the tile below.
inline lv_obj_t *make_face(lv_obj_t *parent, const std::string &name, const lv_image_dsc_t *photo, int index,
                              const lv_font_t *letter_font_ptr, int size) {
  if (photo != nullptr) {
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, photo);
    lv_obj_set_flag(img, LV_OBJ_FLAG_CLICKABLE, false);
    return img;
  }
  lv_obj_t *circle = lv_obj_create(parent);
  lv_obj_remove_style_all(circle);
  lv_obj_set_size(circle, size, size);
  lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(circle, lv_color_hex(color_for(index)), 0);
  lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);
  lv_obj_set_flag(circle, LV_OBJ_FLAG_CLICKABLE, false);
  lv_obj_set_flag(circle, LV_OBJ_FLAG_SCROLLABLE, false);
  lv_obj_t *letter = lv_label_create(circle);
  char text[2] = {initial_of(name), '\0'};
  lv_label_set_text(letter, text);
  lv_obj_set_style_text_font(letter, letter_font_ptr, 0);
  lv_obj_set_style_text_color(letter, lv_color_white(), 0);
  // Screen is mounted clockwise: turn the letter back counterclockwise (like the photos).
  lv_obj_set_style_transform_pivot_x(letter, lv_pct(50), 0);
  lv_obj_set_style_transform_pivot_y(letter, lv_pct(50), 0);
  lv_obj_set_style_transform_rotation(letter, 2700, 0);
  lv_obj_center(letter);
  return circle;
}

// Shows the face for a name full screen in box (the call page).
// A name that is not in the phonebook still gets a fixed color.
inline void show_face(lv_obj_t *box, const std::string &name, const std::vector<std::string> &names,
                         const lv_font_t *letter_font_ptr) {
  int index = name.size();
  for (size_t i = 0; i < names.size(); i++) {
    if (names[i] == name)
      index = i;
  }
  lv_obj_clean(box);  // first: there is only one full-screen photo at a time
  // A phone called "Anna" is not among the contacts and gets the photo of "Anna mobile".
  const bool unknown = std::find(names.begin(), names.end(), name) == names.end();
  const lv_image_dsc_t *photo = ha_photos() != nullptr ? ha_photos()->large(name, unknown) : nullptr;
  lv_obj_center(make_face(box, name, photo, index, letter_font_ptr, SCREEN));
}

// Snap after release. By default LVGL glides to the tile in 400 ms with ease-out.
// This uses 260 ms with a steep start and a soft landing, like
// cubic-bezier(0.16, 1, 0.3, 1).
inline int32_t snap_path(const lv_anim_t *a) {
  const int32_t t = lv_map(a->act_time, 0, a->duration, 0, LV_BEZIER_VAL_MAX);
  const int32_t step = lv_cubic_bezier(t, LV_BEZIER_VAL_FLOAT(0.16), LV_BEZIER_VAL_FLOAT(1),
                                       LV_BEZIER_VAL_FLOAT(0.3), LV_BEZIER_VAL_FLOAT(1));
  return a->start_value + ((step * (a->end_value - a->start_value)) >> LV_BEZIER_VAL_SHIFT);
}
inline void on_scroll_begin(lv_event_t *e) {
  // No animation (nullptr) means a finger is dragging: leave that 1:1.
  auto *a = static_cast<lv_anim_t *>(lv_event_get_param(e));
  if (a == nullptr)
    return;
  lv_anim_set_duration(a, 260);
  lv_anim_set_path_cb(a, snap_path);
}
inline void setup_snap(lv_obj_t *tv) {
  static bool done = false;  // build_tiles can run again; the callback is on the tileview itself
  if (done)
    return;
  lv_obj_add_event_cb(tv, on_scroll_begin, LV_EVENT_SCROLL_BEGIN, nullptr);
  done = true;
}

// Rebuilds the picker tiles.
// The screen is mounted a quarter turn clockwise. The panel refreshes row by row, so
// the seams between the draw strips then run from top to bottom for the user.
// Chip top = right for the user, chip bottom = left, chip right = bottom. A left-right
// swipe is therefore vertical for the chip, and the photos are rotated a quarter
// turn counterclockwise.
// Rows: 0 = copy of the first contact, 1..n = contact n-1 .. 0, n+1 = copy of the last
// one. This way the next contact comes in from the right.
// Returns the row of the first contact.
inline int row_to_contact(int row, int n) { return n > 1 ? ((n - row) % n + n) % n : 0; }

inline int build_tiles(lv_obj_t *tv, const std::vector<std::string> &names,
                       const lv_font_t *letter_font_ptr, lv_event_cb_t on_tap) {
  lv_obj_clean(tv);
  setup_snap(tv);
  const int n = names.size();
  if (n == 0) {
    lv_obj_t *tile = lv_tileview_add_tile(tv, 0, 0, LV_DIR_NONE);
    lv_obj_t *text = lv_label_create(tile);
    lv_label_set_text(text, "No contacts");
    lv_obj_set_style_text_color(text, lv_color_white(), 0);
    lv_obj_center(text);
    lv_tileview_set_tile_by_index(tv, 0, 0, LV_ANIM_OFF);
    return 0;
  }
  auto make_tile = [&](int row) {
    const int index = row_to_contact(row, n);
    lv_obj_t *tile = lv_tileview_add_tile(tv, 0, row, LV_DIR_VER);
    const lv_image_dsc_t *photo = ha_photos() != nullptr ? ha_photos()->small(names[index]) : nullptr;
    lv_obj_t *face = make_face(tile, names[index], photo, index, letter_font_ptr, FACE);
    lv_obj_center(face);  // the tileview itself is at x 52 (52 px from the top for the user)
    lv_obj_set_flag(tile, LV_OBJ_FLAG_CLICKABLE, true);
    lv_obj_add_event_cb(tile, on_tap, LV_EVENT_CLICKED, reinterpret_cast<void *>(static_cast<intptr_t>(index)));
  };
  if (n == 1) {
    make_tile(0);
    lv_tileview_set_tile_by_index(tv, 0, 0, LV_ANIM_OFF);
    return 0;
  }
  for (int row = 0; row <= n + 1; row++)
    make_tile(row);
  lv_tileview_set_tile_by_index(tv, 0, n, LV_ANIM_OFF);
  return n;
}

}  // namespace picker
