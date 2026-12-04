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
 * @file flag_watcher.h
 * @brief Shows the event flags and the script variables that change, on the
 *        top screen.
 */

#pragma once

#include "common.h"

namespace ui {

/**
 * @brief Shows the last changes of the event flags and of the script
 * variables, at the top-left of the top screen, while the game runs.
 *
 * Use it to see what a script does: a line appears when a flag turns on or
 * off, or when a variable changes. A line stays on the screen for about five
 * seconds. When a variable changes again, its line is updated and stays
 * longer: a counter that changes at each frame uses one line.
 *
 * The watcher compares the flags and the variables with the ones of the
 * previous frame. It starts at the first frame after the save data is
 * available, and it does not show the values that the game loads. Alpha
 * Sapphire and Omega Ruby only.
 */
class FlagWatcher {
  MAKE_SINGLETON(FlagWatcher)
public:
  /// true: the watcher works. It is off by default.
  bool is_enabled = false;

  /// Reads the flags and the variables, and draws the lines.
  /// plugin::DrawFrame() calls it, one time for each frame.
  static void DrawTop();

private:
  /// The most lines on the screen.
  static constexpr u32 kMaxLines = 9;
  /// The frames that a line stays after its last change.
  static constexpr u32 kLifeFrames = 300;
  /// The numbers of the game: 376 variables and 416 bytes of flags.
  static constexpr u32 kVariableCount = 376;
  static constexpr u32 kFlagBytes = 416;

  struct Line {
    bool is_flag;
    u16 number; ///< The number of the flag or of the variable.
    u16 old_value;
    u16 new_value;
    u32 frame; ///< The frame of the last change.
  };

  /// Adds a line, or updates the line of the same flag or variable.
  void Report(bool is_flag, u16 number, u16 old_value, u16 new_value);
  /// Compares the save data with the copy of the last frame.
  void Compare();

  Line lines_[kMaxLines] = {};
  u32 line_count_ = 0;
  u32 frame_ = 0;
  bool has_copy_ = false;
  u16 variables_[kVariableCount] = {};
  u8 flags_[kFlagBytes] = {};
};
} // namespace ui
