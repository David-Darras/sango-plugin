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
 * @file script_log.h
 * @brief Shows the overworld scripts that start, on the top screen.
 */

#pragma once

#include "common.h"

namespace ui {

/**
 * @brief Keeps the last scripts that the game starts and shows them at the
 * top-right of the top screen.
 *
 * A script has no argument besides its number and the zone where it starts,
 * so a line shows the number, the zone and the kind of the script. The log
 * records the start of a script before the game checks the number: when the
 * game stops on a number that does not exist, the last line is that number.
 *
 * The log always records, even when the display is off, because the crash
 * report reads it with GetRecent().
 */
class ScriptLog {
  MAKE_SINGLETON(ScriptLog)
public:
  /// true: the lines show on the screen. It is off by default.
  bool is_enabled = false;

  /// Notes the start of a script. The script hook calls it.
  static void Record(u16 zone_id, s32 script_id);

  /// Gives a script that started: `back` 0 is the last one, 1 the one before.
  /// Returns false when there is no such script.
  static bool GetRecent(u32 back, u16* zone_id, s32* script_id);

  /// Draws the lines. plugin::DrawFrame() calls it, one time for each frame.
  static void DrawTop();

private:
  static constexpr u32 kMaxLines = 9;
  static constexpr u32 kLifeFrames = 600;

  struct Line {
    u16 zone_id;
    s32 script_id;
    u32 count; ///< How many times the same script started in a row.
    u32 frame; ///< The frame of the last start.
  };

  Line lines_[kMaxLines] = {};
  u32 line_count_ = 0;
  u32 frame_ = 0;
};
} // namespace ui
