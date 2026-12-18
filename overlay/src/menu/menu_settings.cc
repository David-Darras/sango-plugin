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
 * @file menu_settings.cc
 * @brief The settings file of the menu: menu.ini in the data folder.
 *
 * The file keeps the look, the sounds, the buttons, the pinned entries and
 * the recent values. It is an INI file: the player can change it in a text editor.
 * The menu reads it before its first frame, and writes it when the menu
 * closes (only when a setting changed).
 *
 * The declarations are in ui/main_application.h.
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "core/text/ini.h"
#include "core/data_folder.h"
#include "system/native/file.h"
#include "ui/main_application.h"
#include "ui/rom_info.h"

namespace ui {
namespace {
const c16* const kSettingsPath = SANGO_DATA_PATH(u"menu.ini");

// The names of the buttons of Theme::keys. The index is the value.
// The keys of the recent values (MainApplication::ValueKind).
const c8* const kValueKindNames[] = {"species", "items", "moves",
                                     "abilities", "types", "balls"};

const c8* const kKeyNames[] = {"None", "Left", "Right", "Up", "Down",
                               "A",    "B",    "X",     "Y",  "L",
                               "R",    "ZL",   "ZR",    "Start"};

// The file is 8 KB: it stays out of the stack.
core::Ini& GetIni() {
  static core::Ini ini;
  return ini;
}

// A checksum of the text of the file: the menu writes the file only when
// the text changes.
u32 last_checksum = 0;

u32 GetChecksum(const c8* text, u32 size) {
  u32 hash = 2166136261u;
  for (u32 i = 0; i < size; i++) {
    hash = (hash ^ (u8)text[i]) * 16777619u;
  }
  return hash;
}

u8 ReadKey(const core::Ini& ini, const c8* key, u8 fallback) {
  const c8* value = ini.Get("theme", key);
  if (value == nullptr) return fallback;
  for (u32 i = 0; i < SIZE(kKeyNames); i++) {
    const c8* name = kKeyNames[i];
    u32 j = 0;
    while (name[j] != '\0' && (value[j] | 0x20) == (name[j] | 0x20)) j++;
    if (name[j] == '\0' && value[j] == '\0') return i;
  }
  return fallback;
}
} // namespace

void MainApplication::LoadSettings() {
  are_settings_loaded_ = 1;
  // The file of the maker of the ROM: the entries that the player does not
  // see. The first page is built again after this call.
  RomInfo::Load();
  core::Ini& ini = GetIni();
  if (ini.Load(kSettingsPath)) {
    Theme& theme = theme_;
    theme.sounds = ini.GetBool("menu", "sounds", theme.sounds);
    const s32 fast_delay = ini.GetInt("menu", "fast_delay", theme.fast_delay);
    if (fast_delay >= 5 && fast_delay <= 120) theme.fast_delay = fast_delay;
    theme.SetDark(ini.GetBool("menu", "dark", theme.is_dark));

    theme.open_sound = ini.GetInt("theme", "open_sound", theme.open_sound);
    theme.close_sound = ini.GetInt("theme", "close_sound", theme.close_sound);
    theme.confirm_sound =
        ini.GetInt("theme", "confirm_sound", theme.confirm_sound);
    theme.next_sound = ini.GetInt("theme", "next_sound", theme.next_sound);
    theme.error_sound = ini.GetInt("theme", "error_sound", theme.error_sound);
    theme.keys[0] = ReadKey(ini, "menu_key_1", theme.keys[0]);
    theme.keys[1] = ReadKey(ini, "menu_key_2", theme.keys[1]);
    theme.keys[2] = ReadKey(ini, "menu_key_3", theme.keys[2]);
    // The first button is never None: a file of an older version had None
    // for "START".
    if (theme.keys[0] == 0) theme.keys[0] = Theme::kStartKey;

    // The shortcuts keep only their way: the menu finds the entries again
    // when the first page loads.
    c8 key[16];
    c8 section[kSectionLength];
    pin_count_ = 0;
    for (u32 i = 0; i < kMaxPins; i++) {
      snprintf(key, sizeof(key), "pin%lu", (unsigned long)(i + 1));
      const c8* path = ini.Get("pins", key);
      if (path == nullptr || path[0] == '\0') continue;
      Shortcut& shortcut = pins_[pin_count_++];
      strncpy(shortcut.path, path, sizeof(shortcut.path) - 1);
      shortcut.path[sizeof(shortcut.path) - 1] = '\0';
      SplitPath(shortcut.path, section, shortcut.name);
      shortcut.is_available = false;
    }

    // The recent values: numbers with a comma between them.
    for (u32 kind = 0; kind < kValueKindCount; kind++) {
      value_recent_counts_[kind] = 0;
      const c8* text = ini.Get("values", kValueKindNames[kind]);
      while (text != nullptr && *text != '\0' &&
             value_recent_counts_[kind] < kMaxValueRecents) {
        c8* end = nullptr;
        const unsigned long value = strtoul(text, &end, 10);
        if (end == text) break;
        value_recents_[kind][value_recent_counts_[kind]++] = (u16)value;
        text = *end == ',' ? end + 1 : end;
      }
    }
  }

  // Measure the current settings: the menu writes the file only after a
  // change.
  SaveSettings();
}

void MainApplication::ResetSettings() {
  theme_.Reset();
  pin_count_ = 0;
  for (u32 kind = 0; kind < kValueKindCount; kind++) {
    value_recent_counts_[kind] = 0;
  }
  SaveSettings();
  sys::File::Delete(SANGO_DATA_PATH(u"layouts.ini"));
  sys::File::Delete(SANGO_DATA_PATH(u"skeleton.ini"));
}

void MainApplication::SaveSettings() {
  // The first call (from LoadSettings) only measures the settings.
  static bool is_first_call = true;
  core::Ini& ini = GetIni();
  ini.Clear();
  ini.AddComment("The settings of the menu of the plugin.");
  ini.AddComment("You can change this file. The menu reads it when the game "
                 "starts.");
  ini.AddComment("1 = on, 0 = off.");

  ini.AddSection("menu");
  ini.AddComment("1: the Dark look. 0: the Light look.");
  ini.SetInt("dark", theme_.is_dark ? 1 : 0);
  ini.SetInt("sounds", theme_.sounds ? 1 : 0);
  ini.AddComment("The frames (60 = 1 second) before a held button goes "
                 "faster: 5 to 120.");
  ini.SetInt("fast_delay", theme_.fast_delay);

  ini.AddSection("theme");
  ini.SetInt("open_sound", theme_.open_sound);
  ini.SetInt("close_sound", theme_.close_sound);
  ini.SetInt("confirm_sound", theme_.confirm_sound);
  ini.SetInt("next_sound", theme_.next_sound);
  ini.SetInt("error_sound", theme_.error_sound);
  ini.AddComment("The buttons that open the menu: None, Left, Right, Up, "
                 "Down, A, B, X, Y, L, R, Start.");
  ini.AddComment("The first button is never None.");
  for (u32 i = 0; i < SIZE(theme_.keys); i++) {
    c8 key[16];
    snprintf(key, sizeof(key), "menu_key_%lu", (unsigned long)(i + 1));
    const u8 value = theme_.keys[i] < SIZE(kKeyNames) ? theme_.keys[i] : 0;
    ini.Set(key, kKeyNames[value]);
  }

  ini.AddSection("pins");
  ini.AddComment("One entry on each line: the pages, [the section], then "
                 "the name of the entry.");
  for (u32 i = 0; i < pin_count_; i++) {
    c8 key[16];
    snprintf(key, sizeof(key), "pin%lu", (unsigned long)(i + 1));
    ini.Set(key, pins_[i].path);
  }
  ini.AddSection("values");
  ini.AddComment("The last values of the grids, the last first (numbers).");
  for (u32 kind = 0; kind < kValueKindCount; kind++) {
    c8 text[64] = "";
    for (u32 i = 0; i < value_recent_counts_[kind]; i++) {
      const u32 length = strlen(text);
      snprintf(text + length, sizeof(text) - length, i == 0 ? "%u" : ",%u",
               (unsigned)value_recents_[kind][i]);
    }
    ini.Set(kValueKindNames[kind], text);
  }

  const u32 checksum = GetChecksum(ini.GetText(), ini.GetSize());
  if (is_first_call) {
    is_first_call = false;
    last_checksum = checksum;
    return;
  }
  if (checksum == last_checksum) return;
  core::MakeDataFolder();
  if (ini.Save(kSettingsPath)) last_checksum = checksum;
}
} // namespace ui
