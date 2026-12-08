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
 * @file studio_files.cc
 * @brief Loads the files that Sango Studio writes on the SD card.
 *
 * The declarations are in core/patch/studio_files.h.
 */

#include "net/studio_link.h"
#include "core/patch/studio_files.h"

#include <cstring>

#include "battle/patch/studio_abilities.h"
#include "battle/patch/studio_status.h"
#include "battle/patch/studio_items.h"
#include "battle/patch/studio_moves.h"
#include "battle/patch/studio_types.h"
#include "core/patch/archive.h"
#include "core/patch/studio_features.h"
#include "core/patch/studio_fonts.h"
#include "core/problems.h"
#include "overworld/patch/studio_map.h"
#include "pokemon/edit_pokemon.h"
#include "pokemon/native/loaded_tables.h"
#include "pokemon/native/move_data.h"
#include "pokemon/native/movepool.h"
#include "pokemon/native/species_data.h"
#include "pokemon/patch/studio_formulas.h"
#include "pokemon/patch/species_editor.h"
#include "pokemon/patch/species_packs.h"
#include "pokemon/patch/species_table.h"
#include "plugin.h"
#include "savedata/native/pokemon_team.h"
#include "system/native/file.h"
#include "system/native/graphics.h"
#include "ui/name_list.h"

namespace core {
namespace {

/// The folder of Sango Studio on the SD card.
constexpr const c16* kReloadPath = u"sdmc:/sango-studio/reload.bin";
constexpr const c16* kPokedexPath =
    u"sdmc:/sango-studio/species/pokedex_data.bin";
const c16 kFolderPrefix[] = u"sdmc:/sango-studio/";
const c8 kSpeciesFolder[] = "species/data/";
const c8 kPokedexFile[] = "species/pokedex_data.bin";
const c8 kAbilityFolder[] = "ability/";
const c8 kTypeFolder[] = "type/";
const c8 kMoveFolder[] = "move/";
const c8 kItemFolder[] = "item/";

/// The header of reload.bin: "SREL", the counter, the number of paths.
constexpr u32 kSignature = 0x4C455253;
constexpr u32 kHeaderSize = 12;

/// The part of reload.bin with the last changes: "SLST", their number, then
/// 64 bytes for each one (16 at most).
constexpr u32 kRecentSignature = 0x54534C53;
constexpr u32 kRecentSize = 64;
constexpr u32 kMaxRecent = 16;

/// The whole reload.bin at the last load.
u8 reload_bytes[kHeaderSize + 256 * 64 + 8 + kMaxRecent * kRecentSize];

u32 frame = 0;

/// Opens a file of the SD card for a read. The SD card is mounted at the
/// first miss.
bool OpenStudio(sys::File* file, const c16* path) {
  static bool mounted = false;
  file->Open(path, sys::File::kRead);
  if (file->IsOpen()) return true;
  if (!mounted) {
    mounted = true;
    sys::File::MountSdmc();
    file->Open(path, sys::File::kRead);
  }
  return file->IsOpen();
}

/// Returns the size of a file of the SD card, or 0 when it is not there.
u32 StudioFileSize(const c16* path) {
  sys::File file;
  if (!OpenStudio(&file, path)) return 0;
  u8 chunk[512];
  u32 size = 0;
  while (true) {
    const s32 read = file.Read(chunk, sizeof(chunk));
    if (read <= 0) break;
    size += static_cast<u32>(read);
    if (static_cast<u32>(read) < sizeof(chunk)) break;
  }
  file.Close();
  return size;
}

/// Reads the number at the start of `text` and moves `text` after it.
bool ReadNumber(const c8** text, u32* value) {
  const c8* at = *text;
  u32 out = 0;
  if (*at < '0' || *at > '9') return false;
  while (*at >= '0' && *at <= '9') {
    out = out * 10 + static_cast<u32>(*at - '0');
    if (out > 100000) return false;
    at++;
  }
  *text = at;
  *value = out;
  return true;
}

/// Writes the full path of a file of the folder of the studio.
/// The paths of reload.bin have ASCII characters only.
void FullPath(const c8* relative, c16* out, u32 capacity) {
  u32 at = 0;
  while (kFolderPrefix[at] != 0 && at + 1 < capacity) {
    out[at] = kFolderPrefix[at];
    at++;
  }
  for (u32 i = 0; relative[i] != 0 && at + 1 < capacity; i++) {
    out[at++] = static_cast<c16>(static_cast<u8>(relative[i]));
  }
  out[at] = 0;
}

#ifdef GAME_ORAS
/// The party keeps the calculated data (the stats and the HP) of each Pokémon: after a change of the
/// base stats, the Pokémon of this species and form calculate them again. The boxes have no calculated
/// data, the game calculates it when a Pokémon leaves the box.
void RefreshParty(SpeciesId species, FormId form) {
  auto& party = savedata::PokemonTeam::GetInstance();
  for (u32 i = 0; i < party.count && i < savedata::PokemonTeam::kMaxSlots; i++) {
    savedata::PokemonParam* pokemon = party.pokemons[i];
    if (pokemon == nullptr) continue;
    bool is_match = false;
    {
      pokemon::EditPokemon edit(*pokemon, false);
      is_match = edit->species == species && edit->form == form;
    }
    if (is_match) pokemon->UpdateRuntimeData();
  }
}

/// The party calculates its statistics again: a nature or a formula of the
/// statistics can have changed.
void RefreshWholeParty() {
  auto& party = savedata::PokemonTeam::GetInstance();
  for (u32 i = 0; i < party.count && i < savedata::PokemonTeam::kMaxSlots; i++) {
    if (party.pokemons[i] != nullptr) party.pokemons[i]->UpdateRuntimeData();
  }
}
#endif

} // namespace

void StudioFiles::Load() {
#ifdef GAME_ORAS
  RefreshPokedexData();
  plugin::AddFrameListener(Update);
  plugin::AddFrameListener(net::StudioLink::Update);
#endif
}

bool StudioFiles::ReadCounter(u32* counter) {
  sys::File file;
  if (!OpenStudio(&file, kReloadPath)) return false;
  u8 header[kHeaderSize];
  const s32 read = file.Read(header, kHeaderSize);
  file.Close();
  if (read < static_cast<s32>(kHeaderSize)) return false;
  u32 signature = 0;
  std::memcpy(&signature, header, 4);
  std::memcpy(counter, header + 4, 4);
  return signature == kSignature;
}

void StudioFiles::Update() {
  overworld::StudioMap::Update();
  if (++frame % kPollFrames != 0) return;
  auto& self = GetInstance();
  u32 counter = 0;
  const bool listed = ReadCounter(&counter);
  // The lists of the replaced files, at any time: a list with an old size makes
  // the game read a changed file badly.
  if (listed && counter != self.list_counter_) {
    // The first look is the start of the game: nothing changed.
    if (self.has_looked_) self.TellChanges(self.list_counter_);
    self.list_counter_ = counter;
    Archive::ReloadSdLists();
    // After the lists: the map reads its new file.
    overworld::StudioMap::OnStudioChange();
    // The game keeps some files in memory: it must read them again.
    pokemon::Movepool::ForgetLoaded();
    pokemon::LoadedTables::Forget();
    pokemon::SpeciesPacks::ReloadIcons();
    ui::NameList::ForgetNames();
    pokemon::SpeciesTable::ForgetNames();
    StudioFeatures::Apply();
  }
  self.has_looked_ = true;
  // The data of the species is ready in the overworld or in a battle.
  if (!pokemon::SpeciesChanges::IsReady()) return;
  battle::StudioAbilities::RefreshLanguage();
  battle::StudioTypes::RefreshLanguage();
  battle::StudioMoves::RefreshLanguage();
  battle::StudioItems::RefreshLanguage();
  pokemon::StudioFormulas::RefreshLanguage();
  if (!listed) return;
  if (self.loaded_ && counter == self.counter_) return;
  const bool first_load = !self.loaded_;
  self.loaded_ = true;
  self.counter_ = counter;
  // reload.bin keeps the last paths only: the first load reads every ability
  // file, so an old ability is not forgotten.
  if (first_load) {
    battle::StudioTypes::LoadAll();
    battle::StudioAbilities::LoadAll();
    battle::StudioStatus::LoadAll();
    battle::StudioMoves::LoadAll();
    battle::StudioItems::LoadAll();
    pokemon::StudioFormulas::LoadAll();
    core::StudioFonts::LoadAll();
  }
  LoadAll();
  // After the files: the game takes the new data at its next request of a move.
  pokemon::MoveData::ForgetLoaded();
#ifdef GAME_ORAS
  // After the files: the natures and the formulas are the new ones.
  RefreshWholeParty();
#endif
}

void StudioFiles::TellChanges(u32 counter) {
  const u32 size =
      sys::File::ReadAll(kReloadPath, reload_bytes, sizeof(reload_bytes));
  if (size < kHeaderSize) return;
  u32 now = 0;
  u32 paths = 0;
  std::memcpy(&now, reload_bytes + 4, 4);
  std::memcpy(&paths, reload_bytes + 8, 4);
  // A new file starts its counter again.
  if (now < counter) counter = 0;
  if (paths > kMaxPaths) return;
  u32 at = kHeaderSize + paths * kPathSize;
  u32 signature = 0;
  u32 count = 0;
  if (at + 8 > size) return;
  std::memcpy(&signature, reload_bytes + at, 4);
  std::memcpy(&count, reload_bytes + at + 4, 4);
  if (signature != kRecentSignature || count > kMaxRecent) return;
  at += 8;
  // The first folder of each changed path, once.
  c8 names[kMessageSize] = {};
  u32 length = 0;
  for (u32 i = 0; i < count && at + kRecentSize <= size; i++, at += kRecentSize) {
    u32 change = 0;
    std::memcpy(&change, reload_bytes + at, 4);
    if (change <= counter) continue;
    const c8* path = reinterpret_cast<const c8*>(reload_bytes + at + 4);
    c8 name[32] = {};
    for (u32 k = 0; k + 1 < sizeof(name) && path[k] != 0 && path[k] != '/' &&
                    path[k] != '.';
         k++) {
      name[k] = path[k] == '_' ? ' ' : path[k];
    }
    if (name[0] == 0 || std::strstr(names, name) != nullptr) continue;
    const u32 more = std::strlen(name) + (length != 0 ? 2 : 0);
    if (length + more >= sizeof(names)) break;
    if (length != 0) std::strcat(names, ", ");
    std::strcat(names, name);
    length += more;
  }
  if (length == 0) return;
  static const c16 kStart[] = u"Sango Studio: ";
  u32 out = 0;
  while (kStart[out] != 0) {
    message_[out] = kStart[out];
    out++;
  }
  for (u32 i = 0; i < length && out + 1 < kMessageSize; i++) {
    message_[out++] = static_cast<c16>(static_cast<u8>(names[i]));
  }
  message_[out] = 0;
  message_frames_ = kMessageFrames;
}

void StudioFiles::DrawTop() {
  auto& self = GetInstance();
  if (!self.show_change_message || self.message_frames_ == 0) return;
  self.message_frames_--;
  // A dark box at the top-left corner. The texts of the top screen use a space
  // of 512 x 256.
  sys::Graphics::DrawRect(0, 0, 300, 18, Color(0, 0, 0, 0.6f));
  sys::Graphics::SetTextScale(0.45f, 0.45f);
  sys::Graphics::DrawText(4, 3, self.message_, Color(1, 1, 1, 1));
}

void StudioFiles::LoadAll() {
  // The table of the packs first: a file of one species comes over it.
  pokemon::SpeciesTable::ReloadPackData();
  const u32 size =
      sys::File::ReadAll(kReloadPath, reload_bytes, sizeof(reload_bytes));
  if (size < kHeaderSize) return;
  u32 count = 0;
  std::memcpy(&count, reload_bytes + 8, 4);
  const u32 listed = (size - kHeaderSize) / kPathSize;
  if (count > listed) count = listed;
  if (count > kMaxPaths) count = kMaxPaths;
  for (u32 i = 0; i < count; i++) {
    c8 path[kPathSize + 1];
    std::memcpy(path, reload_bytes + kHeaderSize + i * kPathSize, kPathSize);
    path[kPathSize] = 0;
    Apply(path);
  }
}

void StudioFiles::Apply(const c8* path) {
  const u32 folder_length = sizeof(kSpeciesFolder) - 1;
  if (std::memcmp(path, kSpeciesFolder, folder_length) == 0) {
    ApplySpeciesData(path);
    return;
  }
  if (std::strcmp(path, kPokedexFile) == 0) {
    RefreshPokedexData();
    return;
  }
  if (core::StudioFonts::Owns(path)) {
    core::StudioFonts::Apply(path);
    return;
  }
  if (pokemon::StudioFormulas::Owns(path)) {
    pokemon::StudioFormulas::Apply(path);
    return;
  }
  if (std::memcmp(path, kTypeFolder, sizeof(kTypeFolder) - 1) == 0) {
    battle::StudioTypes::Apply(path);
    return;
  }
  if (std::memcmp(path, kMoveFolder, sizeof(kMoveFolder) - 1) == 0) {
    battle::StudioMoves::Apply(path);
    return;
  }
  if (std::memcmp(path, kItemFolder, sizeof(kItemFolder) - 1) == 0) {
    battle::StudioItems::Apply(path);
    return;
  }
  if (std::memcmp(path, kAbilityFolder, sizeof(kAbilityFolder) - 1) == 0) {
    battle::StudioAbilities::Apply(path);
    return;
  }
  if (battle::StudioStatus::Owns(path)) {
    battle::StudioStatus::Apply(path);
    return;
  }
  // A file of a later version of the studio: this plugin does not read it.
}

void StudioFiles::ApplySpeciesData(const c8* path) {
#ifdef GAME_ORAS
  using pokemon::SpeciesData;
  u32 species = 0;
  u32 form = 0;
  const c8* at = path + sizeof(kSpeciesFolder) - 1;
  const bool parsed = ReadNumber(&at, &species) && *at == '_' &&
                      (at++, ReadNumber(&at, &form)) &&
                      std::strcmp(at, ".bin") == 0;
  if (!parsed) {
    Problems::Add(u"studio: a species file has a wrong name");
    return;
  }
  const SpeciesData* table = SpeciesData::GetTable();
  if (table == nullptr) return;
  if (species == 0 || species >= pokemon::SpeciesTable::kFirstNewSpecies) {
    Problems::Add(u"studio: the species %u does not exist", species);
    return;
  }
  // A form that the table does not have would write over the base entry.
  if (form != 0) {
    const SpeciesData& base = table[species];
    if (base.form_index == 0 || form >= base.total_form_count) {
      Problems::Add(u"studio: the species %u has no form %u", species, form);
      return;
    }
  }
  c16 full[96];
  FullPath(path, full, 96);
  u8 bytes[sizeof(SpeciesData) + 4];
  const u32 size = sys::File::ReadAll(full, bytes, sizeof(bytes));
  // A file that is gone stays in the list of the studio: the species has its
  // own data again at the next start.
  if (size == 0) return;
  if (size != sizeof(SpeciesData)) {
    Problems::Add(u"studio: the file of the species %u has %u bytes", species,
                  size);
    return;
  }
  auto& entry = SpeciesData::GetInstance(static_cast<SpeciesId>(species),
                                         static_cast<FormId>(form));
  // The places of the forms (and of their models) belong to the table of the plugin: the plugin
  // can move the forms (for example for the forms that it adds).
  const u16 form_index = entry.form_index;
  const u16 form_model_index = entry.form_model_index;
  const u8 total_form_count = entry.total_form_count;
  std::memcpy(&entry, bytes, sizeof(SpeciesData));
  entry.form_index = form_index;
  entry.form_model_index = form_model_index;
  entry.total_form_count = total_form_count;
  RefreshParty(static_cast<SpeciesId>(species), static_cast<FormId>(form));
#else
  (void)path;
#endif
}

void StudioFiles::RefreshPokedexData() {
  Archive::SetPokedexDataFile(StudioFileSize(kPokedexPath));
}

} // namespace core
