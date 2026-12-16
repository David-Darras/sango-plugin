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
 * @file idle_effect.h
 * @brief An effect that stays on a species while it waits in a battle.
 */

#pragma once

#include "common.h"

namespace battle {

/**
 * @brief Shows an effect on a Pokémon while it does nothing in a battle.
 *
 * A species can have one effect, for example the effect of Thunderbolt on
 * Pikachu. The effect follows the Pokémon. It stays visible when the player
 * chooses a move, looks in the bag or looks for another Pokémon. It is
 * hidden while a choreography plays (a move, a damage effect, a Mega
 * Evolution) and it comes back when the choreography is finished.
 *
 * The list of species is the file `species/idle_effects.csv` of Sango Studio
 * on the SD card. The Model tab of the species page writes it. Each line is
 * `species,form,effect,frames,size,x,y,z`:
 * - `species` is the number of the species.
 * - `form` is the number of the form, or -1 for all the forms.
 * - `effect` is the number of the effect (see battle::EffectId).
 * - `frames` is the time after which the effect starts again (0: 90 frames).
 * - `size` is the size of the effect in percent (100 is the size of the game).
 * - `x`, `y` and `z` are the place of the effect from the middle of the
 *   Pokémon, in percent of its height.
 * A line that starts with `#` is a comment.
 *
 * There is no setting: a species that has a line shows its effect. ORAS only.
 */
class IdleEffects {
public:
  /// Installs the hooks. Call it when the game starts.
  static void Initialize();

  /// Reads the file. Call it when a battle starts.
  static void OnBattleStart();

  /// Called at each frame of a battle, before the game updates the view.
  static void Update(uptr view);

  /// Called when the game starts a choreography.
  static void OnChoreographyStart();

  /// True while a choreography plays (ORAS only).
  static bool IsChoreographyRunning();

  /// The most Pokémon in a battle.
  static constexpr u32 kSlotCount = 6;
  /// The most lines of the file.
  static constexpr u32 kMaxEntries = 96;
};
} // namespace battle
