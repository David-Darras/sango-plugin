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
 * @file app_status.h
 * @brief A Pokémon editor in the summary screen of the game.
 */

#pragma once
#include "common.h"
#include "core/native/process_manager.h"
#include "core/patch/device_patch.h"
#include "pokemon/native/data_accessor.h"
#include "savedata/native/pokemon_param.h"
#include "system/native/controller.h"
#include "ui/native/app_layout_manager.h"

namespace ui {
class Pane;

/// Adds a Pokémon editor to the summary screen.
class AppStatus {
  MAKE_SINGLETON(AppStatus)
public:
  /// true: the summary screen has the editor (Y starts it). Off by default:
  /// the summary screen is then the one of the game.
  bool is_enabled = false;

  /// Called when the switch changes: the editor stops when it goes off.
  static void Apply(void*);

  /// true (the default): the legal editor. The player can change only the
  /// nature, the ability (from the abilities of the species), the form, the
  /// IVs, the EVs (with the limits of the game) and the contest values.
  /// false: the editor changes all the values.
  bool is_restricted = true;

  static void Initialize();

  static void PatchLoad();
  static void PatchUpdate();
  static void SetupGraphicsParamsHook(uptr self,
                                      savedata::PokemonParam* pokemon);
  static void SetupGraphicsMovesHook(uptr self,
                                     savedata::PokemonParam* pokemon,
                                     u8 move_index);
  static void SetupGraphicsContestHook(uptr self,
                                       savedata::PokemonParam* pokemon);
  static void SetupGraphicsInfosHook(uptr self,
                                     savedata::PokemonParam* pokemon);

  enum class Mode : u8 {
    kIdle,
    kNavigation,
    kEditing,
  };

  enum class PowerPage : u8 {
    kStat,
    kIv,
    kEv,
    kMax
  };

  enum class ItemPage : u8 {
    kHeldItem = 0,
    kBall = 1,
    kMax = 2,

    kNature = 0,
    kForm = 1,
  };

  enum class SubMenu : u8 {
    kParamsAndMoves,
    kContest,
    kOther,
    kMax
  };

  bool& is_game_input_disabled_ = core::DevicePatch::GetInstance().
      use_redirection;

  static uptr GetThis() {
    return (uptr)core::ProcessManager::GetInstance().
        GetCurrentProcess();
  }

  static u8 GetSlot() {
    return READ8(GetThis() + 124);
  }

  INLINE void Reset() {
    power_page_ = PowerPage::kStat;
    item_page_ = ItemPage::kHeldItem;
    sub_menu_ = SubMenu::kParamsAndMoves;
    ChangeMode(Mode::kIdle);
  }

  INLINE bool IsOn(const Pane* pane) const {
    return current_pane_ == pane;
  }

  Mode mode_;
  PowerPage power_page_;
  ItemPage item_page_;
  Pane* current_pane_;
  SubMenu sub_menu_;

  void Update(savedata::PokemonParam& pokemon, sys::Controller& controller);
  void MoveAcrossPanes(sys::Controller& controller);
  void ChangeMode(Mode mode);
  void Draw(Pane* panes[], u32 pane_count, pokemon::DataAccessor& accessor,
            AppLayoutManager& manager) const;
};

} // namespace ui
