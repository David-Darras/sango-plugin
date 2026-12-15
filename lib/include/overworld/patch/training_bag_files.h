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
 * @file training_bag_files.h
 * @brief Gives the training bags of Super Training the values that the user chose.
 */

#pragma once

#include "common.h"

namespace overworld {

/// Reads sdmc:/sango-studio/training/bags.csv and writes its lines in the
/// table of the training bags of the game. A line is
/// "number,kind,effect,strength,points,message" with a number from 1 to 26.
/// The strength is a decimal number. A bag without a line keeps the values of
/// the game. Only for ORAS.
struct TrainingBagFiles {
  /// The number of bags, without the empty bag that has the number 0.
  static constexpr u32 kCount = 26;

  /// Reads the file one time, at the first call. plugin::DrawFrame() calls it
  /// for each frame.
  static void Update();

  /// Writes the lines in the table of the overworld. Overworld::PatchLoad()
  /// calls it when the overworld loads: the table does not exist before.
  static void PatchLoad();
};
} // namespace overworld
