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

#pragma once

#include "common.h"

namespace core {

/**
 * @file studio_writer.h
 * @brief Keeps the changes of the menu on the SD card, in the files of Sango Studio.
 *
 * A change in "Game Data" lasts only until the game stops. This class writes
 * the changed data in the same file that Sango Studio writes, and lists the
 * file in reload.bin. Sango Studio then shows the change, and the plugin
 * reads the file at the next start.
 */
class StudioWriter {
public:
  /// Writes `size` bytes in the file `relative` of the folder of the studio
  /// (for example "move/data/12.bin"), and lists the file in reload.bin so
  /// that the plugin loads it at the next start. Makes the folders. Returns
  /// false when the file cannot be written.
  static bool Write(const c8* relative, const void* data, u32 size);

  /// Deletes the file `relative`. The list in reload.bin keeps the path: a
  /// file that is gone gives the data of the game back.
  static void Remove(const c8* relative);

  /// Reads the file `relative` into `buffer`. Returns its size, or 0 when it
  /// is not there.
  static u32 Read(const c8* relative, void* buffer, u32 capacity);
};

} // namespace core
