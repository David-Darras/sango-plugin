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
 * @file loaded_tables.h
 * @brief The tables of the species that the game keeps after a load.
 */

#pragma once

#include "common.h"
#include "core/memory.h"
#include "pokemon/address.h"
#include "pokemon/native/evolution_table.h"
#include "pokemon/native/mega_evolution_table.h"

namespace pokemon {

/**
 * @brief The evolution, Mega Evolution and experience tables that the game
 *        keeps in memory.
 *
 * The game does not read a table again when it already has it. So a file that
 * changes while the game runs shows only after Forget().
 */
class LoadedTables {
public:
  /// Forgets the tables: the next request of a table reads its file again. Call
  /// it after a change of the files. ORAS only: the other games do nothing.
  STATIC_INLINE void Forget() {
    ForgetEvolutions();
    ForgetExperience();
  }

private:
  /// More places than this in a cache: the memory is not the cache.
  static constexpr u32 kMostPlaces = 256;
  /// No species and no experience table has these numbers.
  static constexpr SpeciesId kNoSpecies = static_cast<SpeciesId>(0);
  static constexpr s32 kNoTable = -1;

  /// An experience table: the number of its leveling rate.
  struct ExperienceTable {
    uptr vtable;
    s32 leveling_rate;
  };

  /// The last tables that the game loaded: a list of places and their number.
  struct EvolutionCache {
    uptr vtable;
    EvolutionTable** places;
    u32 number;
  };
  struct ExperienceCache {
    uptr vtable;
    ExperienceTable** places;
    u8 number;
  };

  /// The object that the pointer at `address` gives, or null.
  template <typename T>
  STATIC_INLINE T* At(uptr address) {
    return address != 0 ? reinterpret_cast<T*>(READ32(address)) : nullptr;
  }

  STATIC_INLINE void ForgetEvolutions() {
    auto* table = At<EvolutionTable>(address::kEvolutionTablePointer);
    if (table != nullptr) table->species = kNoSpecies;
    // The plugin turns the cache of the Mega Evolutions off: the table that the
    // game loaded last is the only copy.
    auto* mega = At<MegaEvolutionTable>(address::kMegaEvolutionTablePointer);
    if (mega != nullptr) mega->species = kNoSpecies;
    auto* cache = At<EvolutionCache>(address::kEvolutionTableCachePointer);
    if (cache == nullptr || cache->places == nullptr ||
        cache->number > kMostPlaces) {
      return;
    }
    for (u32 i = 0; i < cache->number; i++) {
      if (cache->places[i] != nullptr) cache->places[i]->species = kNoSpecies;
    }
  }

  STATIC_INLINE void ForgetExperience() {
    auto* table = At<ExperienceTable>(address::kExperienceTablePointer);
    if (table != nullptr) table->leveling_rate = kNoTable;
    auto* cache = At<ExperienceCache>(address::kExperienceTableCachePointer);
    if (cache == nullptr || cache->places == nullptr) return;
    for (u32 i = 0; i < cache->number; i++) {
      if (cache->places[i] != nullptr) {
        cache->places[i]->leveling_rate = kNoTable;
      }
    }
  }
};

} // namespace pokemon
