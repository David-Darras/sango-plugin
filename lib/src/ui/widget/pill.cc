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
 * @file pill.cc
 * @brief A rounded button.
 *
 * The declarations are in ui/widget/pill.h.
 */

#include "ui/widget/pill.h"

#include <cmath>

#include "system/native/graphics.h"
#include "ui/widget/texture.h"

namespace ui {
namespace {
constexpr u32 kCapWidth = 16;
constexpr u32 kCapHeight = 32;

// The half of a disc, in white, with a soft edge. The left cap has the disc
// at its right edge, the right cap at its left edge.
Texture* MakeCap(bool is_left) {
  Texture* texture = Texture::Create(kCapWidth, kCapHeight);
  if (texture == nullptr) return nullptr;
  const f32 radius = kCapHeight / 2.0f;
  for (u32 y = 0; y < kCapHeight; y++) {
    for (u32 x = 0; x < kCapWidth; x++) {
      const f32 center_x = is_left ? radius : 0.0f;
      const f32 dx = x + 0.5f - center_x;
      const f32 dy = y + 0.5f - radius;
      f32 alpha = radius - std::sqrt(dx * dx + dy * dy) + 0.5f;
      if (alpha < 0.0f) alpha = 0.0f;
      if (alpha > 1.0f) alpha = 1.0f;
      texture->SetPixel(x, y, 255, 255, 255, static_cast<u8>(alpha * 255.0f));
    }
  }
  texture->Flush();
  return texture;
}

Texture* GetCap(bool is_left) {
  static Texture* caps[2] = {nullptr, nullptr};
  static bool is_tried = false;
  if (!is_tried) {
    is_tried = true;
    caps[0] = MakeCap(true);
    caps[1] = MakeCap(false);
  }
  return caps[is_left ? 0 : 1];
}

// The top half or the bottom half of a disc (a cap of a vertical bar).
Texture* MakeVerticalCap(bool is_top) {
  Texture* texture = Texture::Create(kCapHeight, kCapWidth);
  if (texture == nullptr) return nullptr;
  const f32 radius = kCapHeight / 2.0f;
  for (u32 y = 0; y < kCapWidth; y++) {
    for (u32 x = 0; x < kCapHeight; x++) {
      const f32 center_y = is_top ? radius : 0.0f;
      const f32 dx = x + 0.5f - radius;
      const f32 dy = y + 0.5f - center_y;
      f32 alpha = radius - std::sqrt(dx * dx + dy * dy) + 0.5f;
      if (alpha < 0.0f) alpha = 0.0f;
      if (alpha > 1.0f) alpha = 1.0f;
      texture->SetPixel(x, y, 255, 255, 255, static_cast<u8>(alpha * 255.0f));
    }
  }
  texture->Flush();
  return texture;
}

Texture* GetVerticalCap(bool is_top) {
  static Texture* caps[2] = {nullptr, nullptr};
  static bool is_tried = false;
  if (!is_tried) {
    is_tried = true;
    caps[0] = MakeVerticalCap(true);
    caps[1] = MakeVerticalCap(false);
  }
  return caps[is_top ? 0 : 1];
}
} // namespace

void DrawPill(s32 x, s32 y, s32 width, s32 height, Color color) {
  Texture* left = GetCap(true);
  Texture* right = GetCap(false);
  const s32 cap = height / 2;
  if (left == nullptr || right == nullptr || width < 2 * cap || cap < 2) {
    sys::Graphics::DrawRect(x, y, width, height, color);
    return;
  }
  sys::Graphics::DrawRect(x + cap, y, width - 2 * cap, height, color);
  sys::Graphics::DrawRectWithTexture(x, y, cap, height, color, left);
  sys::Graphics::DrawRectWithTexture(x + width - cap, y, cap, height, color,
                                     right);
}

void DrawVerticalPill(s32 x, s32 y, s32 width, s32 height, Color color) {
  Texture* top = GetVerticalCap(true);
  Texture* bottom = GetVerticalCap(false);
  const s32 cap = width / 2;
  if (top == nullptr || bottom == nullptr || height < 2 * cap || cap < 2) {
    sys::Graphics::DrawRect(x, y, width, height, color);
    return;
  }
  sys::Graphics::DrawRect(x, y + cap, width, height - 2 * cap, color);
  sys::Graphics::DrawRectWithTexture(x, y, width, cap, color, top);
  sys::Graphics::DrawRectWithTexture(x, y + height - cap, width, cap, color,
                                     bottom);
}
} // namespace ui
