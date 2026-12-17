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
 * @file day_care.cc
 * @brief Faster Eggs at the Day Care.
 *
 * The declarations are in overworld/patch/files/day_care.h.
 */

#include "overworld/patch/files/day_care.h"

#include "core/game_function.h"
#include "core/hook.h"
#include "pokemon/address.h"
#include "savedata/native/pokemon_param.h"

namespace overworld {
namespace {
core::Hook<u32(savedata::PokemonParam*)> get_training_friendship_hook;

/// The game checks the eggs of the party at each step: an egg hatches when
/// its training friendship (the steps that it has left) is 0. The hook gives
/// 0 for an egg, so the egg hatches at the next step.
u32 GetTrainingFriendshipHook(savedata::PokemonParam* pokemon) {
  if (DayCare::GetInstance().instant_egg_hatch &&
      core::GameFunction<u32(savedata::PokemonParam*, u32)>::Call(
          pokemon::address::kIsEgg, pokemon, 0) != 0) {
    return 0;
  }
  return get_training_friendship_hook(pokemon);
}
} // namespace

void DayCare::Initialize() {
  get_training_friendship_hook.Install(
      pokemon::address::kGetTrainingFriendship, GetTrainingFriendshipHook);
}

} // namespace overworld
