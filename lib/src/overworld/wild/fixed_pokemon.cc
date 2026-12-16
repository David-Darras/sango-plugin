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
 * @file fixed_pokemon.cc
 * @brief Changes the starters, the gift Pokémon and the static encounters.
 *
 * The declarations are in overworld/patch/wild/fixed_pokemon.h.
 */

#include "overworld/patch/wild/fixed_pokemon.h"

#include "core/text/line_reader.h"
#include "core/memory.h"
#include "overworld/native/static_encounter.h"
#include "pokemon/native/gift_pokemon_data.h"
#include "ui/log.h"
#include "ui/patch/starter_choice.h"

namespace overworld {

namespace {
#ifdef GAME_ORAS
constexpr u32 kEncounterCount = 59;
constexpr u32 kGiftCount = 37;
constexpr u32 kEncounterValues = 12;
constexpr u32 kGiftValues = 23;

// Reads the numbers of a line, separated by commas. Returns false when the line
// does not have exactly `count` numbers.
bool ReadNumbers(const c8* line, s32* values, u32 count) {
  const c8* p = line;
  for (u32 i = 0; i < count; i++) {
    while (*p == ' ') p++;
    if (i > 0) {
      if (*p != ',') return false;
      p++;
      while (*p == ' ') p++;
    }
    if (!core::ParseInt(p, values[i])) return false;
  }
  while (*p == ' ') p++;
  return *p == 0;
}

bool InRange(s32 value, s32 first, s32 last) {
  return value >= first && value <= last;
}

void ReadEncounters() {
  core::LineReader reader;
  if (!reader.Open(u"sdmc:/sango-studio/static/encounters.csv")) return;
  c8 line[160];
  while (reader.Next(line, sizeof(line))) {
    s32 v[kEncounterValues];
    if (!ReadNumbers(line, v, kEncounterValues) ||
        !InRange(v[0], 0, kEncounterCount - 1) || !InRange(v[1], 0, 0xFFFF) ||
        !InRange(v[2], 0, 255) || !InRange(v[3], 0, 100) ||
        !InRange(v[4], 0, 0xFFFF) || !InRange(v[5], 0, 2) ||
        !InRange(v[6], 0, 2) || !InRange(v[7], 0, 3) || !InRange(v[8], 0, 5) ||
        !InRange(v[9], 0, 255) || !InRange(v[10], 0, 255) ||
        !InRange(v[11], 0, 255)) {
      ui::Log::Print(u"static encounters: line %u is not valid",
                     reader.GetLineNumber());
      continue;
    }
    auto& entry = StaticEncounter::GetInstance(static_cast<StaticEncounterId>(v[0]));
    entry.species = static_cast<SpeciesId>(v[1]);
    entry.form = static_cast<FormId>(v[2]);
    entry.level = static_cast<u8>(v[3]);
    entry.item = static_cast<ItemId>(v[4]);
    entry.is_shiny = static_cast<ShinyRoll>(v[5]);
    entry.gender = static_cast<GenderRoll>(v[6]);
    entry.ability = static_cast<AbilitySlot>(v[7]);
    entry.kind = static_cast<StaticEncounterKind>(v[8]);
    entry.background = static_cast<BackgroundId>(v[9]);
    entry.ground = static_cast<GroundId>(v[10]);
    entry.animation = static_cast<EncounterAnimationId>(v[11]);
  }
}

void ReadGifts() {
  core::LineReader reader;
  if (!reader.Open(u"sdmc:/sango-studio/static/gifts.csv")) return;
  c8 line[200];
  while (reader.Next(line, sizeof(line))) {
    s32 v[kGiftValues];
    bool is_valid = ReadNumbers(line, v, kGiftValues) &&
        InRange(v[0], 0, kGiftCount - 1) && InRange(v[1], 0, 0xFFFF) &&
        InRange(v[2], 0, 255) && InRange(v[3], 0, 100) && InRange(v[4], 0, 2) &&
        InRange(v[5], -1, 2) && InRange(v[6], -1, 24) &&
        InRange(v[8], 0, 2) && InRange(v[9], 0, 0xFFFF) &&
        InRange(v[10], 0, 0xFFFF);
    for (u32 k = 11; is_valid && k < 17; k++) is_valid = InRange(v[k], -1, 31);
    for (u32 k = 17; is_valid && k < 23; k++) is_valid = InRange(v[k], 0, 255);
    if (!is_valid) {
      ui::Log::Print(u"gift Pokémon: line %u is not valid", reader.GetLineNumber());
      continue;
    }
    auto& entry = pokemon::GiftPokemonData::GetInstance(static_cast<u32>(v[0]));
    entry.species = static_cast<SpeciesId>(v[1]);
    entry.form = static_cast<FormId>(v[2]);
    entry.level = static_cast<u8>(v[3]);
    entry.shiny = static_cast<ShinyRoll>(v[4]);
    entry.ability_slot = static_cast<s8>(v[5]);
    entry.nature = static_cast<s8>(v[6]);
    entry.item = v[7];
    entry.gender = static_cast<GenderRoll>(v[8]);
    entry.egg_place = static_cast<u16>(v[9]);
    entry.move = static_cast<MoveId>(v[10]);
    for (u32 k = 0; k < 6; k++) {
      entry.iv[k] = static_cast<s8>(v[11 + k]);
      entry.contest[k] = static_cast<u8>(v[17 + k]);
    }
    // The first three gifts are the starters: the screen of the choice shows
    // them.
    if (v[0] < static_cast<s32>(ui::StarterChoice::kCount)) {
      auto& choice = ui::StarterChoice::GetInstance();
      choice.candidates[v[0]] = static_cast<SpeciesId>(v[1]);
      choice.is_egg[v[0]] = v[9] != 0xFFFF;
    }
  }
}
#endif
} // namespace

void FixedPokemon::Update() {
#ifdef GAME_ORAS
  // The tables are in the data of the overworld: they exist, and they start
  // again with the values of the game, each time that the overworld loads.
  MEMORY_SCOPE(pokemon::address::kStaticEncounterTable, 0x2000);
  MEMORY_SCOPE(pokemon::address::kGiftPokemonTable, 0x2000);
  ReadEncounters();
  ReadGifts();
#endif
}

} // namespace overworld
