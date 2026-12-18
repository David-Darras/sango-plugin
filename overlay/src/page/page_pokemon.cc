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
 * @file page_pokemon.cc
 * @brief The menu pages of the Pokemon family.
 */

#include "overworld/patch/wild/gift_pokemon.h"
#include <cstring>
#include "ui/log.h"
#include "overworld/patch/wild/static_randomizer.h"
#include "overworld/patch/wild/trade.h"
#include "pokemon/patch/shiny.h"
#include "pokemon/patch/item_customizer.h"
#include "ui/main_application.h"
#include "ui/page/pages.h"
#include "ui/patch/app_status.h"
#include "ui/patch/starter_choice.h"

namespace ui {
void LoadShinyPage(MainApplication& app, void* args) {
  auto& shiny = pokemon::Shiny::GetInstance();

  app.Add("Change Shiny Chance", shiny.is_enabled)
     .WithDescription("Off: the chance of the game (1 out of 4096).")
     .Add("Shiny Chance (%)", shiny.percent)
     .WithFactor(0.001f)
     .WithBounds(0, 100)
     .WithDescription("100 is always shiny. 0.002 is 2 out of 100000.");
}

// The Pokemon of the player: the party and the boxes of the save file, then
// the tools that change them.
void LoadTeamPage(MainApplication& app, void* args) {
  app.AddSection("Party And Boxes")
     .Add("Party", LoadSaveDataTeamPage)
     .Add("PC Boxes", LoadSaveDataPokemonBoxPage)
     .Add("Battle Box", LoadSaveDataBattleBoxPage)
     .Add("Day Care", LoadSaveDataDayCarePage)
     .AddSection("Tools")
     .Add("Whole Party", LoadSaveDataWholeTeamPage)
     .WithDescription("The count, the heal, the HP and the changes of all "
                      "the team.")
     .AddSection("Other Places");
  AddSavePokemonExtras(app);
}

// The randomizers: gift Pokemon, static encounters, trades.
void LoadRandomizerPage(MainApplication& app, void* args) {
  app.Add("Randomize Gift Pokemon",
          overworld::GiftPokemon::GetInstance().randomize_species)
     .Add("Randomize Static Encounters",
          overworld::StaticRandomizer::GetInstance().randomize_species)
     .Add("Randomize Trades",
          overworld::Trade::GetInstance().randomize_species)
     .Add("Show Real Starters",
          ui::StarterChoice::GetInstance().show_real_pokemon);
}

// The rules of the game for the Pokemon.
void LoadRulesPage(MainApplication& app, void* args) {
  app.OnChange(AppStatus::Apply)
     .Add("No EV Limit", pokemon::ItemCustomizer::GetInstance().remove_limit)
     .Add("Summary Editor", AppStatus::GetInstance().is_enabled)
     .WithDescription("On: the summary screen of the party has the Pokemon "
                      "editor ({Y} starts it). Off: the summary screen is the "
                      "one of the game.")
     .Add("Legal Summary Editor", AppStatus::GetInstance().is_restricted)
     .WithDescription("On: the summary editor changes only the nature, the "
                      "ability, the form, the IVs, the EVs and the contest "
                      "values. Off: it changes all the values.");
}
} // namespace ui
