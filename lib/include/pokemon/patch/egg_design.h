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
 * @file egg_design.h
 * @brief Gives the Egg of a species the look of another model.
 */

#pragma once

#include "common.h"

namespace pokemon {

/**
 * @brief Changes how the Egg of a species looks.
 *
 * The file `species/egg_designs.csv` of Sango Studio on the SD card has one line
 * `species,form,design_species,design_form`:
 * - `species` and `form` are the Egg: the form is -1 for all the forms.
 * - `design_species` and `design_form` are the model that the Egg shows (the
 *   3D model and the icon). It can be the model of any species, or an Egg
 *   model that a pack added as a species.
 * A line that starts with `#` is a comment. An Egg without a line keeps the
 * look of the game.
 *
 * The setting is EggDesign::is_enabled. ORAS only.
 */
class EggDesign {
  MAKE_SINGLETON(EggDesign)

public:
  bool is_enabled = false;

  /// The most lines of the file.
  static constexpr u32 kMaxEntries = 256;

  /// Reads the file again. Call it after a change of the file.
  static void Reload();

  /// Gives the design of an Egg. Returns false when the Egg keeps its look.
  static bool Find(SpeciesId species, FormId form, SpeciesId& design_species,
                   FormId& design_form);

  /// Changes the request of a model: an Egg that has a design asks for the
  /// model of its design.
  static void PatchModelRequest(PokeInfo* info);

  /// The file of the Egg of the hatching sequence for the Pokémon that hatches:
  /// `species/hatch/<design species>_<design form>.bin` of Sango Studio. Gives
  /// its path and returns its size in bytes, or returns 0 when the sequence
  /// keeps the Egg of the game. The game asks it when it reads the file of the
  /// Egg of the sequence.
  static u32 FindHatchFile(const c16*& path);
};

} // namespace pokemon
