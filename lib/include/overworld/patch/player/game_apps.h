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
 * @file game_apps.h
 * @brief Opens the shops and the demos of the game from the menu.
 */

#pragma once

#include "common.h"
#include "script/patch/context.h"

namespace overworld {

/// A screen of the game that the menu can open.
enum class GameApp : u8 {
  kShopBuy, ///< The Poke Mart, to buy. The value is the number of the shop.
  kShopSell, ///< The Poke Mart, to sell.
  kEggDemo, ///< The hatching of an Egg. The value is the place in the team.
  kRenamePokemon, ///< The nickname screen. The value is the place in the team.
  kCaptureDemo, ///< The catch of a Pokemon.
  kHallOfFameDemo, ///< The Hall of Fame animation.
  kCount,
};

/**
 * @brief Opens a shop or a demo of the game, as a script of the library.
 *
 * Call Open() after the menu closes. The game shows the screen, then comes
 * back to the map. ORAS only: X and Y do nothing.
 */
class GameApps {
  MAKE_SINGLETON(GameApps)

public:
  static void Initialize();

  /// Opens a screen. `value` is the number of the shop, or the place in the team
  /// (0 is the first); the other screens ignore it.
  static void Open(GameApp app, u32 value = 0);

private:
  static void Run(script::Context& script);

  GameApp app_ = GameApp::kShopBuy;
  u32 value_ = 0;
};
} // namespace overworld
