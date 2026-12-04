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
 * @file machine_moves.cc
 * @brief Gives the TMs and HMs the moves that the user chose.
 *
 * The declarations are in pokemon/patch/machine_moves.h.
 */

#include "pokemon/patch/machine_moves.h"

#include "core/line_reader.h"
#include "pokemon/native/technical_machine_table.h"
#include "ui/log.h"

namespace pokemon {

namespace {
/// The TMs and the HMs of ORAS.
constexpr s32 kMachineCount = 107;
} // namespace

void MachineMoves::Update() {
#ifdef GAME_ORAS
  static bool is_done = false;
  if (is_done) return;
  is_done = true;
  core::LineReader reader;
  if (!reader.Open(u"sdmc:/sango-studio/machine/moves.csv")) return;
  MoveId* table = TechnicalMachineTable::GetTable();
  c8 line[48];
  while (reader.Next(line, sizeof(line))) {
    const c8* p = line;
    s32 number;
    s32 move;
    if (!core::ParseInt(p, number, false)) {
      ui::Log::Print(u"machine moves: line %u is not valid", reader.GetLineNumber());
      continue;
    }
    while (*p == ' ') p++;
    if (*p == ',') p++;
    if (!core::ParseInt(p, move, false) || number < 1 ||
        number > kMachineCount || move < 1 || move > 0xFFFF) {
      ui::Log::Print(u"machine moves: line %u is not valid", reader.GetLineNumber());
      continue;
    }
    table[number - 1] = static_cast<MoveId>(move);
  }
#endif
}

} // namespace pokemon
