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
 * @file studio_features.h
 * @brief The features that Sango Studio sets.
 */

#pragma once

#include "common.h"

namespace core {
/**
 * @brief Sets the features of the plugin, as the Features page of Sango Studio
 * asks.
 *
 * Without settings, the game is the game: every feature is off. The file is
 * read again each time that Sango Studio changes a file: a setting that leaves
 * the file takes back the value that it had before. The file is
 * `sdmc:/sango-studio/features.ini`. Its section `[features]` has one line for
 * each setting that the user changed. A setting without a line keeps the value
 * that the product gives it. The menu of the plugin can still change a setting
 * while the game runs.
 *
 * A value is a number: 1 or 0 for a switch, a whole number for a choice or a
 * species, a decimal number, or a color as RRGGBB in hexadecimal.
 *
 * @code
 * [features]
 * battle.hp_gradient = 1
 * graphics.outline_color = FF8000
 * flight.speed = 1.5
 * @endcode
 */
class StudioFeatures {
public:
  /// Reads the file and sets the features. plugin::Start() calls it, after the
  /// settings of the product, and core::StudioFiles calls it again after a
  /// change. Without the file, nothing changes.
  static void Apply();

  /// Writes the file when the player changes a setting in the menu: the file
  /// holds the settings that differ from the game, and keeps the lines that
  /// the plugin does not know. plugin::DrawFrame() calls it for each frame; it
  /// looks at the settings twice each second and writes at most every five
  /// seconds.
  static void Update();

  /// Starts from zero, as the same button of Sango Studio: removes every file
  /// and folder in `sdmc:/sango-studio` except the folder `plugin`, then takes
  /// the settings back to the values of the game. The data that the game
  /// already loaded stays until the next start. Returns how many files and
  /// folders it removed, or -1 when the SD card does not answer.
  static s32 ResetAll();
};
} // namespace core
