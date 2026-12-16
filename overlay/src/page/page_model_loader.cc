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
 * @file page_model_loader.cc
 * @brief The menu page that loads 3D models in the overworld.
 */

#include "core/native/event_manager.h"
#include "core/native/process_manager.h"
#include "overworld/constant/model.h"
#include "overworld/native/map_manager.h"
#include "overworld/native/model_manager.h"
#include <cstring>

#include "pokemon/constant/form.h"
#include "pokemon/constant/species.h"
#include "pokemon/patch/model/following_model.h"
#include "pokemon/patch/model/following_pokemon.h"
#include "pokemon/patch/model/model_loader.h"
#include "renderer/native/h3d_shader_model.h"
#include "pokemon/native/core_data.h"
#include "pokemon/edit_pokemon.h"
#include "savedata/native/pokemon_team.h"
#include "script/native/engine.h"
#include "system/native/controller.h"
#include "ui/log.h"
#include "ui/main_application.h"
#include "ui/page/enum_names.h"
#include "ui/page/pages.h"
#include "overworld/address.h"

namespace {
struct Settings {
  ModelId model_id = GAME_CONSTANT(ModelId::kProfessorSycamore, ModelId::kStevenStone);
  SpeciesId species = SpeciesId::kSwalot;
  FormId form = FormId::kNormal;
  bool is_shiny = true;
  f32 scale = 1.0f;
};

Settings& GetSettings() {
  static Settings settings;
  return settings;
}



void SpawnOverworldModel(void*) {
  // A new model replaces the model that is there.
  pokemon::ModelLoader::Drop(&g_overworld_model);
  const ModelId model_id = GetSettings().model_id;
  if (pokemon::ModelLoader::LoadOverworldModel(&g_overworld_model, model_id,
                                               pokemon::FollowingModel::SpawnPosition())) {
    pokemon::FollowingModel::ApplyScale(g_overworld_model, GetSettings().scale);
    ui::Log::Print(u"model %d spawned", model_id);
  }
}

void SpawnPokemon(void*) {
  pokemon::ModelLoader::Drop(&g_pokemon_model);
  const Settings& settings = GetSettings();
  if (pokemon::ModelLoader::LoadPokemon(&g_pokemon_model, settings.species,
                                        settings.form, settings.is_shiny,
                                        pokemon::FollowingModel::SpawnPosition())) {
    pokemon::FollowingModel::ApplyScale(g_pokemon_model, GetSettings().scale);
    ui::Log::Print(u"species %d spawned", settings.species);
  }
}

void Spawn1stPokemon(void*) {
  FollowingPokemonSwitch() = true;
  if (!pokemon::FollowingModel::IsLoaded()) pokemon::FollowingModel::Spawn();
}

void ClearModels(void*) {
  FollowingPokemonSwitch() = false;
  pokemon::ModelLoader::DropAll();
}
} // namespace

namespace ui {
void LoadModelLoaderPage(MainApplication& app, void* args) {
  // The models go in the scene of the overworld.
  if (app.CheckProcess(overworld::address::kVtable)) return;
  Settings& settings = GetSettings();

  app.AddSection("Following Pokemon")
     .Add("Spawn 1st Pokemon", Spawn1stPokemon)
     .AddSection("Character")
     .Add("Spawn Model", SpawnOverworldModel)
     .Add("Model", settings.model_id)
     .WithArray(kModelNames, SIZE(kModelNames))
     .WithBounds(0, static_cast<u32>(ModelId::kLastCharacter))
     .AddSection("Pokemon")
     .Add("Spawn Pokemon", SpawnPokemon)
     .AddSpecies("Species", settings.species)
     .WithBounds(1, static_cast<u32>(SpeciesId::kCount) - 1)
     .Add("FormId", settings.form)
     .WithBounds(0, 30)
     .Add("Shiny", settings.is_shiny)
     .AddSection("Place")
     .Add("Clear Models", ClearModels)
     .Add("Scale", settings.scale)
     .WithFactor(0.1f)
     .Add("Distance", pokemon::FollowingModel::Distance())
     .WithFactor(1.0f);
}
} // namespace ui

