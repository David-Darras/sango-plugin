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

#include "overworld/patch/gift_pokemon.h"
#include <cstring>
#include "ui/log.h"
#include "overworld/patch/static_randomizer.h"
#include "overworld/patch/trade.h"
#include "pokemon/patch/shiny.h"
#include "pokemon/patch/item_customizer.h"
#include "ui/main_application.h"
#include "ui/page/pages.h"
#include "ui/patch/app_status.h"
#include "ui/patch/starter_choice.h"

namespace ui {
void LoadShinyPage(MainApplication& app, void* args) {
  static const c8* SHINY_RATES[] = {"Off", "1/1", "1/2", "1/4", "1/8", "1/16",
                                    "1/32", "1/64", "1/128", "1/256", "1/512",
                                    "1/1024", "1/2048", "1/4096", "1/8192",
                                    "1/16384", "1/32768", "1/65536", "1/131072",
                                    "1/262144", "1/524288", "1/1048576"};
  static_assert(
      SIZE(SHINY_RATES) == static_cast<u32>(pokemon::ShinyRate::kCount),
      "one label per ShinyRate");

  auto& shiny = pokemon::Shiny::GetInstance();

  app.Add("Shiny Rate", shiny.rate)
     .WithArray(SHINY_RATES, SIZE(SHINY_RATES))
     .WithBounds(0, SIZE(SHINY_RATES) - 1);
}

// The Pokemon of the player: the party and the boxes of the save file, then
// the tools that change them.
void LoadTeamPage(MainApplication& app, void* args) {
  app.AddSection("Party And Boxes")
     .Add("Team", LoadSaveDataTeamPage)
     .Add("PC Boxes", LoadSaveDataPokemonBoxPage)
     .Add("Battle Box", LoadSaveDataBattleBoxPage)
     .Add("Day Care", LoadSaveDataDayCarePage)
     .AddSection("Tools")
     .Add("Whole Team", LoadSaveDataWholeTeamPage)
     .WithDescription("The count, the heal, the HP and the changes of all "
                      "the team.");
  // One entry: it stays in the page, not in a folder.
  LoadShinyPage(app, nullptr);
}

// The rules of the game for the Pokemon, and the randomizers.
void LoadPokemonPage(MainApplication& app, void* args) {
  app
     .AddSection("Randomizers")
     .Add("Randomize Gift Pokemon",
          overworld::GiftPokemon::GetInstance().randomize_species)
     .Add("Randomize Static Encounters",
          overworld::StaticRandomizer::GetInstance().randomize_species)
     .Add("Randomize Trades",
          overworld::Trade::GetInstance().randomize_species)
     .Add("Show Real Starters",
          ui::StarterChoice::GetInstance().show_real_pokemon)
     .AddSection("Rules")
     .Add("No EV Limit", pokemon::ItemCustomizer::GetInstance().remove_limit)
     .Add("Summary Editor", AppStatus::GetInstance().is_enabled)
     .WithCallback(AppStatus::Apply)
     .WithDescription("On: the summary screen of the party has the Pokemon "
                      "editor ({Y} starts it). Off: the summary screen is the "
                      "one of the game.")
     .Add("Legal Summary Editor", AppStatus::GetInstance().is_restricted)
     .WithDescription("On: the summary editor changes only the nature, the "
                      "ability, the form, the IVs, the EVs and the contest "
                      "values. Off: it changes all the values.")
      ;

  // The entries of the product.
  if (PageExtensions::GetInstance().pokemon_page != nullptr) {
    PageExtensions::GetInstance().pokemon_page(app);
  }
}
} // namespace ui