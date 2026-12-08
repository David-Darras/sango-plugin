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
 * @file logo.h
 * @brief The logo of Sango Studio, drawn by the plugin.
 */

#pragma once

#include "common.h"

namespace ui {
/**
 * @brief Draws the logo. The plugin holds its pixels: no file is necessary.
 * @param x The left edge, in pixels of the screen.
 * @param y The top edge, in pixels of the screen.
 * @param size The width and the height.
 * @param opacity 0 (hidden) to 1 (opaque).
 */
void DrawLogo(s32 x, s32 y, s32 size, f32 opacity);
} // namespace ui
