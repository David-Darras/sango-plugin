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
 * @file plugin.cc
 * @brief Starts the plugin: installs the features, opens the menu, runs each frame. See plugin.h.
 */

#include "pokemon/patch/model/following_model.h"
#include "plugin.h"

#include "boot/boot.h"
#include "battle/patch/battle.h"
#include "battle/patch/extension/game_extension.h"
#include "battle/patch/extension/item_extension.h"
#include "battle/patch/setup.h"
#include "battle/patch/choreography/shiny_entry.h"
#include "battle/patch/trainer/xy_background.h"
#include "battle/patch/trainer/trainer_model_extension.h"
#include "battle/patch/extension/type_helper.h"
#include "ui/flag_watcher.h"
#include "ui/script_log.h"
#include "ui/tile_info.h"
#include "ui/performance_overlay.h"
#include "ui/screenshot_mode.h"
#include "ui/splash.h"
#include "core/event.h"
#include "core/debug/crash_report.h"
#include "core/debug/frame_trace.h"
#include "core/hook.h"
#include "core/debug/problems.h"
#include "core/patch/app_launcher.h"
#include "core/patch/files/archive.h"
#include "core/patch/device_patch.h"
#include "core/patch/event_patch.h"
#include "core/patch/game_speed.h"
#include "studio/map.h"
#include "studio/events.h"
#include "overworld/patch/map/trigger_editor.h"
#include "core/patch/process_patch.h"
#include "studio/files.h"
#include "studio/save.h"
#include "net/network.h"
#include "net/remote_avatars.h"
#include "pokemon/patch/model/smooth_icons.h"
#include "core/patch/audio/mixer.h"
#include "core/patch/files/save_slots.h"
#include "core/patch/audio/music_lock.h"
#include "overworld/patch/player/auto_surf.h"
#include "overworld/patch/player/fishing_help.h"
#include "overworld/patch/wild/fixed_pokemon.h"
#include "overworld/patch/files/berry_tree_files.h"
#include "overworld/patch/files/hidden_item_files.h"
#include "overworld/patch/files/training_bag_files.h"
#include "pokemon/patch/machine_moves.h"
#include "overworld/patch/player/camera.h"
#include "overworld/patch/overworld.h"
#include "overworld/patch/player/field_move.h"
#include "overworld/patch/wild/gift_pokemon.h"
#include "overworld/patch/map/map_character.h"
#include "overworld/patch/map/map_data_loader.h"
#include "overworld/patch/map/map_graft.h"
#include "overworld/patch/map/map_tile.h"
#include "overworld/patch/wild/tall_grass.h"
#include "overworld/patch/wild/wild_spawns.h"
#include "overworld/patch/player/healer_follower.h"
#include "overworld/patch/player/game_apps.h"
#include "overworld/patch/player/player_show.h"
#include "overworld/patch/map/placed_decorations.h"
#include "overworld/patch/wild/whos_that_pokemon.h"
#include "core/native/process_manager.h"
#include "overworld/patch/player/player_cheats.h"
#include "pokemon/patch/model/model_loader.h"
#include "overworld/patch/player/pokemon_flight.h"
#include "overworld/patch/player/run_animation.h"
#include "overworld/patch/wild/static_randomizer.h"
#include "overworld/patch/map/tile_editor.h"
#include "overworld/patch/wild/trade.h"
#include "overworld/patch/weather/weather_override.h"
#include "overworld/patch/weather/weather_states.h"
#include "core/patch/time_override.h"
#include "studio/features.h"
#include "overworld/patch/wild/wild_encounter.h"
#include "pokemon/patch/custom_shop.h"
#include "pokemon/patch/evolution.h"
#include "pokemon/patch/item_customizer.h"
#include "pokemon/patch/mega_evolution.h"
#include "pokemon/patch/pack_forms.h"
#include "pokemon/patch/species_table.h"
#include "randomizer/randomizer.h"
#include "pokemon/patch/model/model_replacement.h"
#include "pokemon/patch/shiny.h"
#include "studio/formulas.h"
#include "renderer/patch/lighting.h"
#include "renderer/patch/model_filter.h"
#include "renderer/patch/model_viewer.h"
#include "renderer/patch/skeleton_editor.h"
#include "renderer/patch/type_icon.h"
#include "renderer/patch/texture_editor.h"
#include "renderer/patch/layout_editor.h"
#include "script/patch/native_script.h"
#include "system/native/controller.h"
#include "system/native/file.h"
#include "system/native/graphics.h"
#include "ui/application_manager.h"
#include "ui/application.h"
#include "core/cheat_code_manager.h"
#include "ui/patch/app_status.h"
#include "ui/patch/keyboard_patch.h"
#include "overworld/patch/map/world_overlay.h"
#include "ui/patch/new_game.h"
#include "ui/patch/party_select.h"
#include "ui/patch/title_screen.h"
#include "system/address.h"

sys::String sys::String::s_tmp;
c16 sys::String::s_buffer[128];

namespace plugin {
namespace {
core::Hook<void()> entrypoint_hook;
// The functions of AddFrameListener().
core::Event<void()> frame_listeners;
} // namespace

void InitializeEngine() {
  sys::File::MountSdmc();

  core::GameSpeed::Initialize();
  overworld::TriggerEditor::Initialize();
  renderer::Lighting::Initialize();
  renderer::ModelViewer::Initialize();
  renderer::TextureEditor::Initialize();
  renderer::SkeletonEditor::Initialize();
  renderer::TypeIcon::Initialize();
  renderer::LayoutEditor::Initialize();
  overworld::MapTile::Initialize();
  overworld::Camera::Initialize();
  overworld::FieldMove::Initialize();
#ifdef GAME_ORAS
  pokemon::ItemCustomizer::Initialize();
#endif
  overworld::Overworld::Initialize();
  overworld::MapDataLoader::Initialize();
  overworld::WildEncounter::Initialize();
  core::Archive::Initialize();
  script::NativeScript::Initialize();
  script::StudioEvents::Initialize();
  overworld::AutoSurf::Initialize();
  overworld::PlacedDecorations::Initialize();
#ifdef GAME_ORAS
  overworld::WhosThatPokemon::Initialize();
  overworld::HealerFollower::Initialize();
  overworld::PlayerShow::Initialize();
  overworld::GameApps::Initialize();
#endif
  battle::Setup::Initialize();
  renderer::ModelFilter::Initialize();
  battle::Battle::Initialize();
  core::MusicLock::Initialize();
  core::Mixer::Initialize();
  core::SaveSlots::Initialize();
  battle::ShinyEntry::Initialize();
  overworld::PlayerCheats::Initialize();
  core::ProcessPatch::Initialize();
  core::EventPatch::Initialize();
  ui::KeyboardPatch::Initialize();
  core::AppLauncher::Initialize();
  ui::AppStatus::Initialize();
  pokemon::Shiny::Initialize();
  pokemon::StudioFormulas::Initialize();
  battle::GameExtension::Initialize();
  battle::TrainerModelExtension::Initialize();
  battle::ItemExtension::Initialize();
  pokemon::MegaEvolution::Initialize();
  pokemon::PackForms::Initialize();
  pokemon::SpeciesTable::Initialize();
  randomizer::Randomizer::Initialize();
  pokemon::Evolution::Initialize();
  overworld::GiftPokemon::Initialize();
  overworld::StaticRandomizer::Initialize();
  overworld::Trade::Initialize();
  overworld::MapCharacter::Initialize();
#ifndef GAME_XY
  overworld::MapGraft::Initialize();
  overworld::TileEditor::Initialize();
  overworld::WorldOverlay::Initialize();
  pokemon::CustomShop::Initialize();
  overworld::RunAnimation::Initialize();
#endif
  overworld::WeatherOverride::Initialize();
  core::TimeOverride::Initialize();
  ui::NewGame::Initialize();
  pokemon::ModelReplacement::Initialize();
  ui::TitleScreen::Initialize();
  ui::PartySelect::Initialize();
  // The hooks of HOOK(), in the library and in the product.
  core::HookBase::InstallAll();
  // The files of Sango Studio, and the other players.
  core::StudioFiles::Load();
  core::StudioSave::Load();
  pokemon::SmoothIcons::Load();
#ifdef GAME_ORAS
  net::RemoteAvatars::Initialize();
#endif
}

void OpenApplication(ui::Application& application) {
  ui::ApplicationManager::GetInstance().Push(application);
}

void Start(void (*every_frame)()) {
  // The settings of the product are complete: check them.
  core::Problems::CheckHack();
  // The features that Sango Studio turns on or off, over the ones of the
  // product.
  core::StudioFeatures::Apply();
  // The patches of the start of the game, before the game runs.
  ui::TitleScreen::ApplySkipScreen();
  // The game was waiting for the plugin: it can run now.
  boot::ReleaseGame();
  entrypoint_hook.Install(sys::address::kEntrypoint, every_frame);
}

bool AddFrameListener(void (*listener)()) {
  return frame_listeners.Subscribe(listener);
}

void UpdateFrame() {
  // The network starts only when the user turns on the other players.
  if (net::RemoteAvatars::GetInstance().is_enabled) net::Network::Update();
  auto& controller = sys::Controller::GetInstance();
  auto* application = ui::ApplicationManager::GetInstance().GetCurrentApplication();

  // The layouts of the last frame, and the name of the screen, before the menu.
  renderer::LayoutEditor::Update();
  renderer::TextureEditor::Update();
  application->Update(controller);
  ui::ScreenshotMode::Update();
  core::CheatCodeManager::GetInstance().Update();
  core::Mixer::Update();
  renderer::ModelFilter::Update();

  // The features of AddFrameListener(), before the characters that they add.
  frame_listeners.Emit();
  overworld::MapCharacter::Update();
  battle::Battle::UpdateZone();
  overworld::PlacedDecorations::Update();
#ifdef GAME_ORAS
  overworld::TallGrass::Update();
  overworld::WildSpawns::Update();
  battle::XyBackground::Update();
  battle::ItemExtension::Update();
  overworld::HealerFollower::Update();
  UpdateFollowingPokemon();
  overworld::PokemonFlight::Update();
  // The animations of the models of the Pokémon (the follower, the flight).
  if (core::ProcessManager::IsOverworldActive()) {
    pokemon::ModelLoader::UpdateMotions();
  }
#endif
#ifndef GAME_XY
  overworld::MapGraft::Update();
  overworld::TileEditor::Update();
#endif
#ifdef GAME_ORAS
  net::RemoteAvatars::Update();
#endif
}

void DrawFrame() {
  auto& graphics = sys::Graphics::GetInstance();
  // Count the texts of the new frame: see sys::Graphics::kTextLimit.
  sys::Graphics::StartFrame();
  // Some parts of the game do not use the command list of the 2D drawings:
  // nothing draws there (the menu closes, see the menu of the overlay).
  if (!sys::Graphics::CanDraw()) return;
  auto* application = ui::ApplicationManager::GetInstance().GetCurrentApplication();

  void* top_buffer = graphics.GetFramebuffer(Screen::kTop);
  if (graphics.BindFramebuffer(top_buffer)) {
    sys::Graphics::EnableScissor(0, 0, 400, 240);
    sys::Graphics::BeginRender(top_buffer);
    if (!ui::ScreenshotMode::AreOverlaysHidden()) {
      overworld::WorldOverlay::DrawTop();
      application->DrawTop(graphics);
      ui::KeyboardPatch::DrawTop();
      battle::TypeHelper::DrawTop();
      ui::PerformanceOverlay::DrawTop();
      ui::FlagWatcher::DrawTop();
      ui::ScriptLog::DrawTop();
      ui::TileInfo::DrawTop();
      ui::TileInfo::DrawNoclip();
      core::StudioFiles::DrawTop();
      ui::Splash::DrawTop();
    }
    core::FrameTrace::OnScreenDrawn(true);
    sys::Graphics::DisableScissor();
  }

  void* bottom_buffer = graphics.GetFramebuffer(Screen::kBottom);
  if (graphics.BindFramebuffer(bottom_buffer)) {
    sys::Graphics::EnableScissor(0, 0, 320, 240);
    sys::Graphics::BeginRender(bottom_buffer);
    application->DrawBottom(graphics);
    core::Problems::DrawBottom();
    core::FrameTrace::OnScreenDrawn(false);
    sys::Graphics::DisableScissor();
  }
  core::FrameTrace::EndFrame();
  core::CrashReport::Update();
  overworld::FishingHelp::Update();
  overworld::WeatherStates::Update();
  pokemon::MachineMoves::Update();
  overworld::HiddenItemFiles::Update();
  overworld::BerryTreeFiles::Update();
  overworld::TrainingBagFiles::Update();
  core::StudioFeatures::Update();
}
} // namespace plugin
