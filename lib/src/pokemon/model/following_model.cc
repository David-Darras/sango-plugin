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
 * @file following_model.cc
 * @brief The Pokémon that follows the player in the overworld (a model of the first Pokémon of the party).
 */

#include "pokemon/patch/model/following_model.h"

#include "core/native/event_manager.h"
#include "core/native/process_manager.h"
#include "overworld/native/map_manager.h"
#include "overworld/native/model_manager.h"
#include "pokemon/constant/form.h"
#include "pokemon/constant/species.h"
#include "pokemon/edit_pokemon.h"
#include "pokemon/native/core_data.h"
#include "pokemon/native/utils.h"
#include "pokemon/patch/model/following_pokemon.h"
#include "pokemon/patch/model/model_loader.h"
#include "savedata/native/pokemon_team.h"
#include "renderer/native/h3d_shader_model.h"
#include "script/native/engine.h"
#include "system/native/controller.h"

pokemon::LoadedModel g_my_1st_pokemon;
pokemon::LoadedModel g_overworld_model;
pokemon::LoadedModel g_pokemon_model;

namespace {
bool g_wants_follower = false; // The player asked for the Pokémon that follows.
u32 g_frame = 0;
u32 g_lead_key = 0; // The Pokémon of the model that is loaded.
u32 g_ready_frame = 0; // The Pokémon appears after this frame.
u32 g_last_map = 0xFFFFFFFF;
// The Pokémon waits some frames for the end of a loading.
constexpr u32 kReadyDelayFrames = 20;

} // namespace

namespace pokemon {
f32& FollowingModel::Distance() {
  static f32 distance = 0.0f;
  return distance;
}

Vec3 FollowingModel::SpawnPosition() {
  auto& player = overworld::ModelManager::GetInstance().GetPlayer();
  overworld::DrawModel* draw = player.GetDrawModelOrNull();
  Vec3 position = draw != nullptr ? draw->position : Vec3();
  position.x += FollowingModel::Distance();
  return position;
}

void FollowingModel::ApplyScale(const pokemon::LoadedModel& loaded, f32 scale) {
  if (loaded.model == nullptr || scale == 1.0f) return;
  loaded.model->SetScale(scale, scale, scale);
}

// Makes the model of the first Pokémon of the team. Returns true on success.
bool FollowingModel::Spawn() {
  auto& team = savedata::PokemonTeam::GetInstance();
  if (team.count == 0) return false;
  auto& pkm = *team.pokemons[0];

  // Read the Pokémon of the team without changing it: a decrypted copy.
  const pokemon::CoreData core = pokemon::ReadPokemon(*pkm.core);
  const SpeciesId species = core.species;
  const FormId form = core.form;
  const bool is_shiny = pokemon::Utils::IsShiny(core.id, core.shiny_id);
  if (species == SpeciesId::kNone || species >= SpeciesId::kCount) return false;
  // An egg has no model: the Pokémon does not follow.
  if (core.is_egg) return false;

  if (!pokemon::ModelLoader::LoadPokemon(&g_my_1st_pokemon, species, form,
                                         is_shiny, FollowingModel::SpawnPosition(),
                                         core.gender)) {
    return false;
  }
  g_lead_key = GetLeadKey();
  FollowingModel::ApplyScale(g_my_1st_pokemon, 0.25f);
  pokemon::FollowingPokemon::Reset();
  return true;
}

// The species, the form, the gender and the shiny state of the first Pokémon
// as one number. 0 means no Pokémon that can follow (none, or an egg).
u32 FollowingModel::GetLeadKey() {
  auto& team = savedata::PokemonTeam::GetInstance();
  if (team.count == 0) return 0;
  const pokemon::CoreData core = pokemon::ReadPokemon(*team.pokemons[0]->core);
  if (core.species == SpeciesId::kNone || core.species >= SpeciesId::kCount ||
      core.is_egg) {
    return 0;
  }
  const bool is_shiny = pokemon::Utils::IsShiny(core.id, core.shiny_id);
  return static_cast<u32>(core.species) | (static_cast<u32>(core.form) << 12) |
         (static_cast<u32>(core.gender) << 17) | (is_shiny ? 1u << 19 : 0u);
}

bool FollowingModel::IsLoaded() { return g_my_1st_pokemon.IsLoaded(); }
} // namespace pokemon

bool& FollowingPokemonSwitch() { return g_wants_follower; }

void ApplyFollowingPokemon(void*) {
  if (g_wants_follower) return;
  // The switch is off: the Pokémon leaves the scene. The menu of the plugin is
  // open over the overworld, so the scene is still there.
  if (g_my_1st_pokemon.IsLoaded()) pokemon::ModelLoader::Drop(&g_my_1st_pokemon);
  pokemon::FollowingPokemon::Reset();
}

void RemoveFollowingPokemonBeforeBattle() {
  // The scene is still there: the model leaves it as it should.
  if (g_my_1st_pokemon.IsLoaded()) pokemon::ModelLoader::Drop(&g_my_1st_pokemon);
  pokemon::FollowingPokemon::Reset();
  g_ready_frame = g_frame + kReadyDelayFrames;
}

// Writes a step of the state of the Pokémon one time, when the state changes.
void TraceState(u32 state) {
  static u32 last_state = 0xFFFF;
  if (state == last_state) return;
  last_state = state;
}

void UpdateFollowingPokemon() {
  g_frame++;

  // The game destroys the scene of the overworld in a battle, in a menu and
  // when it loads a map. A model that stays in a destroyed scene is a crash.
  if (!core::ProcessManager::IsOverworldActive()) {
    TraceState(1);
    pokemon::ModelLoader::Discard(&g_my_1st_pokemon);
    pokemon::ModelLoader::Discard(&g_pokemon_model);
    pokemon::ModelLoader::Discard(&g_overworld_model);
    // The game unloads the overworld for a menu: its heaps are not the same
    // after the return.
    pokemon::ModelLoader::ForgetGameMemory();
    pokemon::FollowingPokemon::Reset();
    g_ready_frame = g_frame + kReadyDelayFrames;
    g_last_map = 0xFFFFFFFF;
    return;
  }
  // The manager of the maps does not exist in the first frames.
  overworld::MapManager* maps_pointer = overworld::MapManager::GetInstanceOrNull();
  if (maps_pointer == nullptr) return;
  auto& maps = *maps_pointer;
  if (maps.GetNextMapId() != overworld::MapManager::kNoMap) {
    TraceState(3);
    // A new map starts to load: the scene is still there for some frames.
    pokemon::ModelLoader::Drop(&g_my_1st_pokemon);
    pokemon::ModelLoader::Drop(&g_pokemon_model);
    pokemon::ModelLoader::Drop(&g_overworld_model);
    pokemon::ModelLoader::ForgetGameMemory();
    pokemon::FollowingPokemon::Reset();
    g_ready_frame = g_frame + kReadyDelayFrames;
    return;
  }
  const u32 map = static_cast<u32>(maps.GetMap());
  if (map != g_last_map) {
    TraceState(4);
    g_last_map = map;
    pokemon::ModelLoader::ForgetGameMemory();
    pokemon::ModelLoader::Discard(&g_my_1st_pokemon);
    pokemon::ModelLoader::Discard(&g_pokemon_model);
    pokemon::ModelLoader::Discard(&g_overworld_model);
    pokemon::FollowingPokemon::Reset();
    g_ready_frame = g_frame + kReadyDelayFrames;
    return;
  }
  // A script or an event of the game runs (a talk, a cutscene, a door): the
  // Pokémon leaves the scene and comes back after it. A door is an event
  // without script: the game freezes if the model stays in the scene.
  auto* engine = script::Engine::GetInstance();
  const bool is_script_running =
      (engine != nullptr && engine->IsScriptRunning()) ||
      core::EventManager::GetInstance().GetGameEvent() != nullptr;
  if (is_script_running) {
    TraceState(5);
    pokemon::ModelLoader::Drop(&g_my_1st_pokemon);
    pokemon::FollowingPokemon::Reset();
    g_ready_frame = g_frame + kReadyDelayFrames;
    return;
  }
  // The first Pokémon changed (a new lead, a form change, an egg): the model
  // goes, and the right one comes. The code looks twice each second.
  if (g_my_1st_pokemon.IsLoaded() && g_frame % 30 == 0 &&
      pokemon::FollowingModel::GetLeadKey() != g_lead_key) {
    pokemon::ModelLoader::Drop(&g_my_1st_pokemon);
    pokemon::FollowingPokemon::Reset();
    g_ready_frame = g_frame + 10;
    return;
  }
  if (g_wants_follower && g_frame >= g_ready_frame &&
      !g_my_1st_pokemon.IsLoaded()) {
    if (!pokemon::FollowingModel::Spawn()) g_ready_frame = g_frame + 60;
  }
  if (!g_my_1st_pokemon.IsLoaded()) return;

  pokemon::FollowingPokemon::Update(&g_my_1st_pokemon);

  // L: an animation of the battles. R: an animation of Pokémon-Amie. The
  // Pokémon also cries.
  auto& controller = sys::Controller::GetInstance();
  if (controller.IsKeyPressed(Key::kL)) {
    pokemon::ModelLoader::Act(&g_my_1st_pokemon, false);
  } else if (controller.IsKeyPressed(Key::kR)) {
    pokemon::ModelLoader::Act(&g_my_1st_pokemon, true);
  }
}
