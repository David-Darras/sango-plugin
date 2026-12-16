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
 * @file save_slots.cc
 * @brief Eight save slots on the SD card.
 *
 * The declarations are in core/patch/files/save_slots.h.
 */

#include "core/patch/files/save_slots.h"

#include <3ds/os.h>

#include <cstdio>
#include <cstring>

#include "core/hook.h"
#include "studio/save.h"
#include "core/debug/problems.h"
#include "overworld/native/map_manager.h"
#include "overworld/native/model_manager.h"
#include "plugin.h"
#include "savedata/native/savedata.h"
#include "system/address.h"
#include "system/native/file.h"

namespace core {

namespace {
// The function that reads the save file of the game in the save in memory,
// and the function that writes it. Parameters: the save manager, the file,
// the object of the save, the heap. They return 0 when they succeed.
core::Hook<u32(uptr, uptr, uptr, uptr)> load_hook;
core::Hook<u32(uptr, uptr, uptr, uptr)> save_hook;

/// The results that the game knows: 0 is good, 5 is an error of the card.
constexpr u32 kResultOk = 0;
constexpr u32 kResultError = 5;

const c16* const kFolder = u"sdmc:/sango-studio/saves";
const c16* const kSlotFolders[SaveSlots::kSlotCount] = {
    u"sdmc:/sango-studio/saves/0", u"sdmc:/sango-studio/saves/1",
    u"sdmc:/sango-studio/saves/2", u"sdmc:/sango-studio/saves/3",
    u"sdmc:/sango-studio/saves/4", u"sdmc:/sango-studio/saves/5",
    u"sdmc:/sango-studio/saves/6", u"sdmc:/sango-studio/saves/7",
    u"sdmc:/sango-studio/saves/8",
};
const c16* const kSlotFiles[SaveSlots::kSlotCount] = {
    u"sdmc:/sango-studio/saves/0/main", u"sdmc:/sango-studio/saves/1/main",
    u"sdmc:/sango-studio/saves/2/main", u"sdmc:/sango-studio/saves/3/main",
    u"sdmc:/sango-studio/saves/4/main", u"sdmc:/sango-studio/saves/5/main",
    u"sdmc:/sango-studio/saves/6/main", u"sdmc:/sango-studio/saves/7/main",
    u"sdmc:/sango-studio/saves/8/main",
};
const c16* const kDateFiles[SaveSlots::kSlotCount] = {
    u"sdmc:/sango-studio/saves/0/date", u"sdmc:/sango-studio/saves/1/date",
    u"sdmc:/sango-studio/saves/2/date", u"sdmc:/sango-studio/saves/3/date",
    u"sdmc:/sango-studio/saves/4/date", u"sdmc:/sango-studio/saves/5/date",
    u"sdmc:/sango-studio/saves/6/date", u"sdmc:/sango-studio/saves/7/date",
    u"sdmc:/sango-studio/saves/8/date",
};

/// The block of the place of the player, and where the game keeps the player
/// in it: the map (2 bytes), then, 0x10 bytes after, the point (three floats).
/// The byte at kMoveOnAt tells that the next Continue moves the player.
constexpr u32 kPositionBlock = 4;
constexpr u32 kPositionSize = 0x150;
constexpr u32 kPlayerAt = 0xF4;
constexpr u32 kMoveOnAt = 0x14E;

/// The bytes that a block takes in the file.
u32 Padded(u32 size, u32 alignment) {
  return (size + alignment - 1) & ~(alignment - 1);
}

/// The size of the whole file: the sum of the blocks.
u32 GetFileSize(u32 alignment) {
  auto& save = savedata::SaveData::GetInstance();
  u32 total = 0;
  for (u32 i = 0; i < savedata::SaveData::kSegmentCount; i++) {
    u32 size = 0;
    if (save.GetSegmentData(i, &size) == nullptr) return 0;
    total += Padded(size, alignment);
  }
  return total;
}

/// Opens a file for reading. The SD card is mounted at the first miss.
bool OpenForRead(sys::File* file, const c16* path) {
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

/// Makes the folders of a slot.
void MakeFolders(u32 slot) {
  sys::File::CreateDirectory(kFolder);
  sys::File::CreateDirectory(kSlotFolders[slot]);
}

/// Writes the date of now as "2026-12-03 18:42". The clock of the console
/// counts the seconds from 1900.
void WriteNow(c8* out, u32 size) {
  constexpr u64 kSecondsFrom1900To1970 = 2208988800ull;
  const u64 seconds = osGetTime() / 1000 - kSecondsFrom1900To1970;
  const u32 minutes_of_day = static_cast<u32>(seconds % 86400) / 60;
  // The day to year, month and day: the calendar of the Gregorian years.
  s64 days = static_cast<s64>(seconds / 86400) + 719468;
  const s64 era = days / 146097;
  const s64 day_of_era = days - era * 146097;
  const s64 year_of_era =
      (day_of_era - day_of_era / 1460 + day_of_era / 36524 -
       day_of_era / 146096) / 365;
  const s64 day_of_year =
      day_of_era - (365 * year_of_era + year_of_era / 4 - year_of_era / 100);
  const s64 month_part = (5 * day_of_year + 2) / 153;
  const s64 day = day_of_year - (153 * month_part + 2) / 5 + 1;
  const s64 month = month_part < 10 ? month_part + 3 : month_part - 9;
  const s64 year = year_of_era + era * 400 + (month <= 2 ? 1 : 0);
  snprintf(out, size, "%04ld-%02ld-%02ld %02lu:%02lu", static_cast<long>(year),
           static_cast<long>(month), static_cast<long>(day),
           static_cast<unsigned long>(minutes_of_day / 60),
           static_cast<unsigned long>(minutes_of_day % 60));
}
} // namespace

void SaveSlots::Initialize() {
  load_hook.Install(sys::address::kSaveFileLoad, LoadHook);
  save_hook.Install(sys::address::kSaveFileSave, SaveHook);
#ifdef GAME_ORAS
  plugin::AddFrameListener(Update);
#endif
}

void SaveSlots::Update() {
  auto& ctx = GetInstance();
  if (ctx.pending_ == 0 || !StudioSave::CanTakeChanges()) return;
  const u32 slot = ctx.pending_;
  ctx.pending_ = 0;
  if (!StudioSave::LoadMainFile(kSlotFiles[slot], kAlignment)) {
    Problems::Add(u"save slots: the slot file is wrong");
    return;
  }
  ctx.active_ = slot;
}

u32 SaveSlots::GetActive() { return active_; }

bool SaveSlots::Read(u32 slot, c8* date) {
  if (date != nullptr) date[0] = '\0';
  if (slot >= kSlotCount) return false;
  if (slot == 0) return true;
  sys::File file;
  if (!OpenForRead(&file, kSlotFiles[slot])) return false;
  file.Close();
  if (date != nullptr) {
    sys::File text;
    if (OpenForRead(&text, kDateFiles[slot])) {
      const s32 read = text.Read(date, kDateSize - 1);
      date[read > 0 ? read : 0] = '\0';
    }
  }
  return true;
}

bool SaveSlots::ReadSlot(u32 slot) {
  auto& save = savedata::SaveData::GetInstance();
  const u32 total = GetFileSize(kAlignment);
  if (total == 0) return false;
  sys::File file;
  if (!OpenForRead(&file, kSlotFiles[slot])) return false;
  // The file must have all its bytes before the save in memory changes.
  u8 last = 0;
  if (file.Read(&last, 1, total - 1) != 1) return false;
  file.Close();
  file.Open(kSlotFiles[slot], sys::File::kRead);
  if (!file.IsOpen()) return false;
  u32 skip = 0;
  for (u32 i = 0; i < savedata::SaveData::kSegmentCount; i++) {
    u32 size = 0;
    u8* data = save.GetSegmentData(i, &size);
    if (data == nullptr) return false;
    if (file.Read(data, size, skip) != static_cast<s32>(size)) return false;
    skip = Padded(size, kAlignment) - size;
  }
  return true;
}

bool SaveSlots::WriteSlot(u32 slot, bool from_menu) {
  auto& save = savedata::SaveData::GetInstance();
  MakeFolders(slot);
  sys::File file(kSlotFiles[slot], true);
  if (!file.IsOpen()) return false;
  static const u8 zeros[kAlignment] = {};
  for (u32 i = 0; i < savedata::SaveData::kSegmentCount; i++) {
    u32 size = 0;
    const u8* data = save.GetSegmentData(i, &size);
    if (data == nullptr) return false;
    const u32 padding = Padded(size, kAlignment) - size;
    const bool is_last = i + 1 == savedata::SaveData::kSegmentCount;
#ifdef GAME_ORAS
    // The game writes the place of the player in its save only when it saves.
    // A save of the menu writes the place of now in the file.
    static u8 position[kPositionSize];
    if (from_menu && i == kPositionBlock && size == kPositionSize) {
      std::memcpy(position, data, size);
      auto& player = overworld::ModelManager::GetInstance().GetPlayer();
      const u16 map = static_cast<u16>(overworld::MapManager::GetInstance().GetMapId());
      std::memcpy(position + kPlayerAt, &map, 2);
      std::memcpy(position + kPlayerAt + 0x10, &player.world_pos.coords, 12);
      // The place of the next Continue is the place of now.
      position[kMoveOnAt] = 0;
      data = position;
    }
#endif
    // The card writes its buffer once, with the last bytes of the file.
    file.Write(data, size, 0, is_last && padding == 0);
    if (padding > 0) file.Write(zeros, padding, 0, is_last);
  }
  file.Close();
  c8 date[kDateSize];
  WriteNow(date, sizeof(date));
  sys::File text(kDateFiles[slot], true);
  if (text.IsOpen()) text.Write(date, 16);
  return true;
}

u32 SaveSlots::LoadHook(uptr control, uptr file, uptr total, uptr heap) {
  auto& ctx = GetInstance();
  const u32 slot = ctx.GetActive();
  if (slot != 0) {
    if (ReadSlot(slot)) return kResultOk;
    // The file is not good: go back to the save file of the game.
    ctx.active_ = 0;
  }
  return load_hook(control, file, total, heap);
}

u32 SaveSlots::SaveHook(uptr control, uptr file, uptr total, uptr heap) {
  auto& ctx = GetInstance();
  const u32 slot = ctx.GetActive();
  if (slot != 0) return WriteSlot(slot, false) ? kResultOk : kResultError;
  return save_hook(control, file, total, heap);
}

bool SaveSlots::Save(u32 slot) {
  if (slot == 0 || slot >= kSlotCount) return false;
  // The addresses are for Alpha Sapphire only.
  if (sys::address::kSaveFileSave == 0 || !CanSave()) return false;
  return WriteSlot(slot, true);
}

bool SaveSlots::CanSave() { return StudioSave::CanTakeChanges(); }

bool SaveSlots::Load(u32 slot) {
  // The addresses are for Alpha Sapphire only.
  if (sys::address::kSaveFileLoad == 0) return false;
  if (slot == 0 || !Read(slot, nullptr)) return false;
  GetInstance().pending_ = slot;
  return true;
}

} // namespace core
