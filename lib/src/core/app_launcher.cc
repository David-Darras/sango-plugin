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
 * @file app_launcher.cc
 * @brief Opens the applications of the game (PC box, Town Map, Move Reminder...) from the menu.
 *
 * The declarations are in core/patch/app_launcher.h.
 */

#include "core/patch/app_launcher.h"
#include "core/hook.h"
#include "core/native/box_app_input.h"
#include "core/native/game_manager.h"
#include "core/native/move_app_input.h"
#include "core/native/town_map_app_input.h"
#include "pokemon/edit_pokemon.h"
#include "savedata/native/bag_manager.h"
#include "savedata/native/battle_box.h"
#include "savedata/native/box_manager.h"
#include "savedata/native/item_manager.h"
#include "savedata/native/misc.h"
#include "savedata/native/pokemon_box.h"
#include "savedata/native/pokemon_team.h"
#include "savedata/native/trainer_status.h"
#include "ui/menu_state.h"
#include "core/address.h"
#include "overworld/address.h"
#include "system/address.h"

namespace core {

namespace {
core::Hook<void(uptr, GameManager*)> call_app_hook;
core::Hook<bool(uptr, u32)> check_app_request_hook;
} // namespace

namespace {
/// The data of an app request, as the CallApp hook receives it.
constexpr uptr kOffsetAppId = 28;
constexpr uptr kOffsetInput = 0x20;
constexpr uptr kOffsetCallback = 0x2C;
constexpr uptr kOffsetTownMapCallback = 0x30;
constexpr uptr kOffsetMenuRequestFlags = GAME_CONSTANT(0xA4, 0xB0);
constexpr u32 kRequestPokemonList = 5;
/// The move that the move tutor teaches when the menu opens it.
constexpr MoveId kTutorMove = MoveId::kAquaJet;

// The Pokemon at a place of the team. An empty place gives the first Pokemon.
savedata::PokemonParam* GetTeamPokemon(u32 slot) {
  auto& team = savedata::PokemonTeam::GetInstance();
  if (slot >= savedata::PokemonTeam::kMaxSlots || team.pokemons[slot] == nullptr) {
    slot = 0;
  }
  return team.pokemons[slot];
}
} // namespace

void AppLauncher::Initialize() {
  // Reserve 0x100 bytes for the app hook.
  ARM_MOV(address::kOverworldMenuAppAllocSize, 1, 0x100);
  ARM_MOV(address::kTopMenuAppAllocSize, 1, 0x100);
  call_app_hook.Install(sys::address::kCallApp, CallAppHook);
  check_app_request_hook.Install(sys::address::kCheckAppRequest,
                                 CheckAppRequestHook,
                                 overworld::address::kVtable);
}

void AppLauncher::TriggerApp(AppId id, u32 slot) {
  app_id = id;
  team_slot = slot;
  open_app = true;
  ui::MenuState::ForceClose();
}

void AppLauncher::DoFly() {
  GetInstance().TriggerApp(AppId::kTownMap);
}

bool AppLauncher::CheckAppRequestHook(uptr menu, u32 id) {
  auto& ctx = GetInstance();
  if (ctx.open_app) {
    WRITE32(menu + 4 * (kRequestPokemonList >> 5) + kOffsetMenuRequestFlags,
            1 << (kRequestPokemonList % 32));
  }
  return check_app_request_hook(menu, id);
}

void AppLauncher::MoveDeleterCallback(uptr* data, GameManager* manager) {
  auto* input = (MoveAppInput*)data[1];
  if (input->delete_move) {
    pokemon::EditPokemon edit(*input->pokemon, false);
    edit->moves[input->move_index] = MoveId::kNone;
  }
}

void AppLauncher::MoveTutorCallback(uptr* data, GameManager* manager) {
  auto* input = (MoveAppInput*)data[1];
  pokemon::EditPokemon edit(*input->pokemon, false);
  edit->moves[input->move_index] = input->move_id;
}

#ifdef GAME_XY
void AppLauncher::TownMapCallback(uptr* data, GameManager* manager) {
  auto* input = (TownMapAppInput*)data[1];
  if (input->result != TownMapAppInput::kResultFly) return;
  struct {
    u8 end_mode;
    u8 pokemon_index;
    u16 zone_id;
    u16 move_id;
  } result = {3, 0, static_cast<u16>(input->map_id), static_cast<u16>(MoveId::kFly)};
  uptr work[5] = {data[0], (uptr)&result, data[2], data[3], data[4]};
  core::GameFunction<void(uptr*, void*)>::Call(
      address::kTownMapCallback, work, manager);
}
#else
void AppLauncher::TownMapCallback(uptr* data, GameManager* manager) {
  auto* input = (TownMapAppInput*)data[1];
  // The player chose a place: the first Pokemon of the team flies. When the
  // player closes the map (B), the result stays as it is and the game does
  // what it does after a normal close.
  if (input->result == TownMapAppInput::kResultFly) input->pokemon_index = 0;
  core::GameFunction<void(uptr*, void*)>::Call(
      address::kTownMapCallback, data, manager);
}
#endif

void AppLauncher::CallAppHook(uptr self, GameManager* manager) {
  auto& ctx = GetInstance();

  u8 choice = READ8(self + kOffsetAppId);
  if (choice != 0 || !ctx.open_app) {
    call_app_hook(self, manager);
    return;
  }

  WRITE8(self + kOffsetAppId, static_cast<u8>(ctx.app_id));
  switch (ctx.app_id) {
    case AppId::kMoveTutor: {
      auto* input = (MoveAppInput*)READ32(self + kOffsetInput);
      input->pokemon = GetTeamPokemon(ctx.team_slot);
      input->move_id = kTutorMove;
      WRITE32(self + kOffsetCallback, (uptr)MoveTutorCallback);
      break;
    }
    case AppId::kMoveDeleter: {
      auto* input = (MoveAppInput*)READ32(self + kOffsetInput);
      input->pokemon = GetTeamPokemon(ctx.team_slot);
      WRITE32(self + kOffsetCallback, (uptr)MoveDeleterCallback);
      break;
    }
    case AppId::kMoveReminder: {
      auto* input = (MoveAppInput*)READ32(self + kOffsetInput);
      input->pokemon = GetTeamPokemon(ctx.team_slot);
      break;
    }
    case AppId::kBox: {
      auto* input = (BoxAppInput*)READ32(self + kOffsetInput);
      input->box_manager = &savedata::BoxManager::GetInstance();
      input->pokemon_box = &savedata::PokemonBox::GetInstance();
      input->battle_box = &savedata::BattleBox::GetInstance();
      input->team = &savedata::PokemonTeam::GetInstance();
      input->trainer_status = &savedata::TrainerStatus::GetInstance();
      input->item_manager = &savedata::ItemManager::GetInstance();
      input->bag_manager = &savedata::BagManager::GetInstance();
      static u32 bag_data[50];
      input->bag_data = &bag_data;
      input->misc = &savedata::Misc::GetInstance();
      input->mode = 0;
      break;
    }
    case AppId::kTownMap: {
      auto* input = (TownMapAppInput*)READ32(self + kOffsetInput);
#ifdef GAME_XY
      input->start_mode = TownMapAppInput::kStartModeFly;
#else
      input->is_fly_mode = true;
#endif
      WRITE32(self + kOffsetTownMapCallback, (uptr)TownMapCallback);
      break;
    }
  }

  ctx.open_app = false;

  call_app_hook(self, manager);
}

} // namespace core
