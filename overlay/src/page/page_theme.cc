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
 * @file page_theme.cc
 * @brief The menu page of the theme of the plugin: the look (Light or Dark),
 *        the sounds and the buttons that open the menu.
 */

#include "core/patch/game_speed.h"
#include "ui/main_application.h"
#include "core/data_folder.h"
#include "ui/page/enum_names.h"

namespace ui {
// Puts the colors of the look in the theme after a change.
static void ApplyLook(void*) {
  auto& theme = Theme::GetInstance();
  theme.SetDark(theme.is_dark);
}

// The look and the behavior of the menu.
static void LoadThemeMenuPage(MainApplication& app, void* args) {
  auto& theme = Theme::GetInstance();
  app.OnChange(ApplyLook);
  app.Add("Dark Mode", theme.is_dark)
      .WithDescription("Off: the Light look. On: the Dark look. The menu "
                       "saves it in " SANGO_DATA_TEXT("menu.ini") " when it "
                       "closes.")
      .Add("Fast Scroll Delay", theme.fast_delay)
      .WithBounds(5, 120)
      .WithDescription("The frames (60 = 1 second) that a held button waits "
                       "before the menu moves faster.")
      .Add("Freeze The Game In The Menu",
           core::GameSpeed::GetInstance().freeze_in_menu);
}

// The buttons that open the menu.
static void LoadThemeButtonPage(MainApplication& app, void* args) {
  auto& theme = Theme::GetInstance();
  const c8** KEYS = GetKeyNames();
  app.Add("Key 1", theme.keys[0])
      .WithDescription("The buttons that open the menu. Key 1 is never None. "
                       "ZL and ZR do not exist on a standard 3DS.")
      .WithArray(KEYS, kKeyNameCount)
      .WithBounds(1, kKeyNameCount - 1)
      .Add("Key 2", theme.keys[1])
      .WithArray(KEYS, kKeyNameCount)
      .Add("Key 3", theme.keys[2])
      .WithArray(KEYS, kKeyNameCount);
}

// The sound effects of the menu.
static void LoadThemeSoundsPage(MainApplication& app, void* args) {
  auto& theme = Theme::GetInstance();
  app.Add("Menu Sounds", theme.sounds)
      .Add("Open Plugin Sound Effect", theme.open_sound)
#ifndef GAME_XY
      .WithArray(kSoundEffectNames, SIZE(kSoundEffectNames))
#endif
      .Add("Close Plugin Sound Effect", theme.close_sound)
#ifndef GAME_XY
      .WithArray(kSoundEffectNames, SIZE(kSoundEffectNames))
#endif
      .Add("Confirm Sound Effect", theme.confirm_sound)
#ifndef GAME_XY
      .WithArray(kSoundEffectNames, SIZE(kSoundEffectNames))
#endif
      .Add("Next Sound Effect", theme.next_sound)
#ifndef GAME_XY
      .WithArray(kSoundEffectNames, SIZE(kSoundEffectNames))
#endif
      .Add("Error Sound Effect", theme.error_sound)
#ifndef GAME_XY
      .WithArray(kSoundEffectNames, SIZE(kSoundEffectNames))
#endif
      ;
}

void LoadThemePage(MainApplication& app, void* args) {
  app.AsPie()
     .Add("Look", LoadThemeMenuPage)
     .Add("Menu Button", LoadThemeButtonPage)
     .Add("Sound Effects", LoadThemeSoundsPage);
}
} // namespace ui
