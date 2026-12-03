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
 * @file studio_status.h
 * @brief The rules of the status condition that Sango Studio adds.
 *
 * The Status Condition page of Sango Studio can add one status condition. Its
 * rules say what it does ("at the end of the turn, a Pokémon that has it loses
 * HP", "a healing move cures it"). They are in the file
 * `sdmc:/sango-studio/status/custom_rules.bin`. Each Pokémon of a battle gets
 * one more listener that runs these rules, with the Pokémon as owner: the
 * conditions of the rules test the status condition (see battle/patch/status_reaction.h
 * for the place that the condition uses).
 *
 * The layout of the file (all the numbers are little-endian):
 *
 * | Offset | Size | Content |
 * |---|---|---|
 * | 0 | 4 | The text `SSTR`. |
 * | 4 | 1 | The version of the layout: 1. |
 * | 5 | 1 | Always 0. |
 * | 6 | 1 | The number of rules. |
 * | 7 | 1 | Always 0. |
 * | 8 | ... | The rules (see battle/patch/studio_rules.h). |
 *
 * ORAS only.
 */

#pragma once

#include "common.h"

namespace battle {
struct Pokemon;

class StudioStatus {
public:
  /// The most rules.
  static constexpr u32 kMaxRules = 8;

  /// Reads the file. Call it one time after the SD card is ready.
  static void LoadAll();

  /// Reads the file again when `path` is "status/custom_rules.bin".
  static void Apply(const c8* path);

  /// True for the path of the file of the rules.
  static bool Owns(const c8* path);

  /// Gives the Pokémon of a battle the listener that runs the rules. Call it
  /// for each Pokémon when the game registers its ability. Does nothing without
  /// rules.
  static void RegisterFor(Pokemon* pokemon);

  /// Forgets the listeners of the last battle: their memory is not valid any more.
  static void StartBattle();
};

} // namespace battle
