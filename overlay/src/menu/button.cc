/*
 * Copyright (C) 2026  David Darras
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

/**
 * @file button.cc
 * @brief A touch button of the bottom screen.
 *
 * The declarations are in ui/widget/button.h.
 */

#include "ui/widget/button.h"

#include "system/native/graphics.h"
#include "system/native/touch_screen.h"
#include "ui/theme.h"
#include "ui/widget/pill.h"

namespace ui {
Button::Button() : x_(0), width_(0), y_(0), state_(kIdle), height_(0) {
}

void Button::Initialize(u32 x, u32 y, u32 width, u32 height) {
  x_ = x;
  y_ = y;
  width_ = width;
  height_ = height;
  state_ = kIdle;
}

void Button::Draw(const c16* label, u32 offset_x, u32 offset_y) const {
  auto& theme = Theme::GetInstance();
  Color foreground_color = theme.unselected_text_color;
  if (IsDown()) foreground_color = theme.selected_text_color;

  sys::Graphics::DrawText(x_ + offset_x, y_ + offset_y, label, foreground_color);
}

void Button::DrawBox(const c16* label, u32 text_y) const {
  auto& theme = Theme::GetInstance();
  const bool is_down = IsDown();
  Color fill = is_down ? theme.selected_text_color : theme.unselected_text_color;
  fill.a = is_down ? 0.7f : 0.15f;
  DrawPill(x_, y_, width_, height_, fill);
  const s32 text_width = sys::Graphics::GetTextWidth(label);
  sys::Graphics::DrawText(x_ + (static_cast<s32>(width_) - text_width) / 2,
                          y_ + text_y, label, theme.unselected_text_color);
}

bool Button::IsDown() const {
  sys::TouchScreen& touch_screen = sys::TouchScreen::GetInstance();

  if (!touch_screen.IsDown()) return false;

  const s32 x = touch_screen.GetX();
  const s32 y = touch_screen.GetY();

  return (x >= x_ && x <= x_ + width_ && y >= y_ && y <= y_ + height_);
}

bool Button::IsReleased() const { return state_ == kReleased; }

void Button::Update() {
  sys::TouchScreen& ts = sys::TouchScreen::GetInstance();
  const s32 x = ts.GetX();
  const s32 y = ts.GetY();
  const bool is_down = ts.IsDown();

  switch (state_) {
    case kIdle:
      if (is_down && x >= x_ && x <= x_ + width_ && y >= y_ &&
          y <= y_ + height_) {
        state_ = kHold;
      }
      break;

    case kHold:
      if (!is_down) {
        state_ = kReleased;
      }
      break;

    case kReleased:
      state_ = kIdle;
      break;

    default:
      break;
  }
}
} // namespace ui
