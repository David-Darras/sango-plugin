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
 * @file boot.h
 * @brief The control of the start of the game by the boot of the plugin.
 */

#pragma once

namespace boot {

/**
 * @brief Lets the game run again.
 *
 * The boot stops the game at its first frame, so the plugin installs its
 * hooks and patches before the game does anything. Call this function when
 * they are all in place. It also removes the stop from the game function of
 * each frame, so call it before this function gets its own hook. The game
 * waits at most 30 seconds.
 */
void ReleaseGame();

} // namespace boot
