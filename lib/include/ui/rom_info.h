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
 * @file rom_info.h
 * @brief What the maker of a ROM chooses: the credits of the splash screen
 *        and the entries of the menu that the player does not see.
 */

#pragma once

#include "common.h"

namespace ui {
/**
 * @brief The file rom.ini of the folder of the studio (sdmc:/sango-studio). The maker of a ROM writes it
 *        (Sango Studio can write it). Without the file, nothing changes.
 *
 * @code
 * [rom]
 * name = My ROM
 * version = 1.2
 * author = Alice
 * credit1 = Maps by Bob
 * credit2 = Music by Carol
 *
 * [menu]
 * hide1 = Cheats
 * hide2 = Save Data
 * hide3 = Overworld > Location > Teleport
 * disabled = 1
 * @endcode
 *
 * The splash screen then shows the name, the version and the credits of the
 * ROM. The name of the plugin and its author go to a small line at the
 * bottom. An entry of `hide` is the way to an entry or to a page, written as
 * the menu writes the way of a pinned entry. A hidden page hides everything
 * in it. The player cannot reach a hidden entry, and the search does not find
 * it.
 */
class RomInfo {
public:
  static constexpr u32 kMaxCredits = 3;
  static constexpr u32 kMaxHidden = 64;
  static constexpr u32 kPathLength = 96;

  /// Reads the file, once. Call it before the first page is built.
  static void Load();

  /// true when the file gives a name for the ROM.
  static bool HasName();
  static const c8* GetName();
  static const c8* GetVersion();
  static const c8* GetAuthor();
  static u32 GetCreditCount();
  static const c8* GetCredit(u32 index);

  /// true when the way (as BuildPath writes it) is hidden, or is in a hidden page.
  static bool IsHidden(const c8* path);
  /// true when the maker turned the menu off: it never opens. The splash screen stays.
  static bool IsMenuDisabled();
  /// true when at least one entry is hidden.
  static bool HasHidden();
};
} // namespace ui
