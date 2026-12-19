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
 * @file following_model.h
 * @brief The Pokémon that follows the player: a model of the first Pokémon of the party.
 */

#pragma once

#include "common.h"
#include "pokemon/patch/model/model_loader.h"

/// The models of the page of the model loader (a character and a Pokémon). The
/// update below removes them when the scene changes.
extern pokemon::LoadedModel g_overworld_model;
extern pokemon::LoadedModel g_pokemon_model;

namespace pokemon {
struct FollowingModel {
  /// The place of a new model: the player, moved on the x axis by Distance().
  static Vec3 SpawnPosition();
  /// The distance on the x axis between the player and a new model.
  static f32& Distance();
  /// Changes the size of a loaded model (1 keeps it).
  static void ApplyScale(const LoadedModel& loaded, f32 scale);
  /// Makes the model of the first Pokémon of the party. Returns true on success.
  static bool Spawn();
  /// A number for the species, the form, the gender and the shiny state of the
  /// first Pokémon of the party. 0: no Pokémon can follow (none, or an egg).
  static u32 GetLeadKey();
  /// Returns true when the model is in the scene.
  static bool IsLoaded();
};
} // namespace pokemon

/// Keeps the model near the player. Call it at each frame.
void UpdateFollowingPokemon();

/// Removes the model from the scene before a battle starts. Call it before the
/// game destroys the scene.
void RemoveFollowingPokemonBeforeBattle();

/// The switch of the Pokémon that follows the player. The Pokémon appears when
/// the switch is on and the game is ready for it.
bool& FollowingPokemonSwitch();

/// The callback of the switch: removes the Pokémon when the switch goes off.
void ApplyFollowingPokemon(void*);
