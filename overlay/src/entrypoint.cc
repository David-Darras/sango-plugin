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
 * @file entrypoint.cc
 * @brief The overlay: all the pages of the library in one menu.
 *
 * Use the overlay to explore and to change the game while it runs.
 */

#include "plugin.h"
#include "ui/page/pages.h"
#include "ui/painter.h"

static void EveryFrame() {
  plugin::UpdateFrame();
  plugin::DrawFrame();
}

void Initialize() {
  plugin::InitializeEngine();

  plugin::OpenMenu(ui::MainAppPainter::GetInstance(), ui::LoadTopPage);
  plugin::Start(EveryFrame);
}
