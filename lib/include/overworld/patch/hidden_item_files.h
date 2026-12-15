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
 * @file hidden_item_files.h
 * @brief Gives the hidden items the values that the user chose.
 */

#pragma once

#include "common.h"

namespace overworld {

/// Reads sdmc:/sango-studio/hidden_item/items.csv and random.csv, and writes
/// their lines in the tables of the hidden items. A line of items.csv is
/// "number,item,map,tile_x,height,tile_z,respawn_rate,placed" with a number from
/// 1 to 171. A line of random.csv is
/// "number,map,tile_x,height,tile_z,mirage,item1,...,item6" with a number from
/// 1 to 33. An item without a line keeps the values of the game. Only for ORAS.
struct HiddenItemFiles {
  /// Reads the files one time, at the first call. plugin::DrawFrame() calls it
  /// for each frame.
  static void Update();
};
} // namespace overworld
