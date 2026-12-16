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
 * @file rom_info.cc
 * @brief What the maker of a ROM chooses (the file rom.ini).
 *
 * The declarations are in ui/rom_info.h.
 */

#include "ui/rom_info.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "core/text/ini.h"

namespace ui {
namespace {
constexpr u32 kTextLength = 96;

struct Data {
  bool is_loaded;
  bool is_menu_disabled;
  c8 name[kTextLength];
  c8 version[16];
  c8 author[kTextLength];
  c8 credits[RomInfo::kMaxCredits][kTextLength];
  u32 credit_count;
  u32 hidden_count;
  /// The hidden ways take their room on the heap: most plugins have none.
  c8 (*hidden)[RomInfo::kPathLength];
};
Data data;

void Copy(c8* out, u32 size, const c8* text) {
  strncpy(out, text != nullptr ? text : "", size - 1);
  out[size - 1] = '\0';
}
} // namespace

void RomInfo::Load() {
  if (data.is_loaded) return;
  data.is_loaded = true;
  // 8 KB: not on the stack.
  static core::Ini ini;
  if (!ini.Load(u"sdmc:/sango-studio/rom.ini")) return;
  data.is_menu_disabled = ini.GetBool("menu", "disabled", false);
  Copy(data.name, sizeof(data.name), ini.Get("rom", "name", ""));
  Copy(data.version, sizeof(data.version), ini.Get("rom", "version", ""));
  Copy(data.author, sizeof(data.author), ini.Get("rom", "author", ""));
  for (u32 i = 0; i < kMaxCredits; i++) {
    c8 key[16];
    snprintf(key, sizeof(key), "credit%lu", static_cast<unsigned long>(i + 1));
    const c8* text = ini.Get("rom", key, "");
    if (text[0] == '\0') continue;
    Copy(data.credits[data.credit_count++], kTextLength, text);
  }
  for (u32 i = 0; i < kMaxHidden; i++) {
    c8 key[16];
    snprintf(key, sizeof(key), "hide%lu", static_cast<unsigned long>(i + 1));
    const c8* path = ini.Get("menu", key, "");
    if (path[0] == '\0') continue;
    if (data.hidden == nullptr) {
      data.hidden = static_cast<c8(*)[kPathLength]>(
          std::calloc(kMaxHidden, kPathLength));
      if (data.hidden == nullptr) break;
    }
    Copy(data.hidden[data.hidden_count++], kPathLength, path);
  }
  ini.Clear();
}

bool RomInfo::HasName() { return data.name[0] != '\0'; }
const c8* RomInfo::GetName() { return data.name; }
const c8* RomInfo::GetVersion() { return data.version; }
const c8* RomInfo::GetAuthor() { return data.author; }
u32 RomInfo::GetCreditCount() { return data.credit_count; }
const c8* RomInfo::GetCredit(u32 index) {
  return index < data.credit_count ? data.credits[index] : "";
}

bool RomInfo::IsMenuDisabled() { return data.is_menu_disabled; }

bool RomInfo::HasHidden() { return data.hidden_count != 0; }

bool RomInfo::IsHidden(const c8* path) {
  for (u32 i = 0; i < data.hidden_count; i++) {
    const c8* hidden = data.hidden[i];
    const u32 length = strlen(hidden);
    if (strncmp(path, hidden, length) != 0) continue;
    // The same way, or a way inside the hidden page.
    if (path[length] == '\0' || strncmp(path + length, " > ", 3) == 0) {
      return true;
    }
  }
  return false;
}
} // namespace ui
