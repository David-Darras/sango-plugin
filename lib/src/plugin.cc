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

#include "pokemon/patch/following_model.h"
#include "plugin.h"

#include "boot/boot.h"
#include "battle/patch/battle.h"
#include "battle/patch/game_extension.h"
#include "battle/patch/item_extension.h"
#include "battle/patch/setup.h"
#include "battle/patch/shiny_entry.h"
#include "battle/patch/xy_background.h"
#include "battle/patch/trainer_model_extension.h"
#include "battle/patch/type_helper.h"
#include "ui/flag_watcher.h"
#include "ui/script_log.h"
#include "ui/tile_info.h"
#include "ui/performance_overlay.h"
#include "ui/screenshot_mode.h"
#include "ui/splash.h"
#include "core/event.h"
#include "core/crash_report.h"
#include "core/frame_trace.h"
#include "core/hook.h"
#include "core/problems.h"
#include "core/patch/app_launcher.h"
#include "core/patch/archive.h"
#include "core/patch/device_patch.h"
#include "core/patch/event_patch.h"
#include "core/patch/game_speed.h"
#include "overworld/patch/studio_map.h"
#include "script/patch/studio_events.h"
#include "overworld/patch/trigger_editor.h"
#include "core/patch/process_patch.h"
#include "core/patch/studio_files.h"
#include "core/patch/studio_save.h"
#include "net/network.h"
#include "net/remote_avatars.h"
#include "pokemon/patch/smooth_icons.h"
#include "core/patch/mixer.h"
#include "core/patch/save_slots.h"
#include "core/patch/music_lock.h"
#include "overworld/patch/auto_surf.h"
#include "overworld/patch/fishing_help.h"
#include "overworld/patch/fixed_pokemon.h"
#include "overworld/patch/berry_tree_files.h"
#include "overworld/patch/hidden_item_files.h"
#include "overworld/patch/training_bag_files.h"
#include "pokemon/patch/machine_moves.h"
#include "overworld/patch/camera.h"
#include "overworld/patch/overworld.h"
#include "overworld/patch/field_move.h"
#include "overworld/patch/gift_pokemon.h"
#include "overworld/patch/map_character.h"
#include "overworld/patch/map_data_loader.h"
#include "overworld/patch/map_graft.h"
#include "overworld/patch/map_tile.h"
#include "overworld/patch/tall_grass.h"
#include "overworld/patch/healer_follower.h"
#include "overworld/patch/placed_decorations.h"
#include "overworld/patch/whos_that_pokemon.h"
#include "core/native/process_manager.h"
#include "overworld/patch/player_cheats.h"
#include "pokemon/patch/model_loader.h"
#include "overworld/patch/pokemon_flight.h"
#include "overworld/patch/run_animation.h"
#include "overworld/patch/static_randomizer.h"
#include "overworld/patch/tile_editor.h"
#include "overworld/patch/trade.h"
#include "overworld/patch/weather_override.h"
#include "overworld/patch/weather_states.h"
#include "core/patch/time_override.h"
#include "core/patch/studio_features.h"
#include "overworld/patch/wild_encounter.h"
#include "pokemon/patch/custom_shop.h"
#include "pokemon/patch/evolution.h"
#include "pokemon/patch/item_customizer.h"
#include "pokemon/patch/mega_evolution.h"
#include "pokemon/patch/pack_forms.h"
#include "pokemon/patch/species_table.h"
#include "randomizer/randomizer.h"
#include "pokemon/patch/model_replacement.h"
#include "pokemon/patch/shiny.h"
#include "pokemon/patch/studio_formulas.h"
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
#include "ui/main_application.h"
#include "ui/patch/app_status.h"
#include "ui/patch/keyboard_patch.h"
#include "overworld/patch/world_overlay.h"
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

void OpenMenu(ui::Painter& painter, PageLoader root_page) {
  auto& main_app = ui::MainApplication::GetInstance();
  main_app.SetPainter(painter);
  main_app.Open(root_page);
  ui::ApplicationManager::GetInstance().Push(ui::MainApplication::GetInstance());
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
  // nothing draws there (the menu closes, see ui::MainApplication).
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
