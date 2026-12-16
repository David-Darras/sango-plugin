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
 * @file status_reaction.h
 * @brief The numbers of the reactions of the status conditions in a battle.
 */

#pragma once

#include "common.h"

namespace battle {

/**
 * @brief Changes how the status conditions act in a battle.
 *
 * The game keeps these numbers in its code. The file
 * `status/reaction.csv` of Sango Studio on the SD card gives other numbers.
 * Each line is `key,value`. A line that starts with `#` is a comment. The game
 * keeps its number for a key that is not in the file. The keys are:
 * - `paralysis.cannot_move_percent`: the chance (0 to 100) that a paralyzed
 *   Pokémon cannot move. Game: 25.
 * - `paralysis.speed_percent`: the Speed of a paralyzed Pokémon, in percent
 *   (0 to 255). Game: 25.
 * - `sleep.min_turns` and `sleep.max_turns`: the number of turns of the sleep
 *   (1 to 255). Game: 2 and 4.
 * - `freeze.thaw_percent`: the chance (0 to 100) to thaw at each turn. Game: 20.
 * - `burn.physical_damage_percent`: the damage of the physical moves of a
 *   burned Pokémon, in percent (0 to 255). Game: 50.
 * - `burn.hp_loss_denominator`: a burned Pokémon loses 1/n of its maximum HP
 *   at the end of each turn (1 to 255). Game: 8.
 * - `poison.hp_loss_denominator`: the same for the poison. Game: 8.
 * - `bad_poison.hp_loss_denominator`: the same for the bad poison, multiplied
 *   by the number of turns. Game: 16.
 * - `confusion.hit_itself_percent`: the chance (0 to 100) that a confused
 *   Pokémon hurts itself. Game: 50.
 * - `confusion.min_turns` and `confusion.max_turns`: the number of turns of
 *   the confusion (1 to 255). Game: 2 and 5.
 * - `infatuation.cannot_move_percent`: the chance (0 to 100) that an infatuated
 *   Pokémon cannot move. Game: 50.
 *
 * The file `status/custom.csv` has one line `slot,n`: the place (8 to 37) in
 * the status conditions of a Pokémon that a status condition added by the user
 * uses. A Pokémon that has this condition and no major one shows the seventh
 * icon (`status/icon/7.bclim`) in its gauge. Without the file, nothing
 * changes.
 *
 * ORAS only.
 */
class StatusReaction {
public:
  /// Installs the hook. Call it one time at the start.
  static void Initialize();

  /// Reads the file and writes the numbers in the code of the battle. Call it
  /// when a battle starts, with the code of the battle writable.
  static void PatchLoad();
};

} // namespace battle
