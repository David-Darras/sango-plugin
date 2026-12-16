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
 * @brief The menu page of the theme of the plugin.
 */

#include "ui/main_application.h"
#include "core/data_folder.h"
#include "ui/page/enum_names.h"
#include "ui/page/page_common.h"

namespace ui {
// The ready-made looks.
static void LoadThemeLooksPage(MainApplication& app, void* args) {
  app.Add("Default", [](void*) {
        Theme::GetInstance().ApplyPreset(Theme::Preset::kDefault);
      })
      .WithDescription("The colors change at once. The menu saves them in "
                       "" SANGO_DATA_TEXT("menu.ini") " when it closes.")
      .Add("Dark", [](void*) {
        Theme::GetInstance().ApplyPreset(Theme::Preset::kDark);
      })
      .Add("Light", [](void*) {
        Theme::GetInstance().ApplyPreset(Theme::Preset::kLight);
      })
      .Add("Ruby", [](void*) {
        Theme::GetInstance().ApplyPreset(Theme::Preset::kRuby);
      })
      .Add("Sapphire", [](void*) {
        Theme::GetInstance().ApplyPreset(Theme::Preset::kSapphire);
      })
      .Add("Emerald", [](void*) {
        Theme::GetInstance().ApplyPreset(Theme::Preset::kEmerald);
      })
      .Add("High Contrast", [](void*) {
        Theme::GetInstance().ApplyPreset(Theme::Preset::kHighContrast);
      });
}

// The three colors of the menu.
static void LoadThemeColorsPage(MainApplication& app, void* args) {
  auto& theme = Theme::GetInstance();
  app.Add("Background Color", LoadColorPage, &theme.background_color)
      .Add("Unselected Text Color", LoadColorPage,
           &theme.unselected_text_color)
      .Add("Selected Text Color", LoadColorPage, &theme.selected_text_color);
}

// The effects of the menu.
static void LoadThemeEffectsPage(MainApplication& app, void* args) {
  auto& theme = Theme::GetInstance();
  app.Add("Text Shadow", theme.text_shadow)
      .WithDescription("A shadow under the texts. On a page with many texts, "
                       "some texts have no shadow: the GPU has a limit.")
      .Add("Background Image", theme.background_image)
      .WithDescription("Shows " SANGO_DATA_TEXT("menu_top.tga") " and menu_bottom.tga "
                       "(TGA, 400 x 240 and 320 x 240) behind the menu.")
      .Add("Image Opacity", theme.background_image_opacity)
      .WithFactor(0.1f)
      .WithBounds(0, 1)
      .WithDescription("0: no image. 1: the full image. The background color "
                       "covers the image too: lower its alpha.")
      .Add("Animations", theme.animations);
}

// The behavior of the menu: the sounds, the speed and the buttons that open it.
static void LoadThemeControlsPage(MainApplication& app, void* args) {
  auto& theme = Theme::GetInstance();
  const c8** KEYS = GetKeyNames();
  app.AddSection("Behavior")
      .Add("Menu Sounds", theme.sounds)
      .Add("Walk Mode Opacity", theme.walk_opacity)
      .WithFactor(0.1f)
      .WithBounds(0, 1)
      .WithDescription("In walk mode (L + R) the game stays visible behind "
                       "the menu. 0: the page only. 1: the normal background.")
      .Add("Fast Scroll Delay", theme.fast_delay)
      .WithBounds(5, 120)
      .WithDescription("The frames (60 = 1 second) that a held button waits "
                       "before the menu moves faster.")
      .AddSection("Menu Button")
      .Add("Key 1", theme.keys[0])
      .WithDescription("The buttons that open the menu. None for all three: "
                       "START. ZL and ZR do not exist on a standard 3DS.")
      .WithArray(KEYS, kKeyNameCount)
      .Add("Key 2", theme.keys[1])
      .WithArray(KEYS, kKeyNameCount)
      .Add("Key 3", theme.keys[2])
      .WithArray(KEYS, kKeyNameCount);
}

// The sound effects of the menu.
static void LoadThemeSoundsPage(MainApplication& app, void* args) {
  auto& theme = Theme::GetInstance();
  app.Add("Open Plugin Sound Effect", theme.open_sound)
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
     .Add("Ready-Made Looks", LoadThemeLooksPage)
     .Add("Colors", LoadThemeColorsPage)
     .Add("Effects", LoadThemeEffectsPage)
     .Add("Controls", LoadThemeControlsPage)
     .Add("Sounds", LoadThemeSoundsPage);
}
} // namespace ui