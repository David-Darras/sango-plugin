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

#include "overworld/patch/files/training_bag_files.h"

#include "core/text/line_reader.h"
#include "core/memory.h"
#include "overworld/address.h"
#include "ui/log.h"

namespace overworld {

namespace {
/// A bag in the table of the game: 12 bytes.
struct Bag {
  u16 kind;
  u16 effect;
  f32 strength;
  u16 points;
  u16 message;
};

Bag bags[TrainingBagFiles::kCount + 1];
bool has_bag[TrainingBagFiles::kCount + 1];

/// Reads the whole numbers of a line, then the decimal number. Gives true when
/// the line is complete.
bool ReadLine(const c8* p, s32* n, f32& strength) {
  const s32 order[6] = {0, 1, 2, -1, 3, 4};  // The fourth field is decimal.
  for (u32 i = 0; i < 6; i++) {
    while (*p == ' ') p++;
    if (order[i] < 0) {
      // A decimal number: whole part, then up to three digits after a dot.
      s32 whole = 0;
      if (!core::ParseInt(p, whole, false)) return false;
      s32 fraction = 0, scale = 1;
      if (*p == '.') {
        p++;
        while (*p >= '0' && *p <= '9' && scale < 1000) {
          fraction = fraction * 10 + (*p - '0');
          scale *= 10;
          p++;
        }
      }
      strength = static_cast<f32>(whole) +
                 static_cast<f32>(fraction) / static_cast<f32>(scale);
    } else if (!core::ParseInt(p, n[order[i]], false)) {
      return false;
    }
    while (*p == ' ') p++;
    if (i < 5) {
      if (*p != ',') return false;
      p++;
    }
  }
  return true;
}

void ReadBags() {
  core::LineReader reader;
  if (!reader.Open(u"sdmc:/sango-studio/training/bags.csv")) return;
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    s32 n[5];  // number, kind, effect, points, message
    f32 strength = 0.0f;
    if (!ReadLine(line, n, strength) || n[0] < 1 ||
        n[0] > static_cast<s32>(TrainingBagFiles::kCount) || n[1] < 0 ||
        n[1] > 7 || n[2] < 0 || n[2] > 13 || n[3] < 0 || n[3] > 0xFFFF ||
        n[4] < 0 || n[4] > 13) {
      ui::Log::Print(u"training bags: line %u is not valid",
                     reader.GetLineNumber());
      continue;
    }
    Bag& bag = bags[n[0]];
    bag.kind = static_cast<u16>(n[1]);
    bag.effect = static_cast<u16>(n[2]);
    bag.strength = strength;
    bag.points = static_cast<u16>(n[3]);
    bag.message = static_cast<u16>(n[4]);
    has_bag[n[0]] = true;
  }
}
} // namespace

void TrainingBagFiles::Update() {
#ifdef GAME_ORAS
  static bool is_done = false;
  if (is_done) return;
  is_done = true;
  ReadBags();
#endif
}

void TrainingBagFiles::PatchLoad() {
#ifdef GAME_ORAS
  // The table is in the data of the overworld, which exists only when the
  // overworld is loaded.
  MEMORY_SCOPE(address::kTrainingBagTable, (kCount + 1) * sizeof(Bag));
  auto* table = reinterpret_cast<Bag*>(address::kTrainingBagTable);
  for (u32 i = 1; i <= kCount; i++) {
    if (has_bag[i]) table[i] = bags[i];
  }
#endif
}

} // namespace overworld
