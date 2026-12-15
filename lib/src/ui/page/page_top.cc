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
#include "core/problems.h"
#include "savedata/native/pokemon_team.h"
#include "savedata/native/savedata.h"
#include "ui/main_application.h"
#include "ui/page/pages.h"

namespace ui {
namespace {
const c8* kFrameRateNames[] = {"Default", "30 FPS", "60 FPS"};
} // namespace

// The first page: a circle of eight buttons, the first one on top, then
// clockwise. X opens the pinned entries from any page.
void LoadTopPage(MainApplication& app, void* args) {
  app.AsPie()
     .Add("Overworld", LoadOverworldPage)
     .WithDescription("Applications, field moves, location, weather, wild "
         "Pokemon, characters, camera and objects of the map.")
     .Add("Graphics", LoadGraphicsPage)
     .WithDescription("Lighting, outlines, color filters, layouts and the "
         "model loader.")
     .Add("Battle", LoadBattlePage)
     .WithDescription("Battle options, new battles, and the Pokemon of the "
         "current battle.")
     .Add("Database", LoadDatabasePage)
     .WithDescription("The tables of the game (species, moves, items, types) "
         "and the rules for the Pokemon.")
     .Add("Save", LoadSavePage)
     .WithDescription("The save file and the eight slots on the SD card.")
     .Add("Settings", LoadSettingsPage)
     .WithDescription("Speed, title screen, colors of the menu, log and "
         "system.")
     .Add("Cheats", LoadCheatsPage)
     .WithDescription("Noclip, Auto Surf, Swarm, Day Care and other fun "
         "features.")
     .Add("Sound", LoadSoundPage)
     .WithDescription("Plays the music, the sound effects and the cries.");
}

// The tables of the game and the rules for the Pokemon.
void LoadDatabasePage(MainApplication& app, void* args) {
  app.AsPie();
  LoadGameDataPage(app, args);
  app.AddSection("Pokemon")
     .Add("Rules And Randomizers", LoadPokemonPage)
     .WithDescription("Shiny Pokemon, randomizers and rules for the "
         "Pokemon.");
  if (PageExtensions::GetInstance().data_section != nullptr) {
    PageExtensions::GetInstance().data_section(app);
  }
}

void LoadSavePage(MainApplication& app, void* args) {
  app.AsPie()
     .Add("Save Data", LoadSaveDataPage)
     .WithDescription("The save file: money, badges, bag, team, boxes... "
         "Change it with care.")
     .Add("Save Slots", LoadSaveSlotsPage)
     .WithDescription("Eight slots on the SD card: save in a slot or load "
         "one.");
}

void StartWalk(void*) { MainApplication::GetInstance().StartWalking(); }
void OpenSearchPage(void*) { MainApplication::GetInstance().OpenSearch(); }

void LoadSettingsPage(MainApplication& app, void* args) {
  app.AddSection("Tools")
     .Add("Search", OpenSearchPage)
     .WithDescription("Finds a page or an entry by its name.")
     .Add("Walk Mode", StartWalk)
     .WithDescription("The game gets the buttons while the menu stays "
         "open. L + R go back to the menu.")
     .AddSection("Game")
     .Add("Game Speed", core::GameSpeed::GetInstance().game_speed)
     .WithBounds(1, 6)
     .WithDescription("1 is the normal speed. 2 to 6 make the game faster.")
     .Add("Frame Rate", core::GameSpeed::GetInstance().frame_rate)
     .WithArray(kFrameRateNames, SIZE(kFrameRateNames))
     .WithDescription("Game: the engine chooses (30 frames in the field). "
         "60 FPS is smoother, but some animations and scripts run too fast.")
     .Add("Title Screen", LoadTitleScreenPage)
     .WithDescription("The videos, the cry and the timing of the title "
         "screen, and the start of a new game.")
     .AddSection("Plugin")
     .Add("Plugin Theme", LoadThemePage)
     .WithDescription("The colors, the sounds and the button of the "
         "menu.")
     .Add("Log", LoadLogPage)
     .WithDescription("The last messages of the plugin.");
  // The page shows only when there is something to read in it.
  if (core::Problems::GetCount() != 0) {
    app.Add("Problems", LoadProblemsPage)
       .WithDescription("The problems that the plugin found: the ids, the "
           "lists that are full, the mistakes of the files.");
  }
  app.Add("System", LoadSystemPage)
     .WithDescription("The performance overlay and the clock of the "
         "game.");
}
} // namespace ui
