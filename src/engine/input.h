#pragma once

#include <cstdint>

#include "../platform/platform.h"

namespace engine {

// poll() a ogni giro del loop, update() a ogni tick. Le pressioni arrivate tra due tick
// restano in sospeso fino al tick dopo, altrimenti un tocco breve andrebbe perso.
class Input {
 public:
  static constexpr uint32_t kDebounceMs = 5;
  // Il touch resistivo, col dito fermo, perde il contatto per qualche millisecondo: uno stacco
  // vale solo se dura di più, altrimenti ogni tremolio sembrerebbe un tocco nuovo.
  static constexpr uint32_t kTouchReleaseMs = 80;

  void poll(uint32_t now_ms) {
    poll_buttons(now_ms);

    // Il touch resistivo rimbalza come un tasto; il punto è quello letto a contatto stabile.
    int x = 0, y = 0;
    const bool down = platform::touch(x, y);
    if (down != touch_candidate_) {
      touch_candidate_ = down;
      touch_since_ms_ = now_ms;
    } else if (down != touch_stable_ && now_ms - touch_since_ms_ >= (down ? kDebounceMs : kTouchReleaseMs)) {
      if (down) {
        pending_tap_ = true;
        pending_tap_x_ = x;
        pending_tap_y_ = y;
      }
      touch_stable_ = down;
    }
    if (touch_stable_ && down) {
      touch_now_x_ = x;
      touch_now_y_ = y;
    }
  }

  // Anche fra una fascia e l'altra del disegno: sulla scheda un fotogramma dura più di un tocco
  // veloce, e leggendo solo a inizio fotogramma più pressioni diventerebbero una.
  void poll_buttons(uint32_t now_ms) {
    const uint8_t raw = platform::buttons();
    if (raw != candidate_) {
      candidate_ = raw;
      candidate_since_ms_ = now_ms;
    } else if (raw != stable_ && now_ms - candidate_since_ms_ >= kDebounceMs) {
      pending_presses_ |= raw & ~stable_;
      stable_ = raw;
    }
  }

  void update() {
    held_ = stable_;
    presses_ = pending_presses_;
    pending_presses_ = 0;
    tapped_ = pending_tap_;
    tap_x_ = pending_tap_x_;
    tap_y_ = pending_tap_y_;
    pending_tap_ = false;
    touching_ = touch_stable_;
    touch_x_ = touch_now_x_;
    touch_y_ = touch_now_y_;
  }

  bool held(platform::Button b) const { return held_ & b; }
  bool pressed(platform::Button b) const { return presses_ & b; }
  Input with_press(platform::Button button) const {
    Input result = *this;
    result.presses_ |= button;
    return result;
  }
  // Un tocco del pennino in questo tick, come pressed(): uno per appoggio.
  bool tapped(int& x, int& y) const {
    x = tap_x_;
    y = tap_y_;
    return tapped_;
  }
  // Il dito (o il pennino) appoggiato in questo tick, con il punto in cui si trova adesso.
  bool touching(int& x, int& y) const {
    x = touch_x_;
    y = touch_y_;
    return touching_;
  }

 private:
  uint8_t candidate_ = 0;
  uint32_t candidate_since_ms_ = 0;
  uint8_t stable_ = 0;
  uint8_t pending_presses_ = 0;
  uint8_t held_ = 0;
  uint8_t presses_ = 0;
  bool touch_candidate_ = false;
  uint32_t touch_since_ms_ = 0;
  bool touch_stable_ = false;
  bool pending_tap_ = false;
  int pending_tap_x_ = 0;
  int pending_tap_y_ = 0;
  bool tapped_ = false;
  int tap_x_ = 0;
  int tap_y_ = 0;
  int touch_now_x_ = 0;
  int touch_now_y_ = 0;
  bool touching_ = false;
  int touch_x_ = 0;
  int touch_y_ = 0;
};

}  // namespace engine
