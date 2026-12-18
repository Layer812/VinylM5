// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Layer812
#pragma once
#include <cstdint>
#include <cstdlib>

namespace vinyl {
// Invisible +/- tap areas live inside the 94px record label. Preserve
// legacy upper/lower label taps and exclude the spindle and scratch grooves.
class LabelVolumeGesture {
public:
  enum class Action : uint8_t { None, Up, Down };
  Action update(bool pressed, int x, int y, uint32_t now_ms, int cx, int cy) {
    if (pressed && !was_pressed_) {
      was_pressed_ = true;
      down_ms_ = now_ms;
      start_x_ = x;
      start_y_ = y;
      const int dx=x-cx, dy=y-cy;
      const int rr=dx*dx+dy*dy;
      const bool label_ring = rr>=34*34 && rr<=94*94;
      const bool right_button = dx>=38 && dx<=92 && std::abs(dy)<=28;
      const bool left_button = dx<=-38 && dx>=-92 && std::abs(dy)<=28;
      action_ = label_ring && right_button ? Action::Up :
                label_ring && left_button ? Action::Down :
                label_ring && dy<=-15 ? Action::Up :
                label_ring && dy>=15 ? Action::Down : Action::None;
    } else if (pressed && was_pressed_ && action_ != Action::None) {
      // Permit natural stationary touch jitter; a deliberate scratch cancels.
      if (std::abs(x-start_x_) > 24 || std::abs(y-start_y_) > 24 ||
          uint32_t(now_ms-down_ms_) > 420) action_ = Action::None;
    } else if (!pressed && was_pressed_) {
      was_pressed_ = false;
      const Action accepted = uint32_t(now_ms-down_ms_)<=420 ? action_ : Action::None;
      action_ = Action::None;
      return accepted;
    }
    return Action::None;
  }
private:
  bool was_pressed_ = false;
  Action action_ = Action::None;
  int start_x_ = 0, start_y_ = 0;
  uint32_t down_ms_ = 0;
};
} // namespace vinyl
