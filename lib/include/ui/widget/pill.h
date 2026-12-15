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
 * @file pill.h
 * @brief A rounded button: a rectangle with two round ends.
 */

#pragma once

#include "common.h"

namespace ui {
/**
 * @brief Draws a rectangle with round ends (a pill) in one color.
 *
 * Two small textures (the left half and the right half of a disc) make the
 * ends, and one rectangle fills the middle: three draws, and no pixel is
 * drawn two times, so a color with a transparency stays even. The color
 * multiplies the white of the textures: one texture serves all the colors.
 */
void DrawPill(s32 x, s32 y, s32 width, s32 height, Color color);

/// Draws a tall bar with a round top and a round bottom (the bar of a list).
void DrawVerticalPill(s32 x, s32 y, s32 width, s32 height, Color color);
} // namespace ui
