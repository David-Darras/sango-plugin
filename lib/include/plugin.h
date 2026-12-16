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
 * @file plugin.h
 * @brief The functions that a product calls to start the plugin.
 *
 * A product calls them in this order, in its Initialize() function:
 * 1. InitializeEngine(): installs the features of the library and the hooks
 *    of HOOK().
 * 2. (The product sets its settings and its callbacks.)
 * 3. OpenApplication(): shows the application of the product (its menu).
 * 4. Start(): runs a function of the product at each frame.
 *
 * The function of each frame calls UpdateFrame(), then DrawFrame().
 *
 * @see docs/concepts/architecture.md
 */

#pragma once

#include "common.h"

namespace ui {
class Application;
}

namespace plugin {

/// Installs the hooks and the patches of all the features of the library.
/// Then installs the hooks of HOOK(), also the hooks of the product.
void InitializeEngine();

/// Shows an application of the product: its menu, for example. The library
/// updates it and draws it at each frame.
void OpenApplication(ui::Application& application);

/**
 * @brief Starts the plugin.
 * @param every_frame A function that the game calls one time for each frame.
 *        It must call UpdateFrame() and DrawFrame().
 */
void Start(void (*every_frame)());

/// Updates the application, the cheat codes and the features that change at each
/// frame. Call it one time for each frame.
void UpdateFrame();

/// Adds a function that UpdateFrame() calls at each frame, after the menu.
/// A feature that only some products use calls it: the other products then
/// do not contain its code. Returns false when the list is full.
bool AddFrameListener(void (*listener)());

/// Draws the application on the two screens. Call it one time for each frame,
/// after UpdateFrame().
void DrawFrame();
} // namespace plugin
