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
 * @file entrypoint.cc
 * @brief Pokémon Sango Kaizo: a complete ROM hack made with the library.
 *
 * Read this file to see how a product sets the features and the callbacks
 * of the library.
 */

#include "battle/patch/battle.h"
#include "battle/patch/setup.h"
#include "core/patch/archive.h"
#include "core/patch/process_patch.h"
#include "core/utils.h"
#include "kaizo/kaizo.h"
#include "kaizo/kaizo_painter.h"
#include "overworld/patch/overworld.h"
#include "overworld/patch/gift_pokemon.h"
#include "overworld/patch/static_randomizer.h"
#include "overworld/patch/trade.h"
#include "overworld/patch/wild_encounter.h"
#include "plugin.h"
#include "pokemon/patch/item_customizer.h"
#include "ui/patch/app_status.h"
#include "ui/patch/title_screen.h"
#include "core/address.h"
#include "battle/patch/trainer_model_extension.h"
#include "overworld/patch/field_move.h"
#include "overworld/patch/run_animation.h"
#include "pokemon/patch/mega_evolution.h"
#include "ui/patch/keyboard_patch.h"

namespace {
bool IsCaptureAllowed() { return !kaizo::CapturedEvent::Check(); }

void OnCaptured() { kaizo::CapturedEvent::Set(); }

u32 OnStreamFile(const u32* archive, u32 file_id) {
  if (core::Archive::IsArchive(archive, ArchiveId::kOverworldModel)) {
    return static_cast<u32>(kaizo::PatchOverworldModels(
        static_cast<ModelId>(file_id), true));
  }
  return file_id;
}

void OnReadFile(core::ArchiveInput* input) {
  if (core::Archive::IsArchive(input, ArchiveId::kOverworldModel)) {
    input->file_id = static_cast<u32>(kaizo::PatchOverworldModels(
        static_cast<ModelId>(input->file_id), false));
  }
  if (core::Archive::IsArchive(input, ArchiveId::kPlayerIcon)) {
    input->file_id = 72; // Steven
  }
}

void OnProcessLoad(uptr vtable) {
  kaizo::ShouldReplacePokemonModel(false);
  // An unknown vtable reads 0. Such a vtable never matches.
  if (vtable == 0) return;
  if (vtable == core::address::kIntroductionVtable ||
      vtable == core::address::kCinematicVtable) {
    kaizo::ShouldReplacePokemonModel(true);
  } else if (vtable == core::address::kTitleScreenVtable) {
    if (ui::TitleScreen::IsChanged()) {
      kaizo::ShouldReplacePokemonModel(true);
    }
  } else if (vtable == core::address::kSelectStarterVtable) {
    kaizo::PatchStarterView();
  }
}

void OnWildPokemon(MapId map_id, overworld::WildPokemon* pokemons,
                   u32 count) {
  const kaizo::EncounterEntry* entry = kaizo::GetEncounterEntry(map_id);
  if (entry == nullptr) return;
  for (u32 i = 0; i < count; i++) {
    pokemons[i].level = kaizo::GetEncounterLevel();
    pokemons[i].species = entry->species[core::Utils::GetRandomValue(entry->size)];
  }
}

void OnOverworldLoad() {
  kaizo::PatchOverworld();
  kaizo::PatchBag();
  kaizo::RestoreTeamAfterBattle();
}

void InstallCallbacks() {
  auto& battle = battle::Battle::GetInstance();
  battle.unlimited_mega_evolution = false;
  battle.is_capture_allowed = IsCaptureAllowed;
  battle.on_captured = OnCaptured;

  // PatchTrainerData() applies the teams of TrainerTeams itself.
  battle::Setup::GetInstance().apply_trainer_teams = false;
  battle::Setup::GetInstance().on_trainer_battle =
      kaizo::PatchTrainerData;

  overworld::GiftPokemon::GetInstance().randomize_species = true;
  overworld::StaticRandomizer::GetInstance().randomize_species = true;
  overworld::Trade::GetInstance().randomize_species = true;

  auto& archive = core::Archive::GetInstance();
  archive.on_stream_file = OnStreamFile;
  archive.on_read_file = OnReadFile;

  core::ProcessPatch::GetInstance().on_process_load = OnProcessLoad;

  auto& encounter = overworld::WildEncounter::GetInstance();
  encounter.on_encounter_table = kaizo::PatchEncounterTable;
  encounter.on_wild_pokemon = OnWildPokemon;

  overworld::Overworld::GetInstance().on_overworld_load = OnOverworldLoad;
  pokemon::ItemCustomizer::GetInstance().on_item_data = kaizo::PatchItemData;
  // The features that are off in the library and that Kaizo has.
  overworld::RunAnimation::GetInstance().enabled = true;
  battle::TrainerModelExtension::GetInstance().is_enabled = true;
  // The player of Kaizo has the model of Lysandre.
  battle::TrainerModelExtension::GetInstance().player_model =
      1 + static_cast<u8>(battle::TrainerModelId::kCount) +
      static_cast<u8>(battle::XyTrainerModelId::kLysandre);
  ui::KeyboardPatch::GetInstance().is_enabled = true;
  overworld::FieldMove::GetInstance().fly_anywhere = true;
  // Kaizo has the summary editor, with only the nature, the ability and the
  // form (the editor is off by default).
  ui::AppStatus::GetInstance().is_enabled = true;
  ui::AppStatus::GetInstance().is_restricted = true;
}

void EveryFrame() {
  plugin::UpdateFrame();
  kaizo::UpdateBattleMap();
  kaizo::UpdateOverworldWeather();
  plugin::DrawFrame();
}
} // namespace

void Initialize() {
  plugin::InitializeEngine();
  InstallCallbacks();
  kaizo::Initialize();

  plugin::OpenMenu(kaizo::Painter::GetInstance(), kaizo::LoadMenuPage);
  plugin::Start(EveryFrame);
}
