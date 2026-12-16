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
 * @file music_files.cc
 * @brief Plays the music files of the SD card instead of the music files of
 *        the game, and reads the copy of the sound archive of the SD card.
 *
 * The declarations are in core/patch/audio/music_files.h.
 */

#include "core/patch/audio/music_files.h"
#include <cstdio>
#include <3ds.h>
#include <cstring>
#include "core/hook.h"
#include "core/patch/audio/music_lock.h"
#include "system/address.h"
#include "system/native/file.h"
#include "system/native/sound.h"

namespace core {
namespace {

constexpr const char* kFolder = "sdmc:/sango-studio/music/";
constexpr u32 kFolderLength = 25;
constexpr const char* kExtension = ".dspadpcm.bcstm";
constexpr u32 kPathCapacity = 128;
constexpr u32 kListCapacity = 32 * 1024;
// The music that the game starts when PlayFile() runs. Its own file is not
// read: the hook gives another file. Two musics, because the game does not
// restart the music that it already plays.
constexpr BackgroundMusicId kCarriers[2] = {BackgroundMusicId::kDefault,
                                            BackgroundMusicId::kBicycle};
// The musics that carry the musics of Sango Studio: two stage musics of X and Y
// that this game has and never plays. Their files are not read.
constexpr u32 kMapCarrierIds[MusicFiles::kMapCarrierCount] = {
    sys::Sound::kBankBackgroundMusic + 166,
    sys::Sound::kBankBackgroundMusic + 175};
constexpr const char* kMapCarrierFiles[MusicFiles::kMapCarrierCount] = {
    "bgm_xy_sp_stage.dspadpcm.bcstm", "bgm_xy_sp_stage_02.dspadpcm.bcstm"};
// PlayFile() asks for a file. If the game does not start a music before this
// time, the request ends.
constexpr u64 kPendingTicks = 3ull * SYSCLOCK_ARM11;

// Returns the file name at the end of a path.
const char* GetFileName(const char* path) {
  const char* name = path;
  for (const char* c = path; *c != '\0'; c++) {
    if (*c == '/') name = c + 1;
  }
  return name;
}

// Returns true when a text starts with a prefix.
bool StartsWith(const char* text, const char* prefix) {
  return std::strncmp(text, prefix, std::strlen(prefix)) == 0;
}

// Returns true when the SD card has this file.
bool Exists(const char* path) {
  c16 wide[kPathCapacity];
  u32 i = 0;
  for (; path[i] != '\0' && i + 1 < kPathCapacity; i++) {
    wide[i] = static_cast<c16>(static_cast<u8>(path[i]));
  }
  wide[i] = 0;
  sys::File file;
  file.Open(wide, sys::File::kRead);
  if (!file.IsOpen()) return false;
  file.Close();
  return true;
}

// The copy of the sound archive that Sango Studio writes when the user replaces
// a sound effect. It has the size and the layout of the archive of the game, so
// the places that the game reads in it (the sequences, the banks and the waves)
// are the same.
constexpr const char* kArchiveName = "sango_sound.bcsar";
constexpr const char* kArchiveCopy = "sdmc:/sango-studio/music/sango_sound.bcsar";

// Returns true when the SD card has the copy of the sound archive. The SD card
// is asked one time: the game reads the archive many times, and a change of the
// copy needs a restart of the game.
bool HasArchiveCopy() {
  static bool is_known = false;
  static bool exists = false;
  if (!is_known) {
    is_known = true;
    exists = Exists(kArchiveCopy);
  }
  return exists;
}

} // namespace

u32 MusicFiles::LoadList() {
  // The text stays in memory only while the function runs.
  char* text = new char[kListCapacity];
  count_ = 0;
  names_[0][0] = '\0';
  titles_[0][0] = '\0';
  const u32 size = sys::File::ReadAll(u"sdmc:/sango-studio/music/list.txt", text,
                                      kListCapacity - 1);
  text[size] = '\0';
  // A line is "name|title". `part` 0 reads the name, 1 reads the title.
  u32 length = 0;
  u32 part = 0;
  for (u32 i = 0; i <= size && count_ < kMaxFiles; i++) {
    const char c = text[i];
    if (c == '\n' || c == '\r' || c == '\0') {
      if (names_[count_][0] != '\0') {
        if (part == 0) std::strcpy(titles_[count_], names_[count_]);
        count_++;
      }
      length = 0;
      part = 0;
      if (count_ < kMaxFiles) {
        names_[count_][0] = '\0';
        titles_[count_][0] = '\0';
      }
    } else if (c == '|' && part == 0) {
      part = 1;
      length = 0;
    } else if (part == 0 && length + 1 < kNameCapacity) {
      names_[count_][length++] = c;
      names_[count_][length] = '\0';
    } else if (part == 1 && length + 1 < kTitleCapacity) {
      titles_[count_][length++] = c;
      titles_[count_][length] = '\0';
    }
  }
  delete[] text;
  return count_;
}

void MusicFiles::PlayFile(u32 index) {
  if (index >= count_) return;
  std::strcpy(pending_, names_[index]);
  has_pending_ = true;
  pending_tick_ = svcGetSystemTick();
  use_second_carrier_ = !use_second_carrier_;
  MusicLock::Play(kCarriers[use_second_carrier_ ? 1 : 0]);
}

u32 MusicFiles::ResolveMapMusic(u32 sound_id) {
#ifdef GAME_ORAS
  if ((sound_id & 0xFFFF0000) != kMapMusicBase) return sound_id;
  const u16 number = static_cast<u16>(sound_id);
  for (u32 i = 0; i < kMapCarrierCount; i++) {
    if (carried_[i] == number) return kMapCarrierIds[i];
  }
  // The carrier that plays keeps its music: the game does not restart a music
  // that it already plays.
  const u32 playing = MusicLock::GetInstance().GetPlaying();
  u32 slot = next_carrier_;
  if (playing == kMapCarrierIds[slot]) slot = 1 - slot;
  next_carrier_ = 1 - slot;
  carried_[slot] = number;
  return kMapCarrierIds[slot];
#else
  return sound_id;
#endif
}

u32 MusicFiles::GetCarried(const char* file_name) const {
  for (u32 i = 0; i < kMapCarrierCount; i++) {
    if (std::strcmp(file_name, kMapCarrierFiles[i]) == 0) return carried_[i];
  }
  return 0;
}

const char* MusicFiles::TakePendingName() {
  if (!has_pending_) return nullptr;
  has_pending_ = false;
  if (svcGetSystemTick() - pending_tick_ > kPendingTicks) return nullptr;
  return pending_;
}

// The game opens a file of the sound archive by its path, for example
// "rom:/sound/bgm_sg_ajito.dspadpcm.bcstm". PlayFile() asks for a file of the
// list for the next music: the game opens it in place of the music file.
// Without it, a file of the SD card with the same name replaces the file of
// the game.
HOOK(void*, OpenStreamFile,
     (void* stream, const char* path, u32 begin, u32 length, bool is_tryable,
      void* callback, void* argument),
     sys::address::kSoundOpenStreamFile) {
  auto& files = MusicFiles::GetInstance();
  if (path != nullptr && !files.is_disabled) {
    static char redirected[kPathCapacity];
    const char* name = GetFileName(path);
    bool found = false;
    if (const u32 number = files.GetCarried(name)) {
      std::snprintf(redirected, sizeof(redirected), "%scustom/%lu%s", kFolder,
                    number, kExtension);
      if (Exists(redirected)) {
        return original(stream, redirected, begin, length, is_tryable, callback,
                        argument);
      }
    }
    if (StartsWith(name, "bgm_")) {
      if (const char* pending = files.TakePendingName()) {
        std::snprintf(redirected, sizeof(redirected), "%s%s%s", kFolder,
                      pending, kExtension);
        found = Exists(redirected);
      }
    }
    // The game opens the sound archive to read the sounds that it holds (the
    // begin and the length are the place of one sound in the archive).
    if (std::strcmp(name, kArchiveName) == 0 && HasArchiveCopy()) {
      return original(stream, kArchiveCopy, begin, length, is_tryable, callback,
                      argument);
    }
    if (!found && std::strlen(name) + kFolderLength < kPathCapacity) {
      std::snprintf(redirected, sizeof(redirected), "%s%s", kFolder, name);
      found = Exists(redirected);
    }
    if (found) {
      return original(stream, redirected, begin, length, is_tryable, callback,
                      argument);
    }
  }
  return original(stream, path, begin, length, is_tryable, callback, argument);
}

} // namespace core
