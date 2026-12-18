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
 * @file theme.h
 * @brief The colors, the sounds and the buttons of the menu.
 */

#pragma once

#include "common.h"
#include "ui/button_glyph.h"
#include "system/native/graphics.h"
#include "system/native/sound.h"

namespace ui {
/// The colors, the sounds and the buttons of the menu. The page Menu Settings
/// changes them. The menu has two looks, Light and Dark, with the same blue.
struct Theme {
  MAKE_SINGLETON(Theme)
  /// The colors of the look. They change with SetDark().
  Color background_color = Color{0.965f, 0.969f, 0.988f, 1};
  Color unselected_text_color = Color{0.11f, 0.125f, 0.188f, 1};
  Color selected_text_color = Color{0.31f, 0.275f, 0.898f, 1};
  /// true: the Dark look. false: the Light look.
  bool is_dark = false;

  // The numbers are places in the list "Sound Effect" of the page Sound:
  // System 1, System 2, Decide 4, System 68 and System 4.
  u16 open_sound = 18;
  u16 close_sound = 19;
  u16 confirm_sound = 102;
  u16 next_sound = 98;
  u16 error_sound = 21;

  /// The buttons that open the menu: the index of GetKeyNames(). Key 1 is
  /// never None. 0 (None) in the two others means "not used".
  u8 keys[3] = {kStartKey, 0, 0};

  bool sounds = true; ///< Plays the sounds of the menu.
  /// The frames that Up / Down or Left / Right stay pressed before the menu
  /// moves faster.
  u8 fast_delay = 45;

  /// The index of START in GetKeyNames().
  static constexpr u8 kStartKey = 13;

  /// Plays a sound of the menu, when Theme::sounds is on.
  void Play(u16 sound) const {
    if (sounds) sys::Sound::PlaySoundEffect(sound);
  }

  /// Takes every setting back to its first value (keep it in step with the
  /// values above).
  void Reset() {
    SetDark(false);
    open_sound = 18;
    close_sound = 19;
    confirm_sound = 102;
    next_sound = 98;
    error_sound = 21;
    keys[0] = kStartKey;
    keys[1] = keys[2] = 0;
    sounds = true;
    fast_delay = 45;
  }

  /// Chooses the Dark look or the Light look. The selected text keeps the same
  /// blue in both.
  void SetDark(bool dark) {
    is_dark = dark;
    selected_text_color = Color{0.31f, 0.275f, 0.898f, 1};
    if (dark) {
      background_color = Color{0.07f, 0.08f, 0.13f, 1};
      unselected_text_color = Color{0.9f, 0.91f, 0.96f, 1};
    } else {
      background_color = Color{0.965f, 0.969f, 0.988f, 1};
      unselected_text_color = Color{0.11f, 0.125f, 0.188f, 1};
    }
  }
};
/// The names of the buttons of Theme::keys. The index is the value of the key.
constexpr u32 kKeyNameCount = 14;
inline const c8** GetKeyNames() {
  static const c8* names[kKeyNameCount] = {
      "None", "Left", "Right", "Up", "Down", "A", "B", "X", "Y", "L", "R",
      "ZL", "ZR", "START"};
  return names;
}

/// Draws a text of the menu.
inline void DrawMenuText(s32 x, s32 y, const c16* text, Color color) {
  // {A}, {B}, {X}, {Y}, {L} and {R} become the symbols of the buttons.
  c16 expanded[160];
  text = ExpandButtons(text, expanded, SIZE(expanded));
  sys::Graphics::DrawText(x, y, text, color);
}
} // namespace ui
