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
 * @file fishing_help.h
 * @brief Makes fishing easier: the fish bites at once, and it never escapes.
 */

#pragma once

#include "common.h"

namespace overworld {

/// Two settings for fishing. Both are off by default.
struct FishingHelp {
  MAKE_SINGLETON(FishingHelp)

  /// true: the fish bites at the next frame after the cast. The game still
  /// decides if a Pokémon comes (the chance of the rod and of the place).
  bool instant_bite = false;
  /// true: the player has all the time to pull the rod when the fish bites.
  bool never_escapes = false;

  /// Changes the timers of the fishing event of the game. plugin::DrawFrame()
  /// calls it one time for each frame. Only for ORAS.
  static void Update();
};
} // namespace overworld
