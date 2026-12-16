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
 * @file crash_report.h
 * @brief Keeps a short report of the last state of the game on the SD card, to
 *        read after a crash or a freeze.
 */

#pragma once

#include "common.h"

namespace core {
/**
 * @brief The crash report.
 *
 * When it is on, the file `sdmc:/sango-studio/plugin/crash_report.txt` always shows the last
 * state that the plugin saw: the last scripts that started (number and zone),
 * the zone, the process and the event of the game, and the time of the game
 * in seconds. The plugin writes it each time a script starts, and when the
 * zone, the process or the event changes. Each write replaces the last one.
 *
 * After a crash or a freeze, close the game and read the file: the last
 * script is the first suspect. For example, when the game stops on a script
 * that does not exist, the first line of the scripts is its number.
 *
 * The report does not give the address of the crash. The system screen of the
 * crash gives it.
 */
class CrashReport {
public:
  /// true: the plugin writes the file. It is off by default (page System).
  static bool is_enabled;

  /// Writes the report when a script starts. The script hook calls it.
  static void OnScriptStart();

  /// Reads the state of the game and writes the report when it changed.
  /// plugin::DrawFrame() calls it one time for each frame.
  static void Update();
};
} // namespace core
