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
 * @file fixed_pokemon.h
 * @brief Changes the starters, the gift Pokémon and the static encounters.
 */

#pragma once

#include "common.h"

namespace overworld {

/// Reads sdmc:/sango-studio/static/encounters.csv and gifts.csv and writes
/// their lines in the tables of the game. A line has the number of an entry and
/// its values (see Sango Studio, the page Static Pokémon). An entry without a
/// line keeps the values of the game. The first three gift Pokémon are the
/// starters: the starter choice shows them. Only for ORAS.
struct FixedPokemon {
  /// Reads the files and writes their lines in the tables. Overworld::PatchLoad()
  /// calls it each time that the overworld loads: the tables exist only then.
  static void Update();
};
} // namespace overworld
