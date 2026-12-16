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
 * @file ground.h
 * @brief Brings a Pokémon that flies down to the ground in a battle.
 */

#pragma once

#include "common.h"

namespace battle {

/**
 * @brief Brings a big Pokémon that flies down to the ground.
 *
 * A Pokémon that flies is high above the ground. At its real size or in
 * Dynamax it goes out of the screen. This class moves its model down until its
 * feet touch the ground. A Pokémon without feet comes down until its lowest
 * point touches the ground. The wings and the tail can then go a little under
 * the ground.
 *
 * A Pokémon flies when nothing of it touches the ground in the box of its
 * model at rest. The height of the feet is measured while no choreography
 * plays.
 *
 * There is no setting: it works with the real sizes and with Dynamax. ORAS
 * only.
 */
class Ground {
public:
  /// Keeps the model that the game just set up (its box at rest).
  static void OnModelSettings(uptr model);

  /// Forgets everything. Call it when a battle starts.
  static void OnBattleStart();

  /// Called at each frame of a battle, after the game updates the view.
  static void Update(uptr view);
};
} // namespace battle
