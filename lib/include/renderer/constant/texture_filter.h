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
 * @file texture_filter.h
 * @brief The color filters of the 3D Pokémon models.
 */

#pragma once

#include <types.h>

namespace renderer {

/// A color filter of the 3D Pokémon models. See renderer::ModelFilter. The
/// order is the order of the list of the menu.
enum class TextureFilter : u8 {
  kNormal, ///< RGB: the colors of the game.
  kGrb, ///< The red and the green change places.
  kBgr,
  kRbg,
  kGbr,
  kBrg,
  kInverted, ///< (1 - R) (1 - G) (1 - B).
  kInvertedGrb,
  kInvertedBgr,
  kDarker,
  kBrighter,
  kAllBlack,
  kAllWhite,
  kGrayscale, ///< Black and white.
  kSepia,
  kLightOnly, ///< Only the light of the scene, without the textures.
  kSpecularOnly, ///< Only the shiny parts.
  kRimLight,
  kGhost, ///< The model is half transparent.
  kBalloon, ///< A blue balloon, as the targets of Super Training.
  kHologram, ///< Blue, transparent, with bright edges that flicker.
  kChrome, ///< A mirror metal: strong contrast and sharp lights.
  kGold, ///< The same metal, in gold.
  kNeon, ///< A black body with edges of light.
  kRainbow, ///< A glossy body that goes through all the colors.
  kFoil, ///< As a foil card: the color changes from the middle to the edges.
  kAura, ///< The colors of the game, with a golden light around that pulses.
  kLava, ///< A dark body where the dark parts and the edges glow.
  kThermal, ///< As a camera that sees heat: blue, red, then yellow.
  kGalaxy, ///< A night sky: deep violet, colored edges and sparks.
  kDisco, ///< Each material takes its own colors, that change in rhythm.
  kShadow, ///< A very dark violet body with a purple light that moves.
  kElectric, ///< The colors of the game, with yellow flashes on the edges.
  kFrozen, ///< Ice: pale blue, white edges and a strong gloss.
  kStatue, ///< Stone: only the shades of the textures, and a dull gloss.
  kGhostly, ///< Only the edges show, and they appear and disappear.
  kMatrix, ///< Black, with the details and the edges in a green that blinks.
  kManga, ///< Black and white with a strong contrast, and white edges.
  kCount,
};

} // namespace renderer
