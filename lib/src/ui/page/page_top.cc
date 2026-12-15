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
 * @brief The root page of the overlay.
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
namespace {
const c8* kFrameRateNames[] = {"Default", "30 FPS", "60 FPS"};
} // namespace

// The first page: a circle of eight buttons, the first one on top, then
// clockwise. X opens the pinned entries from any page.
void LoadTopPage(MainApplication& app, void* args) {
  app.AsPie()
     .Add("Overworld", LoadOverworldPage)
     .Add("Graphics", LoadGraphicsPage)
     .Add("Battle", LoadBattlePage)
     .Add("Database", LoadDatabasePage)
     .Add("Save", LoadSavePage)
     .Add("Settings", LoadSettingsPage)
     .Add("Cheats", LoadCheatsPage)
     .Add("Sound", LoadSoundPage);
}

// The tables of the game and the rules for the Pokemon.
void LoadDatabasePage(MainApplication& app, void* args) {
  app.AsPie();
  LoadGameDataPage(app, args);
  app.AddSection("Pokemon")
     .Add("Rules And Randomizers", LoadPokemonPage);
  if (PageExtensions::GetInstance().data_section != nullptr) {
    PageExtensions::GetInstance().data_section(app);
  }
}

// The speed of the game: the FPS on the screen, the frame rate and the speed.
void LoadFpsPage(MainApplication& app, void* args) {
  app.Add("Show FPS", PerformanceOverlay::GetInstance().is_enabled)
     .Add("Frame Rate", core::GameSpeed::GetInstance().frame_rate)
     .WithArray(kFrameRateNames, SIZE(kFrameRateNames))
     .WithDescription("Game: the engine chooses (30 frames in the field). "
         "60 FPS is smoother, but some animations and scripts run too fast.")
     .Add("Game Speed", core::GameSpeed::GetInstance().game_speed)
     .WithBounds(1, 6);
}

void ResetEverything(void*) {
  const s32 removed = core::StudioFeatures::ResetAll();
  if (removed < 0) {
    MainApplication::GetInstance().ShowToast("The SD card does not answer.");
  } else {
    MainApplication::GetInstance().ShowToast("Reset done. Restart the game.");
  }
}

void StartWalk(void*) { MainApplication::GetInstance().StartWalking(); }
void OpenSearchPage(void*) { MainApplication::GetInstance().OpenSearch(); }

void LoadSettingsPage(MainApplication& app, void* args) {
  app.AddSection("Tools")
     .Add("Search", OpenSearchPage)
     .Add("Walk Mode", StartWalk)
     .WithDescription("The game gets the buttons while the menu stays "
         "open. L + R go back to the menu.")
     .AddSection("Game")
     .Add("Title Screen", LoadTitleScreenPage)
     .AddSection("Plugin")
     .Add("Plugin Theme", LoadThemePage)
     .Add("Log", LoadLogPage);
  // The page shows only when there is something to read in it.
  if (core::Problems::GetCount() != 0) {
    app.Add("Problems", LoadProblemsPage);
  }
  app.Add("System", LoadSystemPage)
     .AddSection("Reset")
     .Add("Reset Everything", ResetEverything)
     .WithConfirm()
     .WithDescription("Removes every file of Sango Studio on the SD card "
         "and takes every feature back to the game. The folder plugin stays.");
}
} // namespace ui
