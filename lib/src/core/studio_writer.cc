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
 * @file studio_writer.cc
 * @brief Keeps the changes of the menu on the SD card.
 *
 * The declarations are in core/patch/studio_writer.h.
 */

#include "core/patch/studio_writer.h"

#include <cstring>

#include "system/native/file.h"

namespace core {

namespace {
constexpr c16 kRoot[] = u"sdmc:/sango-studio/";
constexpr c16 kReloadPath[] = u"sdmc:/sango-studio/reload.bin";
constexpr u32 kHeaderSize = 12;
constexpr u32 kPathSize = 64;
constexpr u32 kMaxPaths = 256;
/// The signature of the part with the last changes ("SLST") and its count.
constexpr u32 kRecentSignature = 0x54534C53;

/// The path of a file on the SD card. Returns false when it does not fit.
bool FullPath(const c8* relative, c16* out, u32 capacity) {
  u32 at = 0;
  for (const c16* c = kRoot; *c != 0; c++) out[at++] = *c;
  for (const c8* c = relative; *c != 0; c++) {
    if (at + 1 >= capacity) return false;
    out[at++] = static_cast<c16>(static_cast<u8>(*c));
  }
  out[at] = 0;
  return true;
}

/// Makes each folder of a path. The SD card must be mounted.
void MakeFolders(const c8* relative) {
  sys::File::CreateDirectory(u"sdmc:/sango-studio");
  c16 path[96];
  u32 at = 0;
  for (const c16* c = kRoot; *c != 0 && at < 95; c++) path[at++] = *c;
  // The root has a "/" at its end: the folders of the path follow it.
  for (const c8* c = relative; *c != 0 && at < 95; c++) {
    if (*c == '/') {
      path[at] = 0;
      sys::File::CreateDirectory(path);
    }
    path[at++] = static_cast<c16>(static_cast<u8>(*c));
  }
}

/// Lists a path in reload.bin when it is not there yet. The counter does not
/// change: the plugin has the data already.
void ListPath(const c8* relative) {
  const u32 length = static_cast<u32>(std::strlen(relative));
  if (length == 0 || length >= kPathSize) return;
  static u8 bytes[kHeaderSize + kMaxPaths * kPathSize + 8];
  std::memset(bytes, 0, sizeof(bytes));
  const u32 size = sys::File::ReadAll(kReloadPath, bytes, sizeof(bytes));
  u32 count = 0;
  if (size >= kHeaderSize && std::memcmp(bytes, "SREL", 4) == 0) {
    std::memcpy(&count, bytes + 8, 4);
    if (count > kMaxPaths) count = kMaxPaths;
  } else {
    // No file yet: a new one, without a path.
    std::memset(bytes, 0, sizeof(bytes));
    std::memcpy(bytes, "SREL", 4);
    std::memcpy(bytes + kHeaderSize + kMaxPaths * kPathSize, &kRecentSignature, 4);
    sys::File file;
    file.Open(kReloadPath);
    if (!file.IsOpen()) return;
    file.Write(bytes, sizeof(bytes));
    file.Close();
  }
  for (u32 i = 0; i < count; i++) {
    if (std::strncmp(reinterpret_cast<const c8*>(bytes + kHeaderSize + i * kPathSize),
                     relative, kPathSize) == 0) {
      return;
    }
  }
  // The list is full: the oldest path goes out, as in Sango Studio.
  if (count >= kMaxPaths) {
    std::memmove(bytes + kHeaderSize, bytes + kHeaderSize + kPathSize,
                 (kMaxPaths - 1) * kPathSize);
    count = kMaxPaths - 1;
    sys::File whole;
    whole.Open(kReloadPath, sys::File::kRead | sys::File::kWrite);
    if (!whole.IsOpen()) return;
    whole.Write(bytes + kHeaderSize, (kMaxPaths - 1) * kPathSize, kHeaderSize);
    whole.Close();
  }
  u8 slot[kPathSize];
  std::memset(slot, 0, sizeof(slot));
  std::memcpy(slot, relative, length);
  sys::File path_file;
  path_file.Open(kReloadPath, sys::File::kRead | sys::File::kWrite);
  if (!path_file.IsOpen()) return;
  path_file.Write(slot, kPathSize, kHeaderSize + count * kPathSize);
  path_file.Close();
  count++;
  sys::File count_file;
  count_file.Open(kReloadPath, sys::File::kRead | sys::File::kWrite);
  if (!count_file.IsOpen()) return;
  count_file.Write(&count, 4, 8);
  count_file.Close();
}
} // namespace

bool StudioWriter::Write(const c8* relative, const void* data, u32 size) {
  c16 path[96];
  if (!FullPath(relative, path, 96)) return false;
  sys::File::MountSdmc();
  MakeFolders(relative);
  // A new file: the old one goes first, so that a shorter file has no old end.
  sys::File file(path, true);
  if (!file.IsOpen()) return false;
  file.Write(data, size);
  file.Close();
  ListPath(relative);
  return true;
}

void StudioWriter::Remove(const c8* relative) {
  c16 path[96];
  if (!FullPath(relative, path, 96)) return;
  sys::File::Delete(path);
}

u32 StudioWriter::Read(const c8* relative, void* buffer, u32 capacity) {
  c16 path[96];
  if (!FullPath(relative, path, 96)) return 0;
  return sys::File::ReadAll(path, buffer, capacity);
}

} // namespace core
