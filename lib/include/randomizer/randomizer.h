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

#pragma once

#include "common.h"
#include "overworld/constant/weather.h"
#include "pokemon/constant/move.h"
#include "pokemon/constant/species.h"
#include "battle/constant/trainer.h"

namespace overworld {
struct EncounterData;
}

namespace pokemon {
struct MoveData;
struct EvolutionData;
struct ShopData;
class Movepool;
} // namespace pokemon

namespace battle {
struct Config;
} // namespace battle

namespace randomizer {

/// How a value is chosen again.
enum class Mode : u8 {
  kOff,     ///< The game keeps its value.
  kFixed,   ///< The seed of the settings gives the values: they are the same each time.
  kDynamic, ///< New values at each start of the game (for the wild Pokémon and the weather: at each change of zone).
};

/// How the six base stats of a species change.
enum class StatsMethod : u8 {
  kShuffle,   ///< The same six values in another order.
  kSameTotal, ///< New values with the same total.
  kAnyTotal,  ///< New values; the total changes by up to 25 percent.
};

/// How a wild Pokémon is replaced.
enum class WildStyle : u8 {
  kEverySlot,  ///< Each place of the table has its own new species.
  kPerSpecies, ///< A species of the table has the same new species in all its places.
};

/// Changes the data of the game by chance: the stats, the types and the
/// abilities of the species, their growth, their catch rate, the moves, the
/// learnsets, the wild Pokémon of a zone and the weather. Every value stays
/// valid: a type, an ability or a move that the game knows, a stat from 5 to 255.
/// Every feature is off until the settings turn it on.
class Randomizer {
  MAKE_SINGLETON(Randomizer)

public:
  static void Initialize();

  /// True while a setting changes the data that the menu shows: then a change
  /// in the menu must not be written in the files of Sango Studio, because it
  /// would keep the new values by chance.
  static bool IsChangingSpecies();
  static bool IsChangingMoves();
  static bool IsChangingMachines();
  static bool IsChangingTypeChart();

  /// Applies the changes of the settings to the table of the species. Call it
  /// at each frame: it works only when a setting, or the table, has changed.
  static void Update();

  /// Changes the data of a move that the game has just loaded.
  static void PatchMove(MoveId move, pokemon::MoveData& data);

  /// Changes the learnset that the game has just loaded.
  static void PatchMovepool(pokemon::Movepool& pool);

  /// Changes the wild Pokémon of the map that the game has just loaded.
  static void PatchEncounters(u32 map, overworld::EncounterData* data);

  /// Changes the Pokémon of the team of the trainer that the game has just made.
  static void PatchTrainerTeam(battle::Config& config, battle::TrainerId trainer);

  /// Changes the species that a Pokémon evolves into (the table that the game
  /// has just loaded).
  static void PatchEvolutions(SpeciesId species, pokemon::EvolutionData& data);

  /// Changes the items of a shop that the game has just loaded. Call it for a
  /// shop of items, not for a shop of Pokémon.
  static void PatchShop(pokemon::ShopData* data);

  /// Returns the weather that the zone has: the same weather when the feature
  /// is off, or when the zone has no weather (a building).
  static overworld::Weather PatchWeather(u32 zone, overworld::Weather weather);

  Mode stats = Mode::kOff;          ///< The six base stats.
  StatsMethod stats_method = StatsMethod::kSameTotal;
  Mode types = Mode::kOff;          ///< The types of a species.
  Mode abilities = Mode::kOff;      ///< The abilities of a species.
  Mode growth = Mode::kOff;         ///< The leveling rate of a species.
  Mode catch_rate = Mode::kOff;     ///< The catch rate of a species.
  Mode moves = Mode::kOff;          ///< The data of the moves (see the four switches below).
  bool keep_move_types = false; ///< With moves: the moves keep their type.
  bool keep_move_power = false; ///< With moves: the moves keep their power.
  bool keep_move_accuracy = false; ///< With moves: the moves keep their accuracy.
  bool keep_move_pp = false; ///< With moves: the moves keep their PP.
  Mode learnsets = Mode::kOff;      ///< The moves that a species learns.
  Mode wild = Mode::kOff;           ///< The wild Pokémon of a zone.
  WildStyle wild_style = WildStyle::kEverySlot;
  bool wild_legendaries = false;    ///< Legendary Pokémon can be a wild Pokémon.
  Mode weather = Mode::kOff;        ///< The weather of a zone (Omega Ruby and Alpha Sapphire).
  Mode machines = Mode::kOff;       ///< The moves of the TMs (Omega Ruby and Alpha Sapphire).
  bool machine_hms = false;         ///< With machines: the HMs too. The story can need them.
  Mode trainers = Mode::kOff;       ///< The species of the Pokémon of the trainers.
  bool any_trainer_strength = false; ///< With trainers: a species of any total of stats, not a similar one.
  bool trainer_moves = false;       ///< With trainers: new moves for each Pokémon.
  bool trainer_items = false;       ///< With trainers: new held items.
  Mode evolutions = Mode::kOff;     ///< The species that a Pokémon evolves into.
  Mode shops = Mode::kOff;          ///< The items of the Poké Marts.
  Mode type_chart = Mode::kOff;     ///< The effectiveness of each type against each type.
  u32 seed = 1;                     ///< The seed of the fixed values.

private:
  /// The value that identifies the settings of the species table.
  static u32 Signature();
  /// The moves of the TMs and the HMs.
  static void UpdateMachines();
  /// The type chart.
  static void UpdateTypeChart();
  /// A number for a feature: from the seed, or from the start of the game.
  static u32 SeedFor(Mode mode, u32 salt);
  /// A new number each time it is called.
  static u32 Fresh();

  u32 boot_seed_ = 0;
  u32 counter_ = 0;
  u32 applied_signature_ = 0;
  u32 applied_move_signature_ = 0;
  u32 applied_pool_signature_ = 0;
  uptr applied_table_ = 0;
  bool has_backup_ = false;
  bool is_applied_ = false;
  u32 applied_machine_signature_ = 0;
  u32 applied_chart_signature_ = 0;
};

} // namespace randomizer
