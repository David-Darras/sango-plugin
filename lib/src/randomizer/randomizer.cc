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

#include "randomizer/randomizer.h"

#include <3ds/svc.h>

#include "battle/native/config.h"
#include "battle/patch/extension/type_chart.h"
#include "overworld/native/encounter_data.h"
#include "overworld/patch/wild/wild_encounter.h"
#include "pokemon/constant/ability.h"
#include "pokemon/constant/species.h"
#include "pokemon/constant/type.h"
#include "pokemon/edit_pokemon.h"
#include "pokemon/native/ability_slot.h"
#include "pokemon/native/evolution_data.h"
#include "pokemon/native/item_data.h"
#include "pokemon/native/move_data.h"
#include "pokemon/native/shop_data.h"
#include "pokemon/native/technical_machine_table.h"
#include "pokemon/patch/machine_moves.h"
#include "savedata/native/pokemon_team.h"
#include "pokemon/native/movepool.h"
#include "pokemon/native/species_data.h"
#include "ui/log.h"

namespace randomizer {
namespace {

using pokemon::SpeciesData;

/// The most entries of the table that the feature changes: the species, and
/// the forms where the table of the game has them.
constexpr u32 kTableLimit = GAME_CONSTANT(722, 826);
/// The number of the species.
constexpr u32 kSpeciesLimit = 722;
/// The most stat points of a species.
constexpr u32 kMinStat = 5;
constexpr u32 kMaxStat = 255;

/// A small generator of numbers. It is the same on every console.
class Rng {
public:
  explicit Rng(u32 seed) : state_(seed != 0 ? seed : 0x9E3779B9u) {
    Next();
    Next();
  }

  u32 Next() {
    state_ ^= state_ << 13;
    state_ ^= state_ >> 17;
    state_ ^= state_ << 5;
    return state_;
  }

  /// A number from 0 to `count - 1`.
  u32 Below(u32 count) { return count == 0 ? 0 : Next() % count; }

  /// A number from `low` to `high`.
  s32 Between(s32 low, s32 high) {
    return low + static_cast<s32>(Below(static_cast<u32>(high - low + 1)));
  }

private:
  u32 state_;
};

u32 Mix(u32 a, u32 b) {
  u32 h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u);
  h ^= h >> 16;
  h *= 0x85EBCA6Bu;
  h ^= h >> 13;
  h *= 0xC2B2AE35u;
  h ^= h >> 16;
  return h;
}

// Salts: one for each feature, so that two features never follow the same numbers.
constexpr u32 kSaltStats = 0x1001;
constexpr u32 kSaltTypes = 0x1002;
constexpr u32 kSaltAbilities = 0x1003;
constexpr u32 kSaltGrowth = 0x1004;
constexpr u32 kSaltCatch = 0x1005;
constexpr u32 kSaltMoves = 0x1006;
constexpr u32 kSaltLearnsets = 0x1007;
constexpr u32 kSaltWild = 0x1008;
constexpr u32 kSaltWeather = 0x1009;
constexpr u32 kSaltMachines = 0x100A;
constexpr u32 kSaltTrainers = 0x100B;
constexpr u32 kSaltEvolutions = 0x100C;
constexpr u32 kSaltShops = 0x100D;
constexpr u32 kSaltChart = 0x100E;
constexpr u32 kSaltTrainerMoves = 0x100F;
constexpr u32 kSaltTrainerItems = 0x1010;

/// The TMs and the HMs of Omega Ruby and Alpha Sapphire.
constexpr u32 kTmCount = 100;
constexpr u32 kMachineCount = 107;
u16 machine_backup[kMachineCount];
bool has_machine_backup = false;

/// The type chart of the game, before the feature.
constexpr u32 kChartTypes = 18;
battle::TypeMultiplier chart_backup[kChartTypes][kChartTypes];
bool has_chart_backup = false;

/// What the table of the game had before the features.
struct Backup {
  u8 stats[6];
  TypeId type_1;
  TypeId type_2;
  u8 catch_rate;
  pokemon::LevelingRate leveling_rate;
  AbilityId ability[3];
};

Backup backup[kTableLimit];

constexpr u32 kTypeCount = static_cast<u32>(TypeId::kCount);

/// The most important states: a species with 1 HP (Shedinja) keeps its stats.
bool IsFixedHp(const Backup& entry) { return entry.stats[0] == 1; }

u8* Stats(SpeciesData& data) { return &data.base_hp; }

/// Gives `total` points to six stats, each one from 5 to 255.
void Distribute(Rng& rng, u32 total, u8* out) {
  if (total < 6 * kMinStat) total = 6 * kMinStat;
  if (total > 6 * kMaxStat) total = 6 * kMaxStat;
  u32 weight[6];
  u32 sum = 0;
  for (u32 i = 0; i < 6; i++) {
    weight[i] = 20 + rng.Below(100);
    sum += weight[i];
  }
  s32 given = 0;
  for (u32 i = 0; i < 6; i++) {
    u32 value = total * weight[i] / sum;
    if (value < kMinStat) value = kMinStat;
    if (value > kMaxStat) value = kMaxStat;
    out[i] = static_cast<u8>(value);
    given += value;
  }
  // The rounding and the limits leave a difference: give it to random stats.
  s32 difference = static_cast<s32>(total) - given;
  for (u32 guard = 0; difference != 0 && guard < 5000; guard++) {
    const u32 i = rng.Below(6);
    if (difference > 0 && out[i] < kMaxStat) {
      out[i]++;
      difference--;
    } else if (difference < 0 && out[i] > kMinStat) {
      out[i]--;
      difference++;
    }
  }
}

/// True for an ability that works only for some species or forms.
bool IsBadAbility(u32 ability) {
  switch (ability) {
    case 59:  // Forecast.
    case 121: // Multitype.
    case 122: // Flower Gift.
    case 161: // Zen Mode.
    case 176: // Stance Change.
    case 189: // The abilities of the primal forms.
    case 190:
    case 191:
      return true;
    default:
      return false;
  }
}

AbilityId PickAbility(Rng& rng) {
  const u32 count = static_cast<u32>(AbilityId::kCount);
  for (u32 guard = 0; guard < 200; guard++) {
    const u32 ability = 1 + rng.Below(count - 1);
    if (!IsBadAbility(ability)) return static_cast<AbilityId>(ability);
  }
  return static_cast<AbilityId>(1);
}

/// A catch rate that the games use.
u8 PickCatchRate(Rng& rng) {
  static const u8 kRates[] = {3, 25, 45, 60, 75, 90, 120, 150, 190, 235, 255};
  return kRates[rng.Below(sizeof(kRates))];
}

/// The moves that a learnset never gets: the move that a Pokémon uses without PP.
bool IsBadLearnedMove(u32 move) { return move == 0 || move == 165; }

/// The moves whose type or power the game computes: they keep their data.
bool IsSpecialMove(u32 move) {
  switch (move) {
    case 165: // The move that has no PP.
    case 237: // The move that uses the stats of the user.
    case 311: // The move of the weather.
    case 363: // The move of the item.
    case 449: // The move of the plate.
    case 546: // The move of the drive.
      return true;
    default:
      return false;
  }
}

/// A species that the player can find in the wild: not a Pokémon of a legend.
bool IsLegendary(u32 species) {
  return (species >= 144 && species <= 146) || species == 150 ||
         species == 151 || (species >= 243 && species <= 251) ||
         (species >= 377 && species <= 386) ||
         (species >= 480 && species <= 494) ||
         (species >= 638 && species <= 649) ||
         (species >= 716 && species <= 721);
}


/// Total of the six base stats of a species of the table.
u32 StatTotal(const SpeciesData* table, u32 species) {
  u32 total = 0;
  for (u32 s = 0; s < 6; s++) total += (&table[species].base_hp)[s];
  return total;
}

/// A move that a Pokémon can have: not the move without PP.
MoveId PickMove(Rng& rng) {
  const u32 count = static_cast<u32>(MoveId::kCount);
  for (u32 guard = 0; guard < 100; guard++) {
    const u32 move = 1 + rng.Below(count - 1);
    if (!IsBadLearnedMove(move)) return static_cast<MoveId>(move);
  }
  return static_cast<MoveId>(1);
}

/// A species for the place of `old_species`: a Pokémon of a legend stays one,
/// and with `similar` the total of the stats stays near.
u32 PickSpecies(Rng& rng, u32 old_species, bool similar) {
  const SpeciesData* table = SpeciesData::GetTable();
  const u32 old_total = table != nullptr ? StatTotal(table, old_species) : 0;
  u32 species = 1;
  for (u32 guard = 0; guard < 300; guard++) {
    species = 1 + rng.Below(kSpeciesLimit - 1);
    if (IsLegendary(species) != IsLegendary(old_species)) continue;
    if (similar && table != nullptr && old_total != 0 && guard < 250) {
      const u32 total = StatTotal(table, species);
      if (total * 100 < old_total * 80 || total * 100 > old_total * 120) continue;
    }
    break;
  }
  return species;
}

} // namespace

void Randomizer::Initialize() {
  auto& self = GetInstance();
  const u64 tick = svcGetSystemTick();
  self.boot_seed_ = Mix(static_cast<u32>(tick), static_cast<u32>(tick >> 32));
}

u32 Randomizer::SeedFor(Mode mode, u32 salt) {
  auto& self = GetInstance();
  return Mix(mode == Mode::kFixed ? self.seed : self.boot_seed_, salt);
}

u32 Randomizer::Fresh() {
  auto& self = GetInstance();
  const u64 tick = svcGetSystemTick();
  self.counter_++;
  return Mix(Mix(static_cast<u32>(tick), self.boot_seed_), self.counter_);
}

u32 Randomizer::Signature() {
  auto& self = GetInstance();
  u32 value = Mix(static_cast<u32>(self.stats), static_cast<u32>(self.stats_method));
  value = Mix(value, static_cast<u32>(self.types));
  value = Mix(value, static_cast<u32>(self.abilities));
  value = Mix(value, static_cast<u32>(self.growth));
  value = Mix(value, static_cast<u32>(self.catch_rate));
  value = Mix(value, self.seed);
  value = Mix(value, self.boot_seed_);
  return value;
}

void Randomizer::Update() {
  auto& self = GetInstance();
  UpdateMachines();
  UpdateTypeChart();
  // The data that the game keeps for the moves and the learnsets: it loads it
  // again after a change of the settings.
  const u32 move_signature =
      Mix(Mix(static_cast<u32>(self.moves),
              !self.keep_move_types * 8u + !self.keep_move_power * 4u +
                  !self.keep_move_accuracy * 2u + !self.keep_move_pp),
          Mix(SeedFor(self.moves, 0), 0));
  if (move_signature != self.applied_move_signature_) {
    self.applied_move_signature_ = move_signature;
    pokemon::MoveData::ForgetLoaded();
  }
  const u32 pool_signature =
      Mix(static_cast<u32>(self.learnsets), SeedFor(self.learnsets, 1));
  if (pool_signature != self.applied_pool_signature_) {
    self.applied_pool_signature_ = pool_signature;
    pokemon::Movepool::ForgetLoaded();
  }

  const bool any = self.stats != Mode::kOff || self.types != Mode::kOff ||
                   self.abilities != Mode::kOff || self.growth != Mode::kOff ||
                   self.catch_rate != Mode::kOff;
  SpeciesData* table = SpeciesData::GetTable();
  // The table is not ready until the first species has stats.
  if (table == nullptr || table[1].base_hp == 0) return;
  if (!any && !self.is_applied_) return;

  const u32 signature = any ? Signature() : 0;
  if (self.is_applied_ == any && self.applied_table_ == reinterpret_cast<uptr>(table) &&
      self.applied_signature_ == signature) {
    return;
  }

  // The values of the game, before the first change.
  if (!self.has_backup_) {
    for (u32 i = 0; i < kTableLimit; i++) {
      SpeciesData& data = table[i];
      Backup& entry = backup[i];
      for (u32 s = 0; s < 6; s++) entry.stats[s] = Stats(data)[s];
      entry.type_1 = data.type_1;
      entry.type_2 = data.type_2;
      entry.catch_rate = data.catch_rate;
      entry.leveling_rate = data.leveling_rate;
      for (u32 a = 0; a < 3; a++) entry.ability[a] = data.ability[a];
    }
    self.has_backup_ = true;
  }

  // Back to the game, then the new values.
  for (u32 i = 1; i < kTableLimit; i++) {
    SpeciesData& data = table[i];
    const Backup& entry = backup[i];
    for (u32 s = 0; s < 6; s++) Stats(data)[s] = entry.stats[s];
    data.type_1 = entry.type_1;
    data.type_2 = entry.type_2;
    data.catch_rate = entry.catch_rate;
    data.leveling_rate = entry.leveling_rate;
    for (u32 a = 0; a < 3; a++) data.ability[a] = entry.ability[a];
  }

  if (any) {
    for (u32 i = 1; i < kTableLimit; i++) {
      SpeciesData& data = table[i];
      const Backup& entry = backup[i];
      // An entry without stats is not a species.
      u32 total = 0;
      for (u32 s = 0; s < 6; s++) total += entry.stats[s];
      if (total == 0) continue;

      if (self.stats != Mode::kOff && !IsFixedHp(entry)) {
        Rng rng(Mix(SeedFor(self.stats, kSaltStats), i));
        u8* stats = Stats(data);
        switch (self.stats_method) {
          case StatsMethod::kShuffle:
            for (u32 s = 5; s > 0; s--) {
              const u32 other = rng.Below(s + 1);
              const u8 swap = stats[s];
              stats[s] = stats[other];
              stats[other] = swap;
            }
            break;
          case StatsMethod::kSameTotal:
            Distribute(rng, total, stats);
            break;
          case StatsMethod::kAnyTotal:
            Distribute(rng, total * static_cast<u32>(rng.Between(75, 125)) / 100,
                       stats);
            break;
        }
      }

      if (self.types != Mode::kOff &&
          static_cast<u32>(entry.type_1) < kTypeCount &&
          static_cast<u32>(entry.type_2) <= kTypeCount) {
        Rng rng(Mix(SeedFor(self.types, kSaltTypes), i));
        const u32 first = rng.Below(kTypeCount);
        u32 second = first;
        if (entry.type_1 != entry.type_2) {
          // A second type that is not the first one.
          second = rng.Below(kTypeCount - 1);
          if (second >= first) second++;
        }
        data.type_1 = static_cast<TypeId>(first);
        data.type_2 = static_cast<TypeId>(second);
      }

      if (self.abilities != Mode::kOff &&
          static_cast<u32>(entry.ability[0]) != 0) {
        Rng rng(Mix(SeedFor(self.abilities, kSaltAbilities), i));
        const AbilityId first = PickAbility(rng);
        data.ability[0] = first;
        if (entry.ability[1] == static_cast<AbilityId>(0)) {
          data.ability[1] = static_cast<AbilityId>(0);
        } else if (entry.ability[1] == entry.ability[0]) {
          data.ability[1] = first;
        } else {
          AbilityId second = PickAbility(rng);
          for (u32 guard = 0; second == first && guard < 20; guard++) {
            second = PickAbility(rng);
          }
          data.ability[1] = second;
        }
        // A hidden ability stays a hidden ability.
        data.ability[2] = entry.ability[2] == static_cast<AbilityId>(0)
                              ? static_cast<AbilityId>(0)
                              : PickAbility(rng);
      }

      if (self.growth != Mode::kOff) {
        Rng rng(Mix(SeedFor(self.growth, kSaltGrowth), i));
        data.leveling_rate = static_cast<pokemon::LevelingRate>(rng.Below(6));
      }

      if (self.catch_rate != Mode::kOff) {
        Rng rng(Mix(SeedFor(self.catch_rate, kSaltCatch), i));
        data.catch_rate = PickCatchRate(rng);
      }
    }
  }

  self.is_applied_ = any;
  self.applied_table_ = reinterpret_cast<uptr>(table);
  self.applied_signature_ = signature;
  if (any) {
    ui::Log::Print(u"Randomizer: species table changed");
  } else {
    ui::Log::Print(u"Randomizer: species table restored");
  }
}

bool Randomizer::IsChangingSpecies() {
  const auto& self = GetInstance();
  return self.stats != Mode::kOff || self.types != Mode::kOff ||
         self.abilities != Mode::kOff || self.growth != Mode::kOff ||
         self.catch_rate != Mode::kOff;
}

bool Randomizer::IsChangingMoves() { return GetInstance().moves != Mode::kOff; }

bool Randomizer::IsChangingMachines() {
  return GetInstance().machines != Mode::kOff;
}

bool Randomizer::IsChangingTypeChart() {
  return GetInstance().type_chart != Mode::kOff;
}

void Randomizer::UpdateMachines() {
#ifdef GAME_ORAS
  auto& self = GetInstance();
  // The file of the Studio gives its moves first: they are the moves to change.
  if (!pokemon::MachineMoves::IsLoaded()) return;
  const u32 signature =
      self.machines == Mode::kOff
          ? 0
          : Mix(Mix(static_cast<u32>(self.machines), self.machine_hms ? 1u : 0u),
                SeedFor(self.machines, kSaltMachines));
  if (signature == self.applied_machine_signature_) return;
  self.applied_machine_signature_ = signature;
  MoveId* table = pokemon::TechnicalMachineTable::GetTable();
  if (!has_machine_backup) {
    for (u32 i = 0; i < kMachineCount; i++) {
      machine_backup[i] = static_cast<u16>(table[i]);
    }
    has_machine_backup = true;
  }
  for (u32 i = 0; i < kMachineCount; i++) {
    table[i] = static_cast<MoveId>(machine_backup[i]);
  }
  if (self.machines == Mode::kOff) return;
  Rng rng(SeedFor(self.machines, kSaltMachines));
  const u32 last = self.machine_hms ? kMachineCount : kTmCount;
  for (u32 i = 0; i < last; i++) {
    for (u32 guard = 0; guard < 200; guard++) {
      const MoveId move = PickMove(rng);
      // A move is in one machine only.
      bool is_known = false;
      for (u32 k = 0; k < i; k++) {
        if (table[k] == move) is_known = true;
      }
      if (is_known) continue;
      table[i] = move;
      break;
    }
  }
#endif
}

void Randomizer::UpdateTypeChart() {
  auto& self = GetInstance();
  const u32 signature = self.type_chart == Mode::kOff
                            ? 0
                            : Mix(static_cast<u32>(self.type_chart),
                                  SeedFor(self.type_chart, kSaltChart));
  if (signature == self.applied_chart_signature_) return;
  self.applied_chart_signature_ = signature;
  if (!has_chart_backup) {
    for (u32 a = 0; a < kChartTypes; a++) {
      for (u32 d = 0; d < kChartTypes; d++) {
        chart_backup[a][d] = battle::TypeChart::Get(static_cast<TypeId>(a),
                                                    static_cast<TypeId>(d));
      }
    }
    has_chart_backup = true;
  }
  Rng rng(SeedFor(self.type_chart, kSaltChart));
  for (u32 a = 0; a < kChartTypes; a++) {
    for (u32 d = 0; d < kChartTypes; d++) {
      battle::TypeMultiplier value = chart_backup[a][d];
      if (self.type_chart != Mode::kOff) {
        // 6 percent of the cells have no effect, 22 percent are not very
        // effective, 22 percent are super effective, the others are normal.
        const u32 roll = rng.Below(100);
        value = roll < 6    ? battle::TypeMultiplier::k0
                : roll < 28 ? battle::TypeMultiplier::k05
                : roll < 50 ? battle::TypeMultiplier::k2
                            : battle::TypeMultiplier::k1;
      }
      battle::TypeChart::Set(static_cast<TypeId>(a), static_cast<TypeId>(d), value);
    }
  }
}

void Randomizer::PatchTrainerTeam(battle::Config& config, battle::TrainerId trainer) {
  auto& self = GetInstance();
  if (self.trainers == Mode::kOff) return;
  savedata::PokemonTeam* opponents = config.pokemon_teams[1];
  if (opponents == nullptr || opponents->count == 0) return;
  pokemon::EditTeam edit(opponents->pokemons, opponents->count);
  const u32 trainer_id = static_cast<u32>(trainer);
  for (u32 i = 0; i < edit.Count(); i++) {
    pokemon::CoreData& core = edit[i];
    const u32 old_species = static_cast<u32>(core.species);
    if (old_species == 0 || old_species >= kSpeciesLimit) continue;
    const u32 key = Mix(trainer_id, i);
    Rng rng(Mix(SeedFor(self.trainers, kSaltTrainers), key));
    const u32 species = PickSpecies(rng, old_species, !self.any_trainer_strength);
    core.species = static_cast<SpeciesId>(species);
    core.form = FormId::kNormal;
    core.ResetNickname();
    const pokemon::SpeciesData& data = pokemon::SpeciesData::GetInstance(core.species, core.form);
    if (data.gender_ratio == 255) {
      core.gender = Gender::kUnknown;
    } else if (data.gender_ratio == 0) {
      core.gender = Gender::kMale;
    } else if (data.gender_ratio == 254) {
      core.gender = Gender::kFemale;
    } else if (core.gender == Gender::kUnknown) {
      core.gender = Gender::kMale;
    }
    pokemon::AdjustAbilityToSpecies(core);
    if (self.trainer_moves) {
      Rng moves(Mix(SeedFor(self.trainers, kSaltTrainerMoves), key));
      MoveId picked[4];
      for (u32 m = 0; m < 4; m++) {
        for (u32 guard = 0; guard < 50; guard++) {
          picked[m] = PickMove(moves);
          bool is_known = false;
          for (u32 k = 0; k < m; k++) {
            if (picked[k] == picked[m]) is_known = true;
          }
          if (!is_known) break;
        }
      }
      core.SetMoves(picked[0], picked[1], picked[2], picked[3]);
      for (u32 m = 0; m < 4; m++) {
        core.pp[m] = pokemon::MoveData::GetInstance(picked[m]).base_pp;
        core.pp_up_count[m] = 0;
      }
    }
    if (self.trainer_items && core.item != ItemId::kNone) {
      Rng items(Mix(SeedFor(self.trainers, kSaltTrainerItems), key));
      for (u32 guard = 0; guard < 80; guard++) {
        const ItemId item = static_cast<ItemId>(1 + items.Below(static_cast<u32>(ItemId::kCount) - 1));
        pokemon::ItemData item_data(item);
        if (item_data.hold_effect != 0 && !item_data.is_key_item) {
          core.item = item;
          break;
        }
      }
    }
  }
}

void Randomizer::PatchEvolutions(SpeciesId species, pokemon::EvolutionData& data) {
  auto& self = GetInstance();
  const u32 id = static_cast<u32>(species);
  if (self.evolutions == Mode::kOff || id == 0 || id >= kSpeciesLimit) return;
  for (u32 i = 0; i < 8; i++) {
    if (data.data[i].method == pokemon::EvolutionMethod::kNone ||
        static_cast<u32>(data.data[i].species) == 0) {
      continue;
    }
    Rng rng(Mix(SeedFor(self.evolutions, kSaltEvolutions), id * 8 + i));
    u32 next = id;
    for (u32 guard = 0; guard < 50 && next == id; guard++) {
      next = PickSpecies(rng, static_cast<u32>(data.data[i].species), false);
    }
    data.data[i].species = static_cast<SpeciesId>(next);
  }
}

void Randomizer::PatchShop(pokemon::ShopData* data) {
  auto& self = GetInstance();
  if (self.shops == Mode::kOff || data == nullptr) return;
  for (u32 i = 0; i < data->count && i < pokemon::ShopData::kMaxItems; i++) {
    const u32 old_item = static_cast<u32>(data->items[i].id);
    if (old_item == 0) continue;
    Rng rng(Mix(SeedFor(self.shops, kSaltShops), Mix(old_item, i)));
    for (u32 guard = 0; guard < 80; guard++) {
      const ItemId item = static_cast<ItemId>(1 + rng.Below(static_cast<u32>(ItemId::kCount) - 1));
      pokemon::ItemData item_data(item);
      // An item with a price, and that is not a key item.
      if (item_data.price == 0 || item_data.is_key_item) continue;
      bool is_known = false;
      for (u32 k = 0; k < i; k++) {
        if (data->items[k].id == item) is_known = true;
      }
      if (is_known) continue;
      data->items[i].id = item;
      break;
    }
  }
}

void Randomizer::PatchMove(MoveId move, pokemon::MoveData& data) {
  auto& self = GetInstance();
  const u32 id = static_cast<u32>(move);
  if (self.moves == Mode::kOff || id == 0 || IsSpecialMove(id) ||
      id >= static_cast<u32>(MoveId::kCount)) {
    return;
  }
  Rng rng(Mix(SeedFor(self.moves, kSaltMoves), id));
  if (!self.keep_move_types && static_cast<u32>(data.type) < kTypeCount) {
    data.type = static_cast<TypeId>(rng.Below(kTypeCount));
  }
  // A power of 0 or 1 is a move that does not use it: a status move, a move
  // with a fixed damage.
  if (!self.keep_move_power && data.power > 1) {
    u32 power = data.power * static_cast<u32>(rng.Between(50, 150)) / 100;
    power = (power + 2) / 5 * 5;
    if (power < 10) power = 10;
    if (power > 250) power = 250;
    data.power = static_cast<u8>(power);
  }
  // 101 is a move that never misses, 0 a move that does not use it.
  if (!self.keep_move_accuracy && data.accuracy != 0 && data.accuracy <= 100) {
    s32 accuracy = static_cast<s32>(data.accuracy) + rng.Between(-15, 10);
    if (accuracy < 40) accuracy = 40;
    if (accuracy > 100) accuracy = 100;
    data.accuracy = static_cast<u8>(accuracy);
  }
  if (!self.keep_move_pp && data.base_pp > 1) {
    data.base_pp = static_cast<u8>(5 * rng.Between(1, 8));
  }
}

void Randomizer::PatchMovepool(pokemon::Movepool& pool) {
  auto& self = GetInstance();
  if (self.learnsets == Mode::kOff || pool.entry == nullptr) return;
  const u32 species = static_cast<u32>(pool.species);
  if (species == 0 || species >= kSpeciesLimit) return;
  Rng rng(Mix(SeedFor(self.learnsets, kSaltLearnsets),
              species * 64 + (static_cast<u32>(pool.form) & 63)));
  const u32 move_count = static_cast<u32>(MoveId::kCount);
  for (u32 i = 0; i < pool.count; i++) {
    for (u32 guard = 0; guard < 40; guard++) {
      const u32 move = 1 + rng.Below(move_count - 1);
      if (IsBadLearnedMove(move)) continue;
      // The same move is not twice in a learnset.
      bool is_known = false;
      for (u32 k = 0; k < i; k++) {
        if (static_cast<u32>(pool.entry[k].move) == move) is_known = true;
      }
      if (is_known) continue;
      pool.entry[i].move = static_cast<MoveId>(move);
      break;
    }
  }
}

void Randomizer::PatchEncounters(u32 map, overworld::EncounterData* data) {
  auto& self = GetInstance();
  if (self.wild == Mode::kOff || data == nullptr) return;
  // One seed for the zone: the same one each time for fixed values, a new one
  // each time the game loads the zone for dynamic values.
  const u32 zone_seed = self.wild == Mode::kFixed
                            ? Mix(self.seed, Mix(kSaltWild, map))
                            : Mix(Fresh(), kSaltWild);
  Rng rng(zone_seed);
  for (u32 m = 0; m < static_cast<u32>(overworld::EncounterMethod::kMax); m++) {
    u32 count = 0;
    overworld::PokeInfoOnAction* places = overworld::WildEncounter::GetPlaces(
        data, static_cast<overworld::EncounterMethod>(m), &count);
    if (places == nullptr) continue;
    for (u32 place = 0; place < count; place++) {
      const u32 old_species = static_cast<u32>(places[place].species);
      if (old_species == 0) continue;
      Rng pick(self.wild_style == WildStyle::kPerSpecies
                   ? Mix(zone_seed, old_species)
                   : rng.Next());
      u32 species = 1;
      for (u32 guard = 0; guard < 100; guard++) {
        species = 1 + pick.Below(kSpeciesLimit - 1);
        if (self.wild_legendaries || !IsLegendary(species)) break;
      }
      places[place].species = static_cast<SpeciesId>(species);
      places[place].form = FormId::kNormal;
    }
  }
}

overworld::Weather Randomizer::PatchWeather(u32 zone, overworld::Weather weather) {
#ifdef GAME_XY
  (void)zone;
  return weather;
#else
  auto& self = GetInstance();
  if (self.weather == Mode::kOff || weather == overworld::Weather::kNone) {
    return weather;
  }
  static const overworld::Weather kAllowed[] = {
      overworld::Weather::kSunny,     overworld::Weather::kRainy,
      overworld::Weather::kThunderstorm, overworld::Weather::kMisty,
      overworld::Weather::kAsh,       overworld::Weather::kSandstorm,
      overworld::Weather::kCloudy,
  };
  const u32 seed = self.weather == Mode::kFixed
                       ? Mix(self.seed, Mix(kSaltWeather, zone))
                       : Mix(Fresh(), kSaltWeather);
  Rng rng(seed);
  return kAllowed[rng.Below(sizeof(kAllowed) / sizeof(kAllowed[0]))];
#endif
}

} // namespace randomizer
