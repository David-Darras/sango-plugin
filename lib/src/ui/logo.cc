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
 * @file logo.cc
 * @brief The logo of Sango Studio, drawn by the plugin.
 *
 * The declarations are in ui/logo.h.
 */

#include "ui/logo.h"

#include "system/native/graphics.h"
#include "ui/widget/texture.h"

#include "ui/data/logo.inc"

namespace ui {
namespace {
// Makes the texture, the first time only. Null when there is no memory.
Texture* GetLogoTexture() {
  static Texture* texture = nullptr;
  static bool is_tried = false;
  if (is_tried) return texture;
  is_tried = true;

  texture = Texture::Create(kLogoSize, kLogoSize);
  if (texture == nullptr) return nullptr;
  for (u32 y = 0; y < kLogoSize; y++) {
    for (u32 x = 0; x < kLogoSize; x++) {
      const u16 pixel = kLogoPixels[y * kLogoSize + x];
      // 4 bits to 8 bits: 0xF becomes 0xFF.
      texture->SetPixel(x, y, (pixel >> 12) * 17, ((pixel >> 8) & 0xF) * 17,
                        ((pixel >> 4) & 0xF) * 17, (pixel & 0xF) * 17);
    }
  }
  texture->Flush();
  return texture;
}
} // namespace

void DrawLogo(s32 x, s32 y, s32 size, f32 opacity) {
  Texture* texture = GetLogoTexture();
  if (texture == nullptr) return;
  sys::Graphics::DrawRectWithTexture(x, y, size, size,
                                     Color(1, 1, 1, opacity), texture);
}
} // namespace ui
