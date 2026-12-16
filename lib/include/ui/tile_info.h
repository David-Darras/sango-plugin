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
 * @file tile_info.h
 * @brief Shows what is under the player on the top screen: the zone, the
 *        tile, the event and the weather.
 */

#pragma once

#include "common.h"

namespace ui {

/**
 * @brief Shows four lines at the bottom-left of the top screen while the
 * player walks in the world and the menu is closed:
 *
 * - the zone and the position of the player (tile and height);
 * - the kind of the tile (wall, water, grass or plain);
 * - the event on the tile: a sign, a trigger or a warp, with its number;
 * - the weather now.
 *
 * Use it to work on the maps. Alpha Sapphire and Omega Ruby only.
 */
class TileInfo {
  MAKE_SINGLETON(TileInfo)
public:
  /// true: the lines show on the screen. It is off by default.
  bool is_enabled = false;

  /// Draws the lines. plugin::DrawFrame() calls it, one time for each frame.
  static void DrawTop();

  /// Draws the tile and the height of the player at the top-left of the top
  /// screen while Noclip is on. plugin::DrawFrame() calls it.
  static void DrawNoclip();
};
} // namespace ui
