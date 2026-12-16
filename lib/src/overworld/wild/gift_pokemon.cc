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
 * @file gift_pokemon.cc
 * @brief Changes the gift Pokémon.
 *
 * The declarations are in overworld/patch/wild/gift_pokemon.h.
 */

#include "overworld/patch/wild/gift_pokemon.h"
#include "core/hook.h"
#include "pokemon/native/gift_pokemon_data.h"
#include "pokemon/native/species_data.h"
#include "pokemon/patch/shiny.h"
#include "core/utils.h"
#include "overworld/address.h"
#include "pokemon/address.h"

namespace overworld {

namespace {
core::Hook<s32(u32*, u32*)> script_add_pokemon_to_team_hook;
} // namespace

void GiftPokemon::Initialize() {
  script_add_pokemon_to_team_hook.Install(
      pokemon::address::kScriptAddPokemonToTeam, ScriptAddPokemonToTeamHook,
      address::kVtable);
}

s32 GiftPokemon::AddPokemonWithoutRandomizer(u32* a1, u32* a2) {
  if (script_add_pokemon_to_team_hook.IsInitialized()) {
    return script_add_pokemon_to_team_hook(a1, a2);
  }
  return core::GameFunction<s32(u32*, u32*)>::Call(
      pokemon::address::kScriptAddPokemonToTeam, a1, a2);
}

void GiftPokemon::RandomizeSpecies(u32 idx) {
  auto& entry = pokemon::GiftPokemonData::GetInstance(idx);
  entry.species = core::Utils::GetRandomEnum<SpeciesId>();
  entry.form = FormId::kNormal;
}

namespace {
constexpr u32 kStarterCount = 3;
bool is_prepared[kStarterCount] = {false, false, false};
// What the game data says before the first draw: the draw starts from it each time.
ShinyRoll saved_shiny[kStarterCount];
GenderRoll saved_gender[kStarterCount];
bool is_saved[kStarterCount] = {false, false, false};
} // namespace

bool GiftPokemon::IsStarterPrepared(u32 idx) {
  return idx < kStarterCount && is_prepared[idx];
}

void GiftPokemon::PrepareStarter(u32 idx) {
  if (idx >= kStarterCount) return;
  auto& entry = pokemon::GiftPokemonData::GetInstance(idx);
  if (!is_saved[idx]) {
    saved_shiny[idx] = entry.shiny;
    saved_gender[idx] = entry.gender;
    is_saved[idx] = true;
  }
  if (GetInstance().randomize_species) RandomizeSpecies(idx);

  entry.shiny = saved_shiny[idx];
  if (entry.shiny == ShinyRoll::kRandom) {
    entry.shiny = pokemon::Shiny::Roll() ? ShinyRoll::kShiny : ShinyRoll::kNotShiny;
  }
  entry.gender = saved_gender[idx];
  if (entry.gender == GenderRoll::kRandom) {
    const u8 ratio = pokemon::SpeciesData::GetInstance(entry.species, entry.form).gender_ratio;
    if (ratio == 0) {
      entry.gender = GenderRoll::kMale;
    } else if (ratio == 254) {
      entry.gender = GenderRoll::kFemale;
    } else if (ratio != 255) {
      entry.gender = core::Utils::GetRandomValue(256) < ratio ? GenderRoll::kFemale
                                                              : GenderRoll::kMale;
    }
  }
  is_prepared[idx] = true;
}

s32 GiftPokemon::ScriptAddPokemonToTeamHook(u32* a1, u32* a2) {
  // A starter that the screen showed keeps its species.
  if (GetInstance().randomize_species && !IsStarterPrepared(a2[1])) RandomizeSpecies(a2[1]);
  return script_add_pokemon_to_team_hook(a1, a2);
}

} // namespace overworld
