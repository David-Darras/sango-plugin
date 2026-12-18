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
 * @file page_top.cc
 * @brief The root page of the overlay and the pages that group the others.
 *
 * Rules of the tree:
 * - a page has 9 entries or less when it can (one screen of the list);
 * - what the player uses most is at the top of the page, not in a folder;
 * - the rest is in a folder (a page of its own), never 3 screens of scroll;
 * - the tree is 3 levels deep at most for the usual features.
 */

#include "battle/patch/extension/game_extension.h"
#include "core/patch/game_speed.h"
#include "core/debug/problems.h"
#include "savedata/native/pokemon_team.h"
#include "savedata/native/savedata.h"
#include "ui/main_application.h"
#include "ui/page/pages.h"

namespace ui {
// The first page: a circle of eight buttons, the first one on top, then
// clockwise. The first five are what the player uses most: the helpers, the
// Pokemon, the sound, the places and the battles. Then the graphics, everything
// that the save file holds, and the plugin itself. X opens the pinned
// entries from any page.
void LoadTopPage(MainApplication& app, void* args) {
  app.AsPie()
     .Add("Gameplay", LoadGameplayPage)
     .Add("Pokemon", LoadTeamPage)
     .Add("Sound", LoadSoundPage)
     .Add("Overworld", LoadOverworldPage)
     .Add("Battle", LoadBattlePage)
     .Add("Graphics", LoadGraphicsPage)
     .Add("Save Data", LoadSavePage)
     .Add("Plugin", LoadToolsPage);
}

// The tables of the game (the species, the moves, the items, the types).
// They are in Sango Studio: the menu does not show them.
void LoadDatabasePage(MainApplication& app, void* args) {
  app.AsPie();
  LoadGameDataPage(app, args);
}

// The plugin itself: a circle of folders. The menu settings, what the screen
// shows, the diagnostics, the log and the utils.
void LoadToolsPage(MainApplication& app, void* args) {
  app.AsPie()
     .Add("Menu Settings", LoadThemePage);
  // The page shows only when there is something to read in it.
  if (core::Problems::GetCount() != 0) {
    app.Add("Problems", LoadProblemsPage);
  }
  AddPluginFolders(app);
}
} // namespace ui
