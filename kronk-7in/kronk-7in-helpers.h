#pragma once
#include <string>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <lvgl.h>

// "3:07" or "1:02:45"
inline std::string fmt_time(float seconds) {
  int t = seconds > 0 ? (int) seconds : 0;
  char b[12];
  if (t >= 3600) snprintf(b, sizeof b, "%d:%02d:%02d", t / 3600, (t / 60) % 60, t % 60);
  else snprintf(b, sizeof b, "%d:%02d", t / 60, t % 60);
  return std::string(b);
}

// A 20-segment bar (volume or brightness): segments up to `level` (0..1) are
// filled with `fill`; the value's digits are printed one per segment from the
// left, dark (`bg`) on filled segments and `fill` on empty ones.
inline void draw_segments(lv_obj_t *const *segs, lv_obj_t *const *digs, float level,
                          uint32_t fill, uint32_t line, uint32_t bg) {
  int val = (int) lroundf((std::isnan(level) ? 0 : level) * 100.0f);
  int filled = (val + 2) / 5;
  char num[8];
  snprintf(num, sizeof num, "%d", val);
  int nd = (int) strlen(num);
  for (int i = 0; i < 20; i++) {
    bool on = i < filled;
    lv_obj_set_style_bg_color(segs[i], lv_color_hex(fill), 0);
    lv_obj_set_style_bg_opa(segs[i], on ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(segs[i], lv_color_hex(on ? fill : line), 0);
    char ch[2] = {i < nd ? num[i] : '\0', '\0'};
    lv_label_set_text(digs[i], ch);
    lv_obj_set_style_text_color(digs[i], lv_color_hex(on ? bg : fill), 0);
  }
}

// Slide a widget vertically to `to_y` over 200 ms; hide it at the end if asked.
inline void slide_y(lv_obj_t *obj, int32_t from_y, int32_t to_y, bool hide_after) {
  lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, obj);
  lv_anim_set_values(&a, from_y, to_y);
  lv_anim_set_duration(&a, 200);
  lv_anim_set_exec_cb(&a, [](void *o, int32_t v) { lv_obj_set_y((lv_obj_t *) o, v); });
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  if (hide_after)
    lv_anim_set_completed_cb(&a, [](lv_anim_t *an) { lv_obj_add_flag((lv_obj_t *) an->var, LV_OBJ_FLAG_HIDDEN); });
  lv_anim_start(&a);
}

// HA sends attribute booleans as "True"/"False".
#define is_muted() (id(ma_muted).state == "True" || id(ma_muted).state == "true" || id(ma_muted).state == "on")

// Button press gate: logs every press by name and ignores a repeat of the same
// button within `window_ms` (a double touch must not skip twice).
#include <map>
#include "esphome/core/log.h"
#include "esphome/core/hal.h"
#include "esphome/core/time.h"
inline bool tap_ok(const char *name, uint32_t window_ms = 1000) {
  static std::map<std::string, uint32_t> last;
  uint32_t now = esphome::millis();
  auto it = last.find(name);
  if (it != last.end() && now - it->second < window_ms) {
    ESP_LOGI("button", "%s (ignored: repeat within %u ms)", name, (unsigned) window_ms);
    return false;
  }
  last[name] = now;
  ESP_LOGI("button", "%s", name);
  return true;
}

// A track is loaded: playing/paused/buffering, or "idle" with a title and a
// length. MA's sendspin players (Voice PE, Satellite1) report "idle" when
// paused, so idle-with-a-track counts as paused.
#define has_track() (                                                              \
    id(ma_state).state == "playing" || id(ma_state).state == "paused" ||           \
    id(ma_state).state == "buffering" ||                                           \
    (id(ma_state).state == "idle" && !id(ma_title).state.empty() &&                \
     !std::isnan(id(ma_duration).state) && id(ma_duration).state > 0))

// Music counts as "playing" only while it's actually playing (or buffering).
// Paused - which sendspin players report as "idle" - is not playing.
#define player_active() (id(ma_state).state == "playing" || id(ma_state).state == "buffering")

// Night window for the screen sleep, e.g. 22..6 (wraps past midnight).
// False until the clock has synced, so the screen never sleeps on a guess.
inline bool in_night(const esphome::ESPTime &t, int start_hour, int end_hour) {
  if (!t.is_valid()) return false;
  return start_hour > end_hour ? (t.hour >= start_hour || t.hour < end_hour)
                               : (t.hour >= start_hour && t.hour < end_hour);
}
