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
 * @file wild_encounter.cc
 * @brief Lets a product change the wild Pokémon.
 *
 * The declarations are in overworld/patch/wild/wild_encounter.h.
 */

#include "overworld/patch/wild/wild_encounter.h"
#include "overworld/native/common_resource.h"
#include "overworld/native/encounter_data.h"
#include "randomizer/randomizer.h"

#include "core/hook.h"
#include "core/native/process_manager.h"
#include "core/debug/problems.h"
#include "overworld/native/encounter_data.h"
#include "overworld/patch/map/placed_decorations.h"
#include "overworld/native/map_manager.h"
#include "overworld/address.h"
#include "pokemon/address.h"
#include "ui/log.h"
#include "core/utils.h"
#include "pokemon/edit_pokemon.h"
#include "savedata/native/pokemon_team.h"
#include <cmath>

namespace overworld {

namespace {
// Copies the water tables of a map that has wild Pokémon for the method:
// the surf table (5 places) and the three fishing rods (3 places each).
void CopyWaterSlots(const EncounterData* data, PokeInfoOnAction* out) {
  for (u32 i = 0; i < 14; i++) out[i] = PokeInfoOnAction{};
  auto copy = [&](EncounterMethod method, const PokeInfoOnAction* from,
                  u32 count, u32 first) {
    if (data->rate[static_cast<u8>(method)] == 0) return;
    for (u32 i = 0; i < count; i++) out[first + i] = from[i];
  };
  copy(EncounterMethod::kSurf, data->on_surf, 5, 0);
  copy(EncounterMethod::kOldRod, data->on_old_rod, 3, 5);
  copy(EncounterMethod::kGoodRod, data->on_good_rod, 3, 8);
  copy(EncounterMethod::kSuperRod, data->on_super_rod, 3, 11);
}

core::Hook<bool(u32, u32)> get_encounter_pokemon_hook;
core::Hook<u16*(EncounterData*, s32, u32*, void*, u8, bool)>
    get_dex_nav_table_hook;
core::Hook<u32(void*, const void*)> get_encounter_chance_hook;
} // namespace

void WildEncounter::Initialize() {
#ifdef GAME_ORAS
  get_encounter_chance_hook.Install(address::kGetEncounterChance,
                                    GetEncounterChanceHook, address::kVtable);
#endif
  get_encounter_pokemon_hook.Install(pokemon::address::kEncounterSetPokemon,
                                     GetEncounterPokemonHook, address::kVtable);
  get_dex_nav_table_hook.Install(address::kGetDexNavTable, GetDexNavTable);
}

bool WildEncounter::SetTable(MapId map_id, EncounterMethod method,
                             const EncounterSlot* slots, u32 count) {
  auto& self = GetInstance();
  if (slots == nullptr || count == 0) return false;
  for (u32 i = 0; i < self.table_count_; i++) {
    EncounterTable& table = self.tables_[i];
    if (table.map_id == map_id && table.method == method) {
      table.slots = slots;
      table.slot_count = count;
      return true;
    }
  }
  if (self.table_count_ >= kMaxTables) {
    core::Problems::Add(u"map %u: more than %u encounter tables",
                        static_cast<u32>(map_id), kMaxTables);
    return false;
  }
  self.tables_[self.table_count_++] = {map_id, method, slots, count};
  return true;
}

void WildEncounter::ClearTables() { GetInstance().table_count_ = 0; }

void WildEncounter::RemoveTables(
    bool (*is_removed)(const EncounterTable& table)) {
  auto& self = GetInstance();
  u32 kept = 0;
  for (u32 i = 0; i < self.table_count_; i++) {
    if (is_removed(self.tables_[i])) continue;
    self.tables_[kept++] = self.tables_[i];
  }
  self.table_count_ = kept;
}

PokeInfoOnAction* WildEncounter::GetPlaces(EncounterData* data,
                                           EncounterMethod method,
                                           u32* count) {
  switch (method) {
    case EncounterMethod::kWalk:
      *count = SIZE(data->on_walk);
      return data->on_walk;
    case EncounterMethod::kXXX:
      *count = SIZE(data->on_xxx);
      return data->on_xxx;
    case EncounterMethod::kYYY:
      *count = SIZE(data->on_yyy);
      return data->on_yyy;
    case EncounterMethod::kSurf:
      *count = SIZE(data->on_surf);
      return data->on_surf;
    case EncounterMethod::kRockSmash:
      *count = SIZE(data->on_rock_smash);
      return data->on_rock_smash;
    case EncounterMethod::kOldRod:
      *count = SIZE(data->on_old_rod);
      return data->on_old_rod;
    case EncounterMethod::kGoodRod:
      *count = SIZE(data->on_good_rod);
      return data->on_good_rod;
    case EncounterMethod::kSuperRod:
      *count = SIZE(data->on_super_rod);
      return data->on_super_rod;
    case EncounterMethod::kHorde:
      *count = SIZE(data->on_horde);
      return data->on_horde;
    default:
      *count = 0;
      return nullptr;
  }
}

void WildEncounter::ApplyTables(MapId map_id, EncounterData* data) {
  auto& self = GetInstance();
  if (self.table_count_ == 0) return;
  for (u32 i = 0; i < self.table_count_; i++) {
    const EncounterTable& table = self.tables_[i];
    if (table.map_id != map_id) continue;
    if (data->GetRate(table.method) == 0) {
      // The map has no wild Pokémon for this method: the game never reads
      // the table.
      ui::Log::Print(u"map %u: no wild Pokémon for method %u",
                     static_cast<u32>(map_id),
                     static_cast<u32>(table.method));
      continue;
    }
    u32 place_count = 0;
    PokeInfoOnAction* places = GetPlaces(data, table.method, &place_count);
    for (u32 place = 0; place < place_count; place++) {
      const EncounterSlot& slot = table.slots[place % table.slot_count];
      places[place].species = slot.species;
      places[place].form = slot.form;
      places[place].min_level = slot.min_level;
      places[place].max_level =
          slot.max_level < slot.min_level ? slot.min_level : slot.max_level;
    }
    ui::Log::Print(u"map %u: table applied, method %u, %u Pokémon",
                   static_cast<u32>(map_id), static_cast<u32>(table.method),
                   table.slot_count);
  }
}

u16* WildEncounter::GetDexNavTable(EncounterData* data, s32 data_size,
                                u32* count, void* heap,
                                u8 p4, bool p5) {
  if (data_size <= 0 || data == nullptr) return nullptr;

  // The tables of the product first: the callback can still change them.
  ApplyTables(MapManager::GetInstance().GetMap(), data);
  auto& feat = GetInstance();
  feat.on_encounter_table.Emit(data);
  randomizer::Randomizer::PatchEncounters(static_cast<u32>(MapManager::GetInstance().GetMap()), data);
  // The grass of the map, for the 3D grass that starts battles.
  feat.grass_map_ = MapManager::GetInstance().GetMap();
  for (u32 i = 0; i < 12; i++) feat.grass_slots_[i] = data->on_walk[i];
  CopyWaterSlots(data, feat.water_slots_);

  return get_dex_nav_table_hook(data, data_size, count, heap, p4, p5);
}

u32 WildEncounter::GetWaterTable(MapId map_id, PokeInfoOnAction* out,
                                 u32 capacity) {
  auto& feat = GetInstance();
  PokeInfoOnAction raw[14];
  const PokeInfoOnAction* slots = feat.water_slots_;
  if (feat.grass_map_ != map_id) {
    CommonResource& resource = CommonResource::GetInstance();
    if (resource.dex_nav_pack == nullptr) return 0;
    const EncounterData* data = reinterpret_cast<const EncounterData*>(
        resource.dex_nav_pack->GetResource(static_cast<u32>(map_id)));
    if (data == nullptr) return 0;
    CopyWaterSlots(data, raw);
    slots = raw;
  }
  u32 count = 0;
  for (u32 i = 0; i < 14 && count < capacity; i++) {
    if (static_cast<u32>(slots[i].species) == 0) continue;
    out[count++] = slots[i];
  }
  return count;
}

// The chance of an encounter at each step. The game compares a random number
// from 0 to 99 with it: 0 never meets a Pokémon, 100 or more always does.
u32 WildEncounter::GetGrassTable(MapId map_id, PokeInfoOnAction* out, u32 capacity) {
  auto& feat = GetInstance();
  const PokeInfoOnAction* slots = feat.grass_slots_;
  if (feat.grass_map_ != map_id) {
    // The game has not built the table of this map yet: read it in the data
    // of the maps.
    CommonResource& resource = CommonResource::GetInstance();
    if (resource.dex_nav_pack == nullptr) return 0;
    const EncounterData* data = reinterpret_cast<const EncounterData*>(
        resource.dex_nav_pack->GetResource(static_cast<u32>(map_id)));
    if (data == nullptr || data->rate[static_cast<u8>(EncounterMethod::kWalk)] == 0) {
      return 0;
    }
    slots = data->on_walk;
  }
  u32 count = 0;
  for (u32 i = 0; i < 12 && count < capacity; i++) {
    if (static_cast<u32>(slots[i].species) == 0) continue;
    out[count++] = slots[i];
  }
  return count;
}

u32 WildEncounter::GetEncounterChanceHook(void* work, const void* pattern) {
  switch (GetInstance().mode) {
    case Mode::kNever:
      return 0;
    case Mode::kAlways:
      return 10000;
    default:
      return get_encounter_chance_hook(work, pattern);
  }
}

// The level of a wild Pokemon: the average level of the party, plus or minus
// the spread of the levels.
static u8 GetScaledLevel() {
  auto& team = savedata::PokemonTeam::GetInstance();
  if (team.count == 0) return 1;
  f32 sum = 0.0f;
  f32 sum_squares = 0.0f;
  for (u32 i = 0; i < team.count; i++) {
    // The game encrypts the level with the data.
    pokemon::EditPokemon pkm(*team.pokemons[i], false);
    const f32 level = (f32)pkm.GetRuntimeData()->level;
    sum += level;
    sum_squares += level * level;
  }
  const f32 count = (f32)team.count;
  const f32 mean = sum / count;
  const f32 variance = sum_squares / count - mean * mean;
  f32 spread = sqrtf(variance > 0.0f ? variance : 0.0f);
  if (spread < 1.0f) spread = 1.0f;
  const s32 range = (s32)spread;
  s32 level = (s32)mean - range + (s32)core::Utils::GetRandomValue(2 * range + 1);
  level = level < 1 ? 1 : (level > 100 ? 100 : level);
  return (u8)level;
}

bool WildEncounter::GetEncounterPokemonHook(u32 p0, u32 p1) {
  bool result = get_encounter_pokemon_hook(p0, p1);

  if (!core::ProcessManager::GetInstance().IsCurrentProcess(address::kVtable))
    return result;
  PlacedDecorations::OnWildPokemonRolled((WildPokemon*)p0, READ32(p0 + 108));

  auto& feat = GetInstance();
  if (feat.scale_levels) {
    WildPokemon* wild = (WildPokemon*)p0;
    for (u32 i = 0; i < READ32(p0 + 108); i++) wild[i].level = GetScaledLevel();
  }
  if (feat.on_wild_pokemon.IsEmpty()) return result;

  feat.on_wild_pokemon.Emit(MapManager::GetInstance().GetMap(), (WildPokemon*)p0,
                       READ32(p0 + 108));

  return result;
}

} // namespace overworld
