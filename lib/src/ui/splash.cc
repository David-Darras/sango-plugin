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
 * @file splash.cc
 * @brief The splash screen of the plugin.
 *
 * The declarations are in ui/splash.h.
 */

#include "ui/splash.h"

#include <cstring>

#include "core/utils.h"
#include "system/native/graphics.h"
#include "ui/logo.h"
#include "ui/rom_info.h"
#include "ui/theme.h"

namespace ui {
namespace {
// The last frames fade out.
constexpr u32 kFadeFrames = 30;
// The logo, in pixels of the top screen (400 x 240).
constexpr s32 kLogoSide = 60;
constexpr s32 kLogoTop = 8;

// Draws a text at the center of the top screen. The texts of the top screen
// use a space of 512 x 256.
void DrawCentered(s32 y, f32 scale, const c16* text, Color color) {
  sys::Graphics::SetTextScale(scale, scale);
  const s32 x = (512 - sys::Graphics::GetTextWidth(text)) / 2;
  sys::Graphics::DrawText(x, y, text, color);
}
} // namespace

void Splash::DrawTop() {
  static u32 frame = 0;
  if (frame >= kFrames) return;
  frame++;

  f32 fade = 1.0f;
  if (kFrames - frame < kFadeFrames) {
    fade = static_cast<f32>(kFrames - frame) / kFadeFrames;
  }

  const Theme& theme = Theme::GetInstance();
  Color background = theme.background_color;
  background.a *= fade;
  sys::Graphics::FillScreen(background);
  DrawLogo((400 - kLogoSide) / 2, kLogoTop, kLogoSide, fade);

  Color title = theme.selected_text_color;
  title.a *= fade;
  Color text = theme.unselected_text_color;
  text.a *= fade;

  c16 line[96];
  if (RomInfo::HasName()) {
    // The ROM has its own credits. The plugin is a small line at the bottom.
    core::Utils::Format(line, u"%s", RomInfo::GetName());
    DrawCentered(88, 1.1f, line, title);
    if (RomInfo::GetVersion()[0] != '\0') {
      core::Utils::Format(line, u"Version %s", RomInfo::GetVersion());
      DrawCentered(124, 0.6f, line, text);
    }
    s32 y = 146;
    if (RomInfo::GetAuthor()[0] != '\0') {
      core::Utils::Format(line, u"by %s", RomInfo::GetAuthor());
      DrawCentered(y, 0.6f, line, title);
      y += 18;
    }
    for (u32 i = 0; i < RomInfo::GetCreditCount(); i++) {
      core::Utils::Format(line, u"%s", RomInfo::GetCredit(i));
      DrawCentered(y, 0.5f, line, text);
      y += 15;
    }
  } else {
    // The name in Japanese, small, above the name of the plugin: Sango (ORAS)
    // or Kujira (XY).
#ifdef GAME_XY
    static const c16 kJapaneseName[] = {0x300E, 0x304F, 0x3058, 0x3089, 0x300F, 0};
#else
    static const c16 kJapaneseName[] = {0x300E, 0x3055, 0x3093, 0x3054, 0x300F, 0};
#endif
    DrawCentered(76, 0.5f, kJapaneseName, text);

    core::Utils::Format(line, u"%s Plugin", PLUGIN_NAME);
    DrawCentered(95, 1.1f, line, title);
    core::Utils::Format(line, u"Version %s", PLUGIN_VERSION);
    DrawCentered(135, 0.6f, line, text);
    core::Utils::Format(line, u"Build %s  %s", __DATE__, __TIME__);
    DrawCentered(157, 0.5f, line, text);
    core::Utils::Format(line, u"by %s", PLUGIN_CREATOR);
    DrawCentered(178, 0.6f, line, title);
  }

  // The buttons that open the menu (START when no key is set).
  c8 keys[64] = "";
  const c8** names = GetKeyNames();
  for (u32 i = 0; i < SIZE(theme.keys) && theme.keys[i] != 0; i++) {
    if (theme.keys[i] >= kKeyNameCount) continue;
    if (keys[0] != '\0') strncat(keys, " + ", sizeof(keys) - strlen(keys) - 1);
    strncat(keys, names[theme.keys[i]], sizeof(keys) - strlen(keys) - 1);
  }
  if (keys[0] == '\0') strcpy(keys, "START");
  if (!RomInfo::IsMenuDisabled()) {
    core::Utils::Format(line, u"Press %s to open the menu", keys);
    DrawCentered(RomInfo::HasName() ? 214 : 208, 0.6f, line, text);
  }
  if (RomInfo::HasName()) {
    // The ROM is made with Sango Studio and runs with the plugin.
    core::Utils::Format(line, u"Made with Sango Studio");
    DrawCentered(226, 0.45f, line, text);
    core::Utils::Format(line, u"Runs on %s Plugin %s by %s", PLUGIN_NAME,
                        PLUGIN_VERSION, PLUGIN_CREATOR);
    DrawCentered(239, 0.45f, line, title);
  }
}
} // namespace ui
