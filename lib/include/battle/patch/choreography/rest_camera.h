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
 * @file rest_camera.h
 * @brief The camera of a battle at rest, from the sizes of the two Pokémon.
 */

#pragma once

#include "common.h"

namespace battle {

/**
 * @brief Changes the camera that looks at the Pokémon of a battle at rest.
 *
 * When a Pokémon comes out, and while the player chooses a move, the game
 * puts the camera at a place that depends on the size of the two Pokémon
 * (small, medium or large) in a table of nine places. This class replaces the
 * numbers of the table with the ones of the file `battle/rest_camera.csv` of
 * Sango Studio on the SD card. Each line is
 * `near,far,x,y,z,target_x,target_y,target_z`:
 * - `near` is the size class of the Pokémon near the camera (0, 1 or 2).
 * - `far` is the size class of the Pokémon far from the camera.
 * - `x`, `y` and `z` are the place of the camera.
 * - `target_x`, `target_y` and `target_z` are the point that it looks at.
 * A line that starts with `#` is a comment. The game keeps its numbers when the
 * file is missing. ORAS only.
 */
class RestCamera {
public:
  /// Forgets the file. Call it when a battle starts.
  static void OnBattleStart();

  /// Called at each frame of a battle, before the game updates the view.
  static void Update();
};
} // namespace battle
