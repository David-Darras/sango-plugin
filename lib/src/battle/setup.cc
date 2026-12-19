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
 * @file setup.cc
 * @brief Changes the battles before they start.
 *
 * The declarations are in battle/patch/setup.h.
 */

#include "pokemon/patch/model/following_model.h"
#include "battle/patch/setup.h"
#include "pokemon/edit_pokemon.h"
#include "pokemon/native/ability_slot.h"
#include "battle/patch/battle.h"
#include "battle/patch/trainer/trainer_team.h"
#include "studio/trainers.h"
#include "studio/status.h"
#include "core/hook.h"
#include "overworld/patch/wild/tall_grass.h"
#include "overworld/patch/wild/wild_spawns.h"
#include "ui/log.h"
#include "overworld/patch/map/placed_decorations.h"
#include "battle/native/config.h"
#include "savedata/native/pokemon_team.h"
#include "battle/address.h"
#include "randomizer/randomizer.h"

namespace battle {

namespace {
core::Hook<void(Config*, void*, void*, void*, Format, u32, void*)>
    setup_wild_hook;
core::Hook<void(Config*, void*, TrainerId, void*, Format, void*)>
    setup_trainer_hook;

/// Exchanges the team of the player and the team of the opponent (and the two
/// other teams of a Multi Battle).
void SwapTeams(Config& config) {
  for (u32 first = 0; first < 4; first += 2) {
    savedata::PokemonTeam* team = config.pokemon_teams[first];
    config.pokemon_teams[first] = config.pokemon_teams[first + 1];
    config.pokemon_teams[first + 1] = team;
  }
}
} // namespace

void Setup::Initialize() {
  setup_wild_hook.Install(address::kConfigSetupWild, SetupWildHook);

  setup_trainer_hook.Install(address::kConfigSetupTrainer, SetupTrainerHook);
}

void Setup::SetupTrainerHook(Config* config, void* game_manager,
                             TrainerId trainer_id, void* p1, Format format,
                             void* p2) {
  overworld::PlacedDecorations::RemoveModelsBeforeBattle();
#ifdef GAME_ORAS
  overworld::TallGrass::RemoveModelsBeforeBattle();
  overworld::WildSpawns::RemoveModelsBeforeBattle();
  RemoveFollowingPokemonBeforeBattle();
#endif
  StudioStatus::StartBattle();
  const TrainerId forced = GetInstance().trainer_id;
  if (forced != TrainerId::kNone) trainer_id = forced;
  setup_trainer_hook(config, game_manager, trainer_id, p1, format, p2);
  config->money_rate *= Battle::GetInstance().money_multiplier;
  auto& feat = GetInstance();
  // The teams of TrainerTeams replace the teams of the game, then the
  // functions of the product change the battle.
  if (feat.apply_trainer_teams) TrainerTeams::Apply(*config, trainer_id);
  // The randomizer changes the Pokémon of the game and of the teams.
  randomizer::Randomizer::PatchTrainerTeam(*config, trainer_id);
  // What Sango Studio adds to the team: the nature, the EVs, the start of the battle...
  const u16 modes = StudioTrainers::Apply(*config, trainer_id);
  feat.on_trainer_battle.Emit(*config, trainer_id);
  // The game modes of this trainer. The teams are exchanged last, after all
  // the changes of the team of the trainer.
  Battle::GetInstance().next_modes = modes;
  if ((modes & static_cast<u16>(TrainerMode::kSwapTeams)) != 0) {
    SwapTeams(*config);
  }
}

void Setup::SetupWildHook(Config* config,
                                 void* game_manager,
                                 void* opponent_team,
                                 void* p1, Format format,
                                 u32 effect_id,
                                 void* p2) {
  overworld::PlacedDecorations::RemoveModelsBeforeBattle();
#ifdef GAME_ORAS
  overworld::TallGrass::RemoveModelsBeforeBattle();
  overworld::WildSpawns::RemoveModelsBeforeBattle();
  RemoveFollowingPokemonBeforeBattle();
#endif
  StudioStatus::StartBattle();
  setup_wild_hook(config, game_manager, opponent_team, p1, format, effect_id,
                  p2);

  auto& ctx = GetInstance();
  Battle::GetInstance().next_modes = 0;

  if (ctx.inverse_teams) SwapTeams(*config);

  // A Pokémon of the overworld started this battle: the Pokémon of the battle
  // has its nature (it keeps it after the capture). The game calculates the
  // stats of the wild Pokémon itself, as for the other changes below.
  Nature overworld_nature;
  if (overworld::WildSpawns::TakeBattleNature(&overworld_nature)) {
    pokemon::EditPokemon wild(*config->GetOpponentTeam().pokemons[0], false);
    wild->nature = overworld_nature;
    ui::Log::Print(u"spawn: nature %u given", static_cast<u32>(overworld_nature));
  }

  if (ctx.is_enabled) {
    config->format = ctx.format;
    config->background = ctx.background;
    config->platform = ctx.platform;
    config->ground = ctx.ground;
    config->encounter_animation = ctx.encounter_animation;
    config->background_music = ctx.background_music;
    config->money_rate = ctx.money_rate;
    config->flags = ctx.flags;
    config->use_skybox = ctx.use_skybox;
    config->is_sky_battle = ctx.is_sky_battle;
    config->is_inverse_battle = ctx.is_inverse_battle;
    config->is_capture_forced = ctx.is_capture_forced;
    config->no_money = ctx.no_money;

    // The game calculates the stats of the wild Pokemon itself.
    pokemon::EditPokemon wild(*config->GetOpponentTeam().pokemons[0], false);
    wild->species = ctx.species;
    wild->form = ctx.form;
    pokemon::AdjustAbilityToSpecies(*wild);
  }
  config->money_rate *= Battle::GetInstance().money_multiplier;
  ctx.on_wild_battle.Emit(*config);
}

} // namespace battle
