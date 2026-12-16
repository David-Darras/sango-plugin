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
 * @file rest_camera.cc
 * @brief Changes the camera of a battle at rest.
 *
 * The declarations are in battle/patch/choreography/rest_camera.h.
 */

#include "battle/patch/choreography/rest_camera.h"

#include "core/text/line_reader.h"
#include "core/memory.h"
#include "ui/log.h"

namespace battle {

namespace {
#ifdef GAME_ORAS
// The two tables of the game for a battle of one against one: the places of the
// camera and the points that it looks at. Each one has nine places of three
// numbers (the size class of the near Pokémon, then of the far one). The game
// fills them the first time it needs them, so the numbers are written at each
// frame.
constexpr uptr kPlaceTable = 0x8165344;
constexpr uptr kTargetTable = 0x81653B0;
constexpr u32 kClasses = 3;

constexpr const c16* kPath = u"sdmc:/sango-studio/battle/rest_camera.csv";

f32 table[2][kClasses * kClasses][3];
bool is_known[kClasses * kClasses];
bool is_read = false;
bool has_any = false;

void SkipComma(const c8*& p) {
  while (*p == ' ') p++;
  if (*p == ',') p++;
}

bool ReadLine(const c8* line) {
  const c8* p = line;
  s32 near_size;
  s32 far_size;
  s32 number[6];
  if (!core::ParseInt(p, near_size, false)) return false;
  SkipComma(p);
  if (!core::ParseInt(p, far_size, false)) return false;
  for (s32& value : number) {
    SkipComma(p);
    if (!core::ParseInt(p, value)) return false;
  }
  if (near_size < 0 || near_size >= static_cast<s32>(kClasses) || far_size < 0 ||
      far_size >= static_cast<s32>(kClasses)) {
    return false;
  }
  const u32 place = static_cast<u32>(near_size) * kClasses + static_cast<u32>(far_size);
  for (u32 k = 0; k < 3; k++) {
    table[0][place][k] = static_cast<f32>(number[k]);
    table[1][place][k] = static_cast<f32>(number[3 + k]);
  }
  is_known[place] = true;
  return true;
}

void Read() {
  is_read = true;
  has_any = false;
  for (bool& known : is_known) known = false;
  core::LineReader reader;
  if (!reader.Open(kPath)) return;
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    if (ReadLine(line)) {
      has_any = true;
    } else {
      ui::Log::Print(u"rest camera: line %u is not valid", reader.GetLineNumber());
    }
  }
}
#endif
} // namespace

void RestCamera::OnBattleStart() {
#ifdef GAME_ORAS
  is_read = false;
#endif
}

void RestCamera::Update() {
#ifdef GAME_ORAS
  if (!is_read) Read();
  if (!has_any) return;
  for (u32 place = 0; place < kClasses * kClasses; place++) {
    if (!is_known[place]) continue;
    for (u32 which = 0; which < 2; which++) {
      const uptr base = (which == 0 ? kPlaceTable : kTargetTable) + 12 * place;
      for (u32 k = 0; k < 3; k++) {
        u32 bits;
        __builtin_memcpy(&bits, &table[which][place][k], sizeof(bits));
        WRITE32(base + 4 * k, bits);
      }
    }
  }
#endif
}

} // namespace battle
