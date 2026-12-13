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
  /// Follows the map of the player, and loads it again after a change. Call it
  /// at each frame.
  static void Update();
  /// Compares the file of the current map. Call it after a change of the files.
  static void OnStudioChange();
  /// The number of maps that the table of the maps can have when Sango Studio
  /// made maps after the last map of the game.
  static constexpr u32 kMaxMaps = 1024;
  /// Lets the game have maps after its last map (ORAS only). When the table of
  /// the maps of Sango Studio has room for kMaxMaps maps, the game accepts the
  /// new map numbers. Call it before LoadMapTable().
  static void PatchMapCount();
  /**
   * @brief Gives the game the table of the maps of Sango Studio (ORAS only).
   *
   * The game reads its table when it starts, before the plugin can change the
   * file that it reads. This function puts the table of the SD card in memory
   * instead: the settings of each map (music, weather...) are then the ones of
   * Sango Studio.
   *
   * @return false when the game did not read its table yet: call it again.
   */
  static bool LoadMapTable();
  /**
   * @brief Gives the maps that Sango Studio made their names in a list of maps.
   *
   * Reads sdmc:/sango-studio/overworld/zone/names.csv (one line for each map:
   * number,name). A map that is not in the file keeps its name of the list.
   *
   * A map after the last map of the game (number 536 and more) gets its name
   * too; the numbers between have the name "Unused map".
   *
   * @param names The names of the maps, by map number.
   * @param capacity The room of the list.
   * @param game_count The number of maps of the game: the names of the list
   *        that come before are the ones that the game has.
   * @return The number of names to show in a list of maps.
   */
  static u32 ApplyNames(const c8** names, u32 capacity, u32 game_count);

private:
  /// True when the SD card has map blocks of Sango Studio.
  static bool HasStudioBlocks();
  /// Removes a check of the game that a map block of the SD card can fail: the
  /// game looks at the block before the end of its read, then stops. The game
  /// tests the end of the read just after, and tries again later. Call it only
  /// when the field module is loaded.
  static void PatchBlockCheck();

  /// No map.
  static constexpr u32 kNone = 0xFFFFFFFF;

  /// A value that changes with the content of the file of a map: 0 without a
  /// file.
  static u32 Hash(u32 map);
  /// The size of the table of the maps of Sango Studio, 0 without one.
  static u32 TableSize();
  /// Gives the new maps their place in the table of the script of each map
  /// (ORAS only). The table of the game has no room for them: the game then
  /// reads a wrong number and stops for some seconds when the player comes in.
  static void PatchMapScripts();

  u32 map_ = kNone; ///< The map that the plugin follows.
  u32 hash_ = 0;    ///< The value of its file at its load.
  /// true: the SD card has map blocks of Sango Studio.
  bool has_blocks_ = false;
  /// true: the game has the table of the maps of Sango Studio, or there is none.
  bool has_table_ = false;
  /// true: the file changed. The map loads again when the player walks.
  bool is_waiting_ = false;
  /// true when place_x_ and place_z_ have the place of the player.
  bool has_place_ = false;
  f32 place_x_ = 0;
  f32 place_z_ = 0;
};

} // namespace overworld
