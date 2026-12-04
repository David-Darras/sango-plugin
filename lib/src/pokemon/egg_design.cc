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
 * @file egg_design.cc
 * @brief Gives the Egg of a species the look of another model.
 *
 * The declarations are in pokemon/patch/egg_design.h.
 */

#include "pokemon/patch/egg_design.h"

#include "core/line_reader.h"
#include "pokemon/native/poke_info.h"
#include "core/utils.h"
#include "system/native/file.h"
#include "ui/log.h"

namespace pokemon {

namespace {
struct Entry {
  u16 species;
  s16 form;
  u16 design_species;
  u8 design_form;
};

Entry entries[EggDesign::kMaxEntries];
u32 entry_count = 0;
bool is_read = false;

bool ReadNumber(const c8*& p, s32& value) {
  while (*p == ' ') p++;
  return core::ParseInt(p, value);
}

bool ReadComma(const c8*& p) {
  while (*p == ' ') p++;
  if (*p != ',') return false;
  p++;
  return true;
}

void ReadFile() {
  is_read = true;
  entry_count = 0;
  core::LineReader reader;
  if (!reader.Open(u"sdmc:/sango-studio/species/egg_designs.csv")) return;
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    const c8* p = line;
    s32 v[4];
    bool is_valid = true;
    for (u32 i = 0; i < 4 && is_valid; i++) {
      is_valid = (i == 0 || ReadComma(p)) && ReadNumber(p, v[i]);
    }
    while (*p == ' ') p++;
    is_valid = is_valid && *p == 0 && v[0] >= 1 && v[0] <= 0xFFFF &&
               v[1] >= -1 && v[1] <= 255 && v[2] >= 1 && v[2] <= 0xFFFF &&
               v[3] >= 0 && v[3] <= 255;
    if (!is_valid) {
      ui::Log::Print(u"egg designs: line %u is not valid", reader.GetLineNumber());
      continue;
    }
    if (entry_count >= EggDesign::kMaxEntries) break;
    entries[entry_count++] = {static_cast<u16>(v[0]), static_cast<s16>(v[1]),
                              static_cast<u16>(v[2]), static_cast<u8>(v[3])};
  }
}
} // namespace

void EggDesign::Reload() { ReadFile(); }

bool EggDesign::Find(SpeciesId species, FormId form, SpeciesId& design_species,
                     FormId& design_form) {
#ifdef GAME_ORAS
  if (!GetInstance().is_enabled) return false;
  if (!is_read) ReadFile();
  const u16 id = static_cast<u16>(species);
  const s16 f = static_cast<s16>(static_cast<u8>(form));
  // A line for the exact form has the priority over a line for all the forms.
  const Entry* found = nullptr;
  for (u32 i = 0; i < entry_count; i++) {
    if (entries[i].species != id) continue;
    if (entries[i].form == f) {
      found = &entries[i];
      break;
    }
    if (entries[i].form == -1 && !found) found = &entries[i];
  }
  if (!found) return false;
  design_species = static_cast<SpeciesId>(found->design_species);
  design_form = static_cast<FormId>(found->design_form);
  return true;
#else
  (void)species;
  (void)form;
  (void)design_species;
  (void)design_form;
  return false;
#endif
}

namespace {
// The last model that the game asked for. The hatching sequence asks for the
// model of the Pokémon that hatches before it reads the file of its own Egg.
u16 last_species = 0;
u8 last_form = 0;
// The file of the hatching Egg of the last model, and its size (0: none).
u32 hatch_size = 0;
bool is_hatch_found = false;
c16 hatch_path[72];

// Measures a file by reading it by pieces: the file API has no size.
u32 MeasureFile(const c16* path) {
  static u8 piece[2048];
  sys::File file;
  file.Open(path, sys::File::kRead);
  if (!file.IsOpen()) return 0;
  u32 total = 0;
  for (;;) {
    const s32 read = file.Read(piece, sizeof(piece));
    if (read <= 0) break;
    total += static_cast<u32>(read);
    if (static_cast<u32>(read) < sizeof(piece)) break;
  }
  return total;
}
} // namespace

u32 EggDesign::FindHatchFile(const c16*& path) {
#ifdef GAME_ORAS
  if (!GetInstance().is_enabled) return 0;
  if (!is_hatch_found) {
    is_hatch_found = true;
    hatch_size = 0;
    SpeciesId design_species;
    FormId design_form;
    if (Find(static_cast<SpeciesId>(last_species), static_cast<FormId>(last_form),
             design_species, design_form)) {
      core::Utils::Format(hatch_path,
                          u"sdmc:/sango-studio/species/hatch/%d_%d.bin",
                          static_cast<u32>(design_species),
                          static_cast<u32>(static_cast<u8>(design_form)));
      hatch_size = MeasureFile(hatch_path);
    }
  }
  if (hatch_size != 0) path = hatch_path;
  return hatch_size;
#else
  (void)path;
  return 0;
#endif
}

void EggDesign::PatchModelRequest(PokeInfo* info) {
  last_species = static_cast<u16>(info->species);
  last_form = static_cast<u8>(info->form);
  is_hatch_found = false;
  if (!info->is_egg) return;
  SpeciesId species;
  FormId form;
  if (!Find(info->species, info->form, species, form)) return;
  info->species = species;
  info->form = form;
  info->is_egg = false;
  info->is_shiny = false;
}

} // namespace pokemon
