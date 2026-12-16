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


#include "overworld/patch/files/hidden_item_files.h"

#include "core/text/line_reader.h"
#include "overworld/native/hidden_item.h"
#include "ui/log.h"

namespace overworld {

namespace {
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

void ReadItems() {
  core::LineReader reader;
  if (!reader.Open(u"sdmc:/sango-studio/hidden_item/items.csv")) return;
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    s32 n[8];
    if (ReadNumbers(line, n, 8) != 8 || n[0] < 1 ||
        n[0] > static_cast<s32>(HiddenItem::kCount) || n[1] < 0 ||
        n[1] > 0xFFFF || n[2] < 0 || n[2] > 0xFFFF || n[6] < 0 || n[6] > 127) {
      ui::Log::Print(u"hidden items: line %u is not valid",
                     reader.GetLineNumber());
      continue;
    }
    HiddenItem& e = HiddenItem::GetInstance(static_cast<u32>(n[0] - 1));
    e.item_id = static_cast<ItemId>(n[1]);
    e.map_id = static_cast<MapId>(n[2]);
    e.tile_x = static_cast<s16>(n[3]);
    e.height = static_cast<s16>(n[4]);
    e.tile_z = static_cast<s16>(n[5]);
    e.respawn_rate = static_cast<u8>(n[6]) & 0x7F;
    e.is_initially_placed = n[7] != 0 ? 1 : 0;
  }
}

void ReadRandom() {
  core::LineReader reader;
  if (!reader.Open(u"sdmc:/sango-studio/hidden_item/random.csv")) return;
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    s32 n[12];
    if (ReadNumbers(line, n, 12) != 12 || n[0] < 1 ||
        n[0] > static_cast<s32>(RandomHiddenItem::kCount) || n[1] < 0 ||
        n[1] > 0xFFFF) {
      ui::Log::Print(u"random hidden items: line %u is not valid",
                     reader.GetLineNumber());
      continue;
    }
    RandomHiddenItem& e =
        RandomHiddenItem::GetInstance(static_cast<u32>(n[0] - 1));
    e.map_id = static_cast<MapId>(n[1]);
    e.tile_x = static_cast<s16>(n[2]);
    e.height = static_cast<s16>(n[3]);
    e.tile_z = static_cast<s16>(n[4]);
    e.is_mirage_spot = n[5] != 0 ? 1 : 0;
    for (u32 i = 0; i < 6; i++) {
      e.item_id[i] = static_cast<ItemId>(n[6 + i] & 0xFFFF);
    }
  }
}
} // namespace

void HiddenItemFiles::Update() {
#ifdef GAME_ORAS
  static bool is_done = false;
  if (is_done) return;
  is_done = true;
  ReadItems();
  ReadRandom();
#endif
}

} // namespace overworld
