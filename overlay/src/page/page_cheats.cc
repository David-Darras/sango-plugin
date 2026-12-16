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
 * @file page_cheats.cc
 * @brief The menu page Play: the helpers of the player. What the player uses
 *        most is at the top. The rest is in folders.
 */

#include "pokemon/patch/model/following_model.h"
#include "overworld/patch/player/auto_surf.h"
#include "overworld/patch/player/fishing_help.h"
#include "overworld/patch/files/day_care.h"
#include "overworld/patch/player/field_move.h"
#include "overworld/patch/player/healer_follower.h"
#include "overworld/patch/player/player_cheats.h"
#include "overworld/patch/player/pokemon_flight.h"
#include "overworld/patch/player/run_animation.h"
#include "overworld/patch/wild/tall_grass.h"
#include "core/patch/game_speed.h"
#include "core/patch/script_skips.h"
#include "overworld/patch/wild/wild_encounter.h"
#include "ui/main_application.h"
#include "ui/page/enum_names.h"
#include "ui/page/pages.h"

namespace ui {
#ifdef GAME_ORAS
static const c8* kStepFrames[] = {"1", "2", "3", "4", "5",
                                  "6", "7", "8", "12"};
#endif


static const c8* kEncounterModeNames[] = {"Normal", "Never", "Always"};

// The folder of the movement of the player.
static void LoadMovementPage(MainApplication& app, void* args) {
  auto& swarm = overworld::PlayerCheats::GetInstance();
  (void)swarm;
  app
#ifdef GAME_ORAS
     .Add("No Collision", swarm.no_collision)
     .Add("Walk Frames Per Tile", swarm.walk_frames)
     .WithArray(kStepFrames, SIZE(kStepFrames))
     .Add("Run Frames Per Tile", swarm.run_frames)
     .WithArray(kStepFrames, SIZE(kStepFrames))
#endif
     .Add("Auto Surf", overworld::AutoSurf::GetInstance().is_enabled)
     .WithDescription("Surf starts when you walk into water.")
     .Add("Run Animation", overworld::RunAnimation::GetInstance().enabled)
     .WithDescription("Walk animation, faster, for a model with no run "
                      "animation (else T-pose).");
}

#ifdef GAME_ORAS
// The folder of the fishing and of the grass.
static void LoadFishingGrassPage(MainApplication& app, void* args) {
  app.Add("Fishing: Instant Bite",
          overworld::FishingHelp::GetInstance().instant_bite)
     .Add("Fishing: Fish Never Escapes",
          overworld::FishingHelp::GetInstance().never_escapes)
     .Add("Tall Grass Everywhere",
          overworld::TallGrass::GetInstance().everywhere)
     .WithDescription("Plain grass on the free tiles around you (3 "
                      "tiles). Battles use the grass table of the zone.");
}
#endif

#ifdef GAME_ORAS
// The switch of the Pokemon that follows: it turns the flight and the ride off.
static void ApplyFollower(void* arg) {
  if (FollowingPokemonSwitch()) {
    auto& flight = overworld::PokemonFlight::GetInstance();
    flight.is_enabled = false;
    flight.is_ride_enabled = false;
    overworld::PokemonFlight::Apply(nullptr);
  }
  ApplyFollowingPokemon(arg);
}
#endif

// The folder of the characters and the Pokemon that follow the player.
static void LoadFollowersPage(MainApplication& app, void* args) {
  auto& swarm = overworld::PlayerCheats::GetInstance();
  app.Add("Swarm Mod", CheatCodeId::kSwarmMod)
     .Add("Swarm Radius", swarm.radius)
     .Add("Swarm Rotation Speed", swarm.theta_speed)
#ifdef GAME_ORAS
     .Add("Healer Follower", overworld::HealerFollower::GetInstance().is_enabled)
     .WithDescription("A character follows you and heals the team.")
     .Add("Healer Character", overworld::HealerFollower::GetInstance().model)
     .WithArray(kModelNames, SIZE(kModelNames))
     .Add("Following Pokemon", FollowingPokemonSwitch())
#ifdef GAME_ORAS
     .WithCallback(ApplyFollower)
#endif
     .WithDescription("Your first Pokemon walks behind you. Off when "
                      "Flight or Ride is on.")
#endif
      ;
}

#ifdef GAME_ORAS
// The folder of the flight on a Pokemon.
static void LoadFlightPage(MainApplication& app, void* args) {
  app.Add("Fly On A Pokemon", overworld::PokemonFlight::GetInstance().is_enabled)
     .WithCallback(overworld::PokemonFlight::ApplyFlight)
     .WithDescription("L + R: take off or land. R up, L down.")
     .AddSpecies("Flying Pokemon",
                 overworld::PokemonFlight::GetInstance().species)
     .WithBounds(1, static_cast<u32>(SpeciesId::kCount) - 1)
     .Add("Flight Pokemon Size", overworld::PokemonFlight::GetInstance().scale)
     .WithFactor(0.1f)
     .Add("Flight Speed", overworld::PokemonFlight::GetInstance().speed)
     .WithFactor(0.25f)
     .Add("Climb Speed", overworld::PokemonFlight::GetInstance().climb_speed)
     .WithFactor(0.5f);
}

// The folder of the ride on a Pokemon.
static void LoadRidePage(MainApplication& app, void* args) {
  app.Add("Ride A Pokemon", overworld::PokemonFlight::GetInstance().is_ride_enabled)
     .WithCallback(overworld::PokemonFlight::ApplyRide)
     .WithDescription("L + R: get on or off.")
     .AddSpecies("Riding Pokemon",
                 overworld::PokemonFlight::GetInstance().ride_species)
     .WithBounds(1, static_cast<u32>(SpeciesId::kCount) - 1)
     .Add("Ride Pokemon Size", overworld::PokemonFlight::GetInstance().ride_scale)
     .WithFactor(0.05f)
     .Add("Ride Speed", overworld::PokemonFlight::GetInstance().ride_speed)
     .WithFactor(0.25f)
     .Add("Ride Height", overworld::PokemonFlight::GetInstance().ride_height)
     .WithFactor(2.0f)
     .Add("Ride Leg Spread", overworld::PokemonFlight::GetInstance().ride_spread)
     .WithFactor(0.1f)
     .Add("Ride Back", overworld::PokemonFlight::GetInstance().ride_back)
     .WithFactor(2.0f);
}
#endif

// The page Play. The favorites are the helpers that the player changes all
// the time: they are not in a folder.
void LoadPlayPage(MainApplication& app, void* args) {
  app.AddSection("Favorites")
     .Add("Game Speed", core::GameSpeed::GetInstance().game_speed)
     .WithBounds(1, 6)
     .WithDescription("1 is the normal speed.")
     .Add("Wild Encounters", overworld::WildEncounter::GetInstance().mode)
     .WithArray(kEncounterModeNames, SIZE(kEncounterModeNames))
     .WithDescription("Normal, never, or at each step.");
  LoadShinyPage(app, nullptr);
  app.Add("Instant Egg Hatch",
          overworld::DayCare::GetInstance().instant_egg_hatch)
     .WithCallback(overworld::DayCare::ApplyEggHatch)
     .Add("Noclip", CheatCodeId::kNoclip)
     .WithDescription("Fly through walls. D-pad moves, R up, L down, "
                      "L + R let go: back to the ground.")
     .Add("Skip Key Presses", core::ScriptSkips::GetInstance().no_key_press)
     .Add("Skip Cutscenes", core::ScriptSkips::GetInstance().no_cutscene)
     .AddSection("Folders")
     .Add("Movement", LoadMovementPage)
#ifdef GAME_ORAS
     .Add("Fishing And Grass", LoadFishingGrassPage)
#endif
     .Add("Followers", LoadFollowersPage)
#ifdef GAME_ORAS
     .Add("Flight", LoadFlightPage)
     .Add("Ride", LoadRidePage)
#endif
      ;
}
} // namespace ui
