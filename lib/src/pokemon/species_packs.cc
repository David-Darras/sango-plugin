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
 * @file species_packs.cc
 * @brief Reads the species and the forms that Sango Studio installs.
 *
 * The declarations are in pokemon/patch/species_packs.h.
 */

#include "pokemon/patch/species_packs.h"

#include <cstdlib>
#include <cstring>

#include "core/hook.h"
#include "core/patch/files/archive.h"
#include "core/debug/problems.h"
#include "pokemon/address.h"
#include "pokemon/patch/egg_design.h"
#include "system/native/file.h"

namespace pokemon {
namespace {

constexpr u32 kHeaderSize = 16;
constexpr u32 kSignature = 0x54505353; // 'SSPT'
constexpr u32 kVersion = 2;

// The lists take their room on the heap when a table file is read: without
// Sango Studio files they use no memory.
PackSpecies* species_list = nullptr;
PackForm* form_list = nullptr;
PackSpecies empty_species = {};
PackForm empty_form = {};

bool EnsureLists() {
  if (species_list == nullptr) {
    species_list = static_cast<PackSpecies*>(
        std::calloc(SpeciesPacks::kMaxSpecies, sizeof(PackSpecies)));
  }
  if (form_list == nullptr) {
    form_list = static_cast<PackForm*>(
        std::calloc(SpeciesPacks::kMaxForms, sizeof(PackForm)));
  }
  return species_list != nullptr && form_list != nullptr;
}
u32 species_count = 0;
u32 form_count = 0;
bool is_tried = false;

// The function of the game that gives the file of an icon: the species, the
// form, the gender, the egg flag, the animation and the flip flag.
core::Hook<u32(u32, u32, u32, bool, u32, bool)> icon_file_hook;

// The game knows the species up to 721 (and the eggs 722 and 723). For a
// species of a pack the table of the icons gives the file, the file of the
// form 0 when the form has none. Without a file the game gets the icon of the
// species 0.
u32 GetIconFileHook(u32 species, u32 form, u32 gender, bool egg, u32 animation,
                    bool flip) {
  // An Egg with a design shows the icon of its design.
  if (egg) {
    SpeciesId design_species;
    FormId design_form;
    if (EggDesign::Find(static_cast<SpeciesId>(species),
                        static_cast<FormId>(form), design_species,
                        design_form)) {
      species = static_cast<u32>(design_species);
      form = static_cast<u32>(design_form);
      egg = false;
    }
  }
  // A form that a pack adds to a species of the game has its icon in the table.
  if (species < SpeciesPacks::kFirstSpecies && form != 0 && !egg) {
    const u32 file = SpeciesPacks::IconFile(static_cast<u16>(species),
                                            static_cast<u16>(form));
    if (file != 0xFFFFFFFF) return file;
    // A form that belongs to a gender shows the icon of that gender of the normal form.
    bool female = false;
    if (SpeciesPacks::FormGender(static_cast<u16>(species),
                              static_cast<u16>(form), &female)) {
      form = 0;
      gender = female ? 1 : 0;
    }
  }
  if (species >= SpeciesPacks::kFirstSpecies && !egg) {
    u32 file = SpeciesPacks::IconFile(static_cast<u16>(species),
                                      static_cast<u16>(form));
    if (file == 0xFFFFFFFF && form != 0) {
      file = SpeciesPacks::IconFile(static_cast<u16>(species), 0);
    }
    if (file != 0xFFFFFFFF) return file;
    species = 0;
  }
  return icon_file_hook(species, form, gender, egg, animation, flip);
}

// The function of the game that gives the file of a Pokédex picture. Its
// parameter is a structure: the species (u16), the form (u8), the gender (u8) and
// the flag of the other colors (u8).
core::Hook<u32(const u8*)> picture_file_hook;

// A species of a pack has its picture in the files after the files of the
// archive. Without the file on the SD card the game gets 0, as for a species
// that it does not know (the Pokédex then shows the picture of an unknown
// Pokémon).
u32 GetPictureFileHook(const u8* param) {
  u16 species;
  std::memcpy(&species, param, sizeof(species));
  // A form that belongs to a gender shows the picture of that gender of the normal
  // form, unless the form has a picture of its own.
  u8 own[16];
  bool female = false;
  if (param[2] != 0 && species < SpeciesPacks::kFirstSpecies &&
      SpeciesPacks::FormGender(species, param[2], &female) &&
      SpeciesPacks::IconFile(species, param[2]) == 0xFFFFFFFF) {
    std::memcpy(own, param, sizeof(own));
    own[2] = 0;
    own[3] = female ? 1 : 0;
    return picture_file_hook(own);
  }
  // A form that a pack adds has its picture in the files after the pictures
  // of the species: its place is the one of its icon in the table.
  if (param[2] != 0) {
    SpeciesPacks::Load();
    const u32 icon = SpeciesPacks::IconFile(species, param[2]);
    if (icon != 0xFFFFFFFF && icon >= SpeciesPacks::kFirstFormIconFile) {
      u32 file = SpeciesPacks::kFirstFormPictureFile +
                 (icon - SpeciesPacks::kFirstFormIconFile);
      if (param[4] != 0) file += SpeciesPacks::kPictureShinyOffset;
      if (core::Archive::HasStudioFile(core::ArchiveId::kPokemonPicture, file))
        return file;
    }
  }
  if (species < SpeciesPacks::kFirstSpecies) return picture_file_hook(param);
  SpeciesPacks::Load();
  if (SpeciesPacks::FindSpecies(species) == nullptr) return 0;
  u32 file = SpeciesPacks::kFirstPictureFile +
             (species - SpeciesPacks::kFirstSpecies);
  if (param[4] != 0) file += SpeciesPacks::kPictureShinyOffset;
  return core::Archive::HasStudioFile(core::ArchiveId::kPokemonPicture, file)
             ? file
             : 0;
}

// The function of the game that gives the form of the data of a Pokémon.
core::Hook<u32(uptr)> accessor_get_form_hook;

// The gender of the data of a Pokémon: 0 male, 1 female, 2 none. It reads the
// block as the function of the game does.
u32 DataGender(uptr data) {
  core::GameFunction<void(uptr)>::Call(address::kDataAccessorDecrypt, data);
  const u8* block = reinterpret_cast<const u8*>(
      core::GameFunction<uptr(uptr, u32)>::Call(address::kAccessorGetBlock,
                                                data, 0));
  const u32 gender = block != nullptr ? (block[21] >> 1) & 3 : 2;
  core::GameFunction<void(uptr)>::Call(address::kDataAccessorEncrypt, data);
  return gender;
}

// A Pokémon whose stored form is the normal form gets the form of its gender when
// its species has one. The form that is stored does not change.
u32 GetFormHook(uptr data) {
  const u32 form = accessor_get_form_hook(data);
  if ((form & 0xFF) != 0 || !SpeciesPacks::HasGenderForms()) return form;
  const u16 species = static_cast<u16>(
      core::GameFunction<u32(uptr)>::Call(address::kAccessorGetSpecies, data));
  if (species == 0 || species >= SpeciesPacks::kFirstSpecies) return form;
  if (SpeciesPacks::GenderForm(species, true) == 0 &&
      SpeciesPacks::GenderForm(species, false) == 0) {
    return form;
  }
  const u32 gender = DataGender(data);
  if (gender > 1) return form;
  const u32 gender_form = SpeciesPacks::GenderForm(species, gender == 1);
  return gender_form != 0 ? gender_form : form;
}

// One entry of the table of the icons: the species, the form and the file.
struct IconEntry {
  u16 species;
  u16 form;
  u16 file;
};
constexpr u32 kMaxIcons = 1024;
IconEntry icon_list[kMaxIcons];
u32 icon_count = 0;

// Reads species/icon_map.bin: 'SICM', the count, then the entries.
void LoadIconMap() {
  // Without a right file, the table has no entry.
  icon_count = 0;
  sys::File file;
  file.Open(u"sdmc:/sango-studio/species/icon_map.bin", sys::File::kRead);
  if (!file.IsOpen()) return;
  u8 header[8];
  if (file.Read(header, 8) != 8) return;
  u32 count;
  std::memcpy(&count, header + 4, 4);
  if (std::memcmp(header, "SICM", 4) != 0 || count > kMaxIcons) {
    core::Problems::Add(u"species/icon_map.bin: wrong signature or size");
    return;
  }
  const u32 bytes = count * sizeof(IconEntry);
  if (bytes != 0 && file.Read(icon_list, bytes) != static_cast<s32>(bytes)) {
    core::Problems::Add(u"species/icon_map.bin: the entries are cut");
    return;
  }
  icon_count = count;
}

} // namespace

void SpeciesPacks::Load() {
  if (is_tried) return;
  is_tried = true;
  LoadIconMap();
  sys::File file;
  file.Open(u"sdmc:/sango-studio/species/table.bin", sys::File::kRead);
  if (!file.IsOpen()) return;
  u8 header[kHeaderSize];
  if (file.Read(header, kHeaderSize) != static_cast<s32>(kHeaderSize)) return;
  u32 signature;
  u32 version;
  u16 species;
  u16 forms;
  std::memcpy(&signature, header, 4);
  std::memcpy(&version, header + 4, 4);
  std::memcpy(&species, header + 8, 2);
  std::memcpy(&forms, header + 10, 2);
  if (signature != kSignature || version != kVersion) {
    core::Problems::Add(u"species/table.bin: wrong signature or version");
    return;
  }
  if (species > kMaxSpecies || forms > kMaxForms) {
    core::Problems::Add(u"species/table.bin: too many species or forms");
    return;
  }
  if (!EnsureLists()) return;
  const u32 species_bytes = species * sizeof(PackSpecies);
  const u32 form_bytes = forms * sizeof(PackForm);
  if (species_bytes != 0 &&
      file.Read(species_list, species_bytes) !=
          static_cast<s32>(species_bytes)) {
    core::Problems::Add(u"species/table.bin: the species are cut");
    return;
  }
  if (form_bytes != 0 &&
      file.Read(form_list, form_bytes) != static_cast<s32>(form_bytes)) {
    core::Problems::Add(u"species/table.bin: the forms are cut");
    return;
  }
  species_count = species;
  form_count = forms;
}

bool SpeciesPacks::Reload() {
  if (!is_tried) return false;
  sys::File file;
  file.Open(u"sdmc:/sango-studio/species/table.bin", sys::File::kRead);
  if (!file.IsOpen()) return false;
  u8 header[kHeaderSize];
  if (file.Read(header, kHeaderSize) != static_cast<s32>(kHeaderSize)) {
    return false;
  }
  u32 signature;
  u32 version;
  u16 species;
  u16 forms;
  std::memcpy(&signature, header, 4);
  std::memcpy(&version, header + 4, 4);
  std::memcpy(&species, header + 8, 2);
  std::memcpy(&forms, header + 10, 2);
  if (signature != kSignature || version != kVersion ||
      species < species_count || forms < form_count || species > kMaxSpecies ||
      forms > kMaxForms) {
    return false;
  }
  if (!EnsureLists()) return false;
  for (u32 i = 0; i < species; i++) {
    static PackSpecies next;
    if (file.Read(&next, sizeof(next)) != static_cast<s32>(sizeof(next))) {
      return true;
    }
    // A removed species stays: a Pokemon of the game can have it.
    if (i >= species_count || !IsEmpty(next)) species_list[i] = next;
    // Each complete species counts at once: the list never has a hole.
    if (i >= species_count) species_count = i + 1;
  }
  for (u32 i = 0; i < forms; i++) {
    static PackForm next;
    if (file.Read(&next, sizeof(next)) != static_cast<s32>(sizeof(next))) {
      return true;
    }
    // A removed form has no species: the one of before stays.
    if (i >= form_count || next.species != 0) form_list[i] = next;
    if (i >= form_count) form_count = i + 1;
  }
  return true;
}

void SpeciesPacks::ReloadIcons() {
  // The first load reads the table: nothing to do before it.
  if (is_tried) LoadIconMap();
}

void SpeciesPacks::InstallIconHook() {
  icon_file_hook.Install(address::kGetIconFile, GetIconFileHook);
}

void SpeciesPacks::InstallPictureHook() {
  picture_file_hook.Install(address::kGetPictureFile, GetPictureFileHook);
}

u32 SpeciesPacks::IconFile(u16 species, u16 form) {
  Load();
  for (u32 i = 0; i < icon_count; i++) {
    if (icon_list[i].species == species && icon_list[i].form == form) {
      return icon_list[i].file;
    }
  }
  return 0xFFFFFFFF;
}

u32 SpeciesPacks::SpeciesCount() {
  return species_count;
}

const PackSpecies* SpeciesPacks::FindSpecies(u16 species) {
  if (species < kFirstSpecies) return nullptr;
  const u32 index = static_cast<u32>(species - kFirstSpecies);
  if (index >= species_count) return nullptr;
  return &species_list[index];
}

const PackSpecies& SpeciesPacks::GetSpecies(u32 index) {
  if (species_list == nullptr || species_count == 0) return empty_species;
  return species_list[index < species_count ? index : 0];
}

bool SpeciesPacks::IsEmpty(const PackSpecies& species) {
  return species.name[0] == 0;
}

bool SpeciesPacks::HasGenderForms() {
  Load();
  for (u32 i = 0; i < form_count; i++) {
    if ((form_list[i].mega >> 13) >= kGenderFemale) return true;
  }
  return false;
}

u32 SpeciesPacks::GenderForm(u16 species, bool female) {
  Load();
  const u16 kind = female ? kGenderFemale : kGenderMale;
  for (u32 i = 0; i < form_count; i++) {
    if (form_list[i].species == species && (form_list[i].mega >> 13) == kind &&
        form_list[i].form != 0) {
      return form_list[i].form;
    }
  }
  return 0;
}

bool SpeciesPacks::FormGender(u16 species, u16 form, bool* female) {
  Load();
  for (u32 i = 0; i < form_count; i++) {
    if (form_list[i].species != species || form_list[i].form != form) continue;
    const u16 kind = form_list[i].mega >> 13;
    if (kind != kGenderFemale && kind != kGenderMale) return false;
    *female = kind == kGenderFemale;
    return true;
  }
  return false;
}

void SpeciesPacks::InstallGenderHook() {
  if (address::kAccessorGetBlock == 0) return;
  accessor_get_form_hook.Install(address::kAccessorGetForm, GetFormHook);
}

u32 SpeciesPacks::FormCount() {
  return form_count;
}

const PackForm& SpeciesPacks::GetForm(u32 index) {
  if (form_list == nullptr || form_count == 0) return empty_form;
  return form_list[index < form_count ? index : 0];
}

} // namespace pokemon
