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
 * @file species_packs.h
 * @brief The species and the forms that Sango Studio installs from packs.
 *
 * Sango Studio owns the data of the species that the game does not have. It
 * writes the file `sdmc:/sango-studio/species/table.bin`. This class reads it
 * at the start, and Reload() reads it again while the game runs. The plugin
 * has no data about these species.
 *
 * The file has a header of 16 bytes (the signature "SSPT", the version 1, the
 * number of species, the number of forms, 4 bytes of zero), then the species
 * (256 bytes each, with the numbers 724, 725...) and then the forms (88 bytes
 * each). The layout is in the structures PackSpecies and PackForm. The
 * writer is `module/pack/src/table.rs` in Sango Studio.
 *
 * A species or a form that was removed in Studio has an empty name and zero
 * data: it keeps its place, so the numbers of the other species stay the same.
 */

#pragma once

#include "common.h"

namespace pokemon {

/// A move that a species of a pack learns by level. The list ends with the
/// move 0.
struct PackMove {
  u16 move;
  u8 level;
  u8 padding;
};

/// An evolution of a species of a pack. An unused place has the species 0.
struct PackEvolution {
  u8 method;
  u8 padding;
  u16 arg;
  u16 species;
};

/// A species of a pack, as the file has it (256 bytes).
struct PackSpecies {
  static constexpr u32 kNameSize = 24;
  static constexpr u32 kMoveMax = 24;
  static constexpr u32 kEvolutionMax = 4;

  u16 species;
  /// Where the model is: 0 to 255 a form of the first carrier species, 256
  /// and more a form of the second carrier, 0x8000 | n the model of the
  /// species n of the game.
  u16 model_form;
  c16 name[kNameSize];
  u8 data[0x50];
  PackMove moves[kMoveMax];
  PackEvolution evolutions[kEvolutionMax];
  u8 padding[4];
};
static_assert(sizeof(PackSpecies) == 256,
              "PackSpecies must have the layout of the file");

/// A form that a pack adds to a species (88 bytes).
struct PackForm {
  u16 species;
  u16 form;
  u16 model_form;
  u8 data[0x50];
  /// What lets a Pokémon of the species change into this form in a battle,
  /// like a Mega Evolution. The 3 high bits are the kind (0 never, 1 no
  /// condition, 2 a held item, 3 a known move, 4 an ability) and the 13 low
  /// bits are the number of the item, of the move or of the ability.
  u16 mega;
};
static_assert(sizeof(PackForm) == 88,
              "PackForm must have the layout of the file");

/// Reads the table of the packs and gives its species and forms.
class SpeciesPacks {
public:
  /// The number of the first species of a pack.
  static constexpr u16 kFirstSpecies = 724;
  /// The most species and forms that the plugin keeps. Sango Studio refuses a
  /// pack that does not fit (the same numbers are in module/pack/src/library.rs).
  static constexpr u32 kMaxSpecies = 384;
  static constexpr u32 kMaxForms = 256;
  /// The file of the cry of the first species of a pack, in the archive of
  /// the cries: the file of a species is this number plus its place. The files
  /// are after the files of the archive. Sango Studio writes them in
  /// `species/cry` (the same number is in module/cry/src/lib.rs).
  static constexpr u32 kFirstCryFile = 5000;

  /// Reads `species/table.bin` from the SD card. It tries one time: the next
  /// calls do nothing. Without the file, there is no species and no form.
  static void Load();

  /// Reads the file again, with the species and the forms that were added. A
  /// species or a form that was removed stays until the next start. Does
  /// nothing and returns false before Load(), or when the file has less species
  /// or forms than before.
  static bool Reload();

  /// Returns the number of species (the places, with the empty ones).
  static u32 SpeciesCount();
  /// Returns the species with this number, or null.
  static const PackSpecies* FindSpecies(u16 species);
  /// Returns the species at this place (0 to SpeciesCount() - 1).
  static const PackSpecies& GetSpecies(u32 index);
  /// Returns true for an empty place: a species that was removed.
  static bool IsEmpty(const PackSpecies& species);

  /// Returns the file of the icon for a species of a pack and a form, in the
  /// archive of the Pokémon icons, or 0xFFFFFFFF when the table of the icons
  /// (`species/icon_map.bin`) has none. Sango Studio writes the table.
  static u32 IconFile(u16 species, u16 form);

  /// Reads the table of the icons again, after a change of Sango Studio.
  static void ReloadIcons();

  /// Makes the game find the icon of a species of a pack in the boxes, the
  /// party and the other lists: the function of the game that gives the file
  /// of an icon knows only the species of the game.
  static void InstallIconHook();

  /// The file of the picture of the first species of a pack, in the archive of
  /// the Pokédex pictures: the file of a species is this number plus its place.
  /// The picture with the other colors is `kPictureShinyOffset` files after.
  /// The files are after the files of the archive. Sango Studio writes them in
  /// `species/picture` (the same numbers are in module/pack/src/library.rs).
  static constexpr u32 kFirstPictureFile = 2100;
  static constexpr u32 kPictureShinyOffset = 1008;
  /// The pictures of the forms that a pack adds: the first file is this number
  /// plus the place of the form (its icon file minus `kFirstFormIconFile`).
  static constexpr u32 kFirstFormPictureFile = 4000;
  static constexpr u32 kFirstFormIconFile = 7000;

  /// Makes the Pokédex show the picture of a species of a pack: the function of
  /// the game that gives the file of a picture knows only the species of the
  /// game. A species without a picture file on the SD card shows no picture.
  static void InstallPictureHook();

  /// The kinds that the last 16 bits of a form (`PackForm::mega`) have for a
  /// form that belongs to a gender (the 3 high bits). A form with a gender never is a
  /// Mega Evolution.
  static constexpr u16 kGenderFemale = 5;
  static constexpr u16 kGenderMale = 6;

  /// Returns true when a pack has at least one form that belongs to a gender.
  /// Without such a form, the hooks of the genders do nothing.
  static bool HasGenderForms();
  /// Returns the number of the form of a species for a gender (`female` true for
  /// the females), or 0 when the packs have none.
  static u32 GenderForm(u16 species, bool female);
  /// Returns true when the form of the species belongs to a gender. `female`
  /// gets true for the females, false for the males.
  static bool FormGender(u16 species, u16 form, bool* female);

  /// Makes the game give a form that belongs to a gender to the Pokémon of that
  /// gender: the function of the game that gives the form of a Pokémon then
  /// returns this form for a Pokémon of the gender whose stored form is the
  /// normal form. The stats, the types and the abilities follow, with the
  /// model, the icon and the picture of the gender. Nothing changes for a species
  /// without such a form.
  static void InstallGenderHook();

  /// Returns the number of forms.
  static u32 FormCount();
  /// Returns the form at this place (0 to FormCount() - 1).
  static const PackForm& GetForm(u32 index);
};

} // namespace pokemon
