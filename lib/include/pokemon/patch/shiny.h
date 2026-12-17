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
 * @file shiny.h
 * @brief Changes the shiny rate.
 */

#pragma once

#include <type_traits>

#include "common.h"

namespace pokemon {

/// The settings of pokemon::Shiny.
struct ShinySettings {
  bool is_enabled = false; ///< True: the chance is `percent`. False: the chance of the game.
  /// The chance of a shiny Pokémon, in percent: 100 is always, 0.002 is 2 out of 100000. The
  /// smallest chance is 0.0001. The default is the chance of the game (1 out of 4096).
  f32 percent = 100.0f / 4096.0f;
};
/// The chance of the game, in percent: 1 out of 4096.
constexpr f32 kGamePercent = 100.0f / 4096.0f;
static_assert(std::is_standard_layout<ShinySettings>::value,
              "ShinySettings must have standard layout");

/// Changes the chance that a new Pokémon is shiny.
///
/// The plugin chooses the shiny state only when the game creates a Pokémon. The saved shiny value
/// then follows the rule of the game, so a Pokémon never changes state when the setting changes.
/// The Shiny Charm does not add draws when a custom chance is active.
struct Shiny : public ShinySettings {
  MAKE_SINGLETON(Shiny)

  static void Initialize();

  /// The value of SetThreshold() that keeps the chance of the game.
  static constexpr u32 kGameThreshold = 0xFFFFFFFFu;

  /// Sets the chance of a shiny Pokémon with an exact number: `threshold` out of 65536 (0 never, 65536
  /// always, 16 is the chance of the game: 1 out of 4096). kGameThreshold keeps the chance of the game.
  /// The setting `is_enabled` has priority when it is true. Sango Studio uses it (see
  /// studio/formulas.h).
  static void SetThreshold(u32 threshold);

  /// Returns true when the chance of a shiny Pokémon is not the chance of the game.
  static bool IsCustom();

  /// Returns true when the setting `percent` is used: the switch is on, or the percent is not the
  /// chance of the game.
  static bool IsPercentCustom();

  /// Draws once with the current chance (the setting `percent`, the number of SetThreshold() or the
  /// chance of the game). Returns true for a shiny Pokémon.
  static bool Roll();

private:
  static void StartSettingsHook(void* out, const void* in);
};
} // namespace pokemon
