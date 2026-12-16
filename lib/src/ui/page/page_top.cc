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

#include "battle/patch/game_extension.h"
#include "core/native/event_manager.h"
#include "core/patch/game_speed.h"
#include "core/patch/studio_features.h"
#include "core/problems.h"
#include "savedata/native/pokemon_team.h"
#include "savedata/native/savedata.h"
#include "ui/main_application.h"
#include "ui/page/pages.h"
#include "ui/performance_overlay.h"

namespace ui {
// The first page: a circle of eight buttons, the first one on top, then
// clockwise. The first five are what the player uses most: the helpers, the
// team, the bag, the places and the battles. Then the graphics, everything
// that the save file holds, and the plugin itself. X opens the pinned
// entries from any page.
void LoadTopPage(MainApplication& app, void* args) {
  app.AsPie()
     .Add("Play", LoadPlayPage)
     .Add("Pokemon", LoadTeamPage)
     .Add("Bag", LoadBagPage)
     .Add("World", LoadOverworldPage)
     .Add("Battle", LoadBattlePage)
     .Add("Graphics", LoadGraphicsPage)
     .Add("Save Data", LoadSavePage)
     .Add("Plugin", LoadToolsPage);
}

// The bag, the money and the Berry trees.
void LoadBagPage(MainApplication& app, void* args) {
  app.AddSection("Items")
     .Add("Bag Items", LoadSaveDataBagItemsPage)
     .Add("Repel", LoadSaveDataRepelPage)
     .AddSection("Money")
     .Add("Money And Battle Points", LoadSaveDataTrainerPage)
     .WithDescription("The money, the Battle Points and the trainer card.")
     .AddSection("More")
     .Add("Bag Order And Shortcuts", LoadSaveDataBagMetadataPage)
     .Add("Berry Trees", LoadSaveDataBerryTreePage);
}

// The tables of the game (the species, the moves, the items, the types).
// They are in Sango Studio: the menu does not show them.
void LoadDatabasePage(MainApplication& app, void* args) {
  app.AsPie();
  LoadGameDataPage(app, args);
  if (PageExtensions::GetInstance().data_section != nullptr) {
    PageExtensions::GetInstance().data_section(app);
  }
}

void ResetEverything(void*) {
  const s32 removed = core::StudioFeatures::ResetAll();
  if (removed < 0) {
    MainApplication::GetInstance().ShowToast("The SD card does not answer.");
  } else {
    MainApplication::GetInstance().ShowToast("Reset done. Restart the game.");
  }
}

static const c8* kFrameRateNames[] = {"Default", "30 FPS", "60 FPS"};

void OpenSearchPage(void*) { MainApplication::GetInstance().OpenSearch(); }

// The plugin itself: the menu, the save slots, the diagnostics, the rules.
void LoadToolsPage(MainApplication& app, void* args) {
  app.AddSection("Menu")
     .Add("Search", OpenSearchPage)
     .Add("Plugin Theme", LoadThemePage)
     .AddSection("Speed")
     .Add("Show FPS", PerformanceOverlay::GetInstance().is_enabled)
     .Add("Frame Rate", core::GameSpeed::GetInstance().frame_rate)
     .WithArray(kFrameRateNames, SIZE(kFrameRateNames))
     .WithDescription("Game: the engine chooses (30 frames in the field). "
         "60 FPS is smoother, but some animations and scripts run too fast.")
     .AddSection("Save File")
     .Add("Slots", LoadSaveSlotsPage)
     .AddSection("Diagnostics")
     .Add("Log", LoadLogPage);
  // The page shows only when there is something to read in it.
  if (core::Problems::GetCount() != 0) {
    app.Add("Problems", LoadProblemsPage);
  }
  app.Add("System", LoadSystemPage)
     .AddSection("Game")
     .Add("Rules And Randomizers", LoadPokemonPage)
     .AddSection("Reset")
     .Add("Reset Everything", ResetEverything)
     .WithConfirm()
     .WithDescription("Removes every file of Sango Studio on the SD card "
         "and takes every feature back to the game. The folder plugin stays.");
}
} // namespace ui
