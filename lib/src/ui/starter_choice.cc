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
 * @file starter_choice.cc
 * @brief Changes the starter Pokémon.
 *
 * The declarations are in ui/patch/starter_choice.h.
 */

#include "ui/patch/starter_choice.h"
#include "core/address.h"
#include "overworld/patch/wild/gift_pokemon.h"
#include "pokemon/native/gift_pokemon_data.h"
#include "pokemon/native/species_data.h"
#include "pokemon/patch/shiny.h"

namespace ui {

void StarterChoice::PatchLoad() {
#ifdef GAME_ORAS
  const auto& feat = GetInstance();
  if (!feat.show_real_pokemon) return;
  for (u32 i = 0; i < kCount; i++) {
    // The gift of the same number gives the Pokémon, so the screen shows the gift.
    overworld::GiftPokemon::PrepareStarter(i);
    const auto& gift = pokemon::GiftPokemonData::GetInstance(i);
    Apply((PokeInfo*)(core::address::kStarter + kViewStride * i), gift);
    Apply((PokeInfo*)(core::address::kStarterModel + kModelStride * i), gift);
  }
#endif
}

void StarterChoice::Apply(PokeInfo* info, const pokemon::GiftPokemonData& gift) {
  info->species = gift.species;
  info->form = gift.form;
  info->gender = gift.gender == GenderRoll::kFemale ? Gender::kFemale : Gender::kMale;
  if (gift.gender == GenderRoll::kRandom) {
    // A Pokémon without a gender.
    info->gender = pokemon::SpeciesData::GetInstance(gift.species, gift.form).gender_ratio == 255
                       ? Gender::kUnknown
                       : Gender::kMale;
  }
  info->is_shiny = gift.shiny == ShinyRoll::kShiny;
  info->is_egg = gift.egg_place != pokemon::GiftPokemonData::kNotAnEgg;
}

} // namespace ui
