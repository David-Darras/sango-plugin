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

#include "overworld/patch/files/berry_tree_files.h"

#include "core/text/line_reader.h"
#include "core/memory.h"
#include "overworld/address.h"
#include "overworld/native/berry_tree_location.h"
#include "ui/log.h"

namespace overworld {

namespace {
/// A tree of the table of the Berries that a new game plants.
struct DefaultBerry {
  u16 item_id;
  u8 count;
  u8 reserved;
};

/// Reads the numbers of a line. Gives the count that the line has.
u32 ReadNumbers(const c8* p, s32* out, u32 max) {
  u32 count = 0;
  while (count < max && core::ParseInt(p, out[count], false)) {
    count++;
    while (*p == ' ') p++;
    if (*p != ',') break;
    p++;
  }
  return count;
}

/// The places that the file gave, written in the table of the game each time that the overworld loads.
BerryTreeLocation places[BerryTreeFiles::kCount];
bool has_place[BerryTreeFiles::kCount];

void ReadTrees() {
  core::LineReader reader;
  if (!reader.Open(u"sdmc:/sango-studio/berry_tree/trees.csv")) return;
  // The Berries of a new game are in the data of the code that the game does not write.
  MEMORY_SCOPE(address::kBerryDefaultTable,
               BerryTreeFiles::kCount * sizeof(DefaultBerry));
  auto* defaults = reinterpret_cast<DefaultBerry*>(address::kBerryDefaultTable);
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    s32 n[7];
    if (ReadNumbers(line, n, 7) != 7 || n[0] < 1 ||
        n[0] > static_cast<s32>(BerryTreeFiles::kCount) || n[1] < 0 ||
        n[1] > 0xFFFF || n[2] < 0 || n[2] > 255 || n[3] < 0 || n[3] > 0xFFFF ||
        n[4] < 0 || n[4] > 0xFFFF || n[6] < 0 || n[6] > 0xFFFF) {
      ui::Log::Print(u"berry trees: line %u is not valid",
                     reader.GetLineNumber());
      continue;
    }
    const u32 index = static_cast<u32>(n[0] - 1);
    defaults[index].item_id = static_cast<u16>(n[1]);
    defaults[index].count = static_cast<u8>(n[2]);
    BerryTreeLocation& place = places[index];
    place.map_id = static_cast<MapId>(n[3]);
    place.tile_x = static_cast<u16>(n[4]);
    place.height = static_cast<s16>(n[5]);
    place.tile_z = static_cast<u16>(n[6]);
    has_place[index] = true;
  }
}
} // namespace

void BerryTreeFiles::Update() {
#ifdef GAME_ORAS
  static bool is_done = false;
  if (is_done) return;
  is_done = true;
  ReadTrees();
#endif
}

void BerryTreeFiles::PatchLoad() {
#ifdef GAME_ORAS
  // The places are in the data of the overworld, which exists only when the overworld is loaded.
  MEMORY_SCOPE(address::kBerryTreeLocationTable,
               kCount * sizeof(BerryTreeLocation));
  for (u32 i = 0; i < kCount; i++) {
    if (has_place[i]) BerryTreeLocation::GetInstance(i) = places[i];
  }
#endif
}

} // namespace overworld
