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
 * @file script_skips.h
 * @brief The cheats that skip parts of the game scripts.
 */

#pragma once

#include "common.h"

namespace core {

/// The key presses and the cutscenes of the scripts that the player skips.
class ScriptSkips {
  MAKE_SINGLETON(ScriptSkips)

public:
  bool no_key_press = false; ///< The messages continue without a key press.
  bool no_cutscene = false; ///< Skips the cutscenes.

  /// Patches the code of the scripts. The game loads it again each time.
  static void PatchLoad();
};

} // namespace core
