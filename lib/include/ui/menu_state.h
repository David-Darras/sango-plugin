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
 * @file menu_state.h
 * @brief What the library knows of the menu: if it is open, and how to close it.
 *
 * The menu is in the overlay. The library does not include it: it asks the
 * menu through these functions. A product without a menu registers nothing,
 * and the menu is always closed.
 */

#pragma once

#include "common.h"

namespace ui {
/// The functions of the menu. A function that is null does nothing.
struct MenuHooks {
  bool (*is_opened)();
  bool (*is_walking)();
  bool (*covers_top_screen)();
  void (*force_close)();
  /// Returns true when the process is not `vtable`. The menu then closes and
  /// tells the player why.
  bool (*check_process)(uptr vtable);
  /// The texts of the game changed: the menu reads them again.
  void (*forget_names)();
  /// Writes a short text about the pages that are open (for the trace).
  void (*describe_state)(c8* out, u32 size);
};

class MenuState {
public:
  /// Gives the functions of the menu. Call it one time, at the start.
  static void Register(const MenuHooks& hooks);

  /// Returns true when the menu is open.
  static bool IsOpened();
  /// Returns true when the menu is open and the player plays (game mode).
  static bool IsWalking();
  /// Returns true when the menu hides the top screen.
  static bool CoversTopScreen();
  /// Closes the menu now.
  static void ForceClose();
  /// Returns true when the process is not `vtable` (see MenuHooks).
  static bool CheckProcess(uptr vtable);
  /// Tells the menu that the texts of the game changed.
  static void ForgetNames();
  /// Writes a short text about the pages that are open. Writes an empty text
  /// when there is no menu.
  static void DescribeState(c8* out, u32 size);
};
} // namespace ui
