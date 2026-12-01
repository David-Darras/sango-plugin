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
 * @file studio_map.h
 * @brief Loads the current map again when Sango Studio changes its file.
 */

#pragma once

#include "common.h"

namespace overworld {

/**
 * @brief Loads the current map again after a change of Sango Studio.
 *
 * Sango Studio writes the file of a map (its events and its wild Pokémon) in
 * sdmc:/sango-studio/overworld/zone. The game reads it when it loads the map.
 * When this file changes while the player is in the map, the plugin loads the
 * map again at the next step of the player: at this time no menu is open. ORAS
 * only. core::StudioFiles calls this class.
 */
class StudioMap {
  MAKE_SINGLETON(StudioMap)
public:
  bool is_enabled = false; ///< Loads the changed map again.

  /// Follows the map of the player, and loads it again after a change. Call it
  /// at each frame.
  static void Update();
  /// Compares the file of the current map. Call it after a change of the files.
  static void OnStudioChange();

private:
  /// No map.
  static constexpr u32 kNone = 0xFFFFFFFF;

  /// A value that changes with the content of the file of a map: 0 without a
  /// file.
  static u32 Hash(u32 map);

  u32 map_ = kNone; ///< The map that the plugin follows.
  u32 hash_ = 0;    ///< The value of its file at its load.
  /// true: the file changed. The map loads again when the player walks.
  bool is_waiting_ = false;
  /// true when place_x_ and place_z_ have the place of the player.
  bool has_place_ = false;
  f32 place_x_ = 0;
  f32 place_z_ = 0;
};

} // namespace overworld
