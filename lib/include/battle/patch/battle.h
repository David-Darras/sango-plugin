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
 * @file battle.h
 * @brief Changes the battles: animations, health bars, capture rules, Mega Evolutions.
 */

#pragma once

#include <type_traits>

#include "common.h"
#include "core/event.h"
#include "battle/constant/animation_length.h"
#include "battle/constant/trainer_mode.h"
#include "battle/native/entry_animation_data.h"
#include "battle/native/level_up_data.h"
#include "battle/native/team.h"

namespace battle {

/// The settings of battle::Battle. With the values that they have here, the
/// battles are the ones of the game.
struct BattleSettings {
  AnimationLength mega_evolve_animation = AnimationLength::kGame;
  AnimationLength encounter_animation = AnimationLength::kGame;
  bool show_enemy_pov = false;
  bool no_trainer_animation = false; ///< The trainers do not move when the battle starts.
  bool no_pokeball_animation = false; ///< No animation of the Poke Ball that opens.
  bool show_fade_in = false;
  bool no_shiny_animation = false; ///< No stars of the game when a shiny Pokémon comes out.

  bool no_shader = false;
  bool hp_gradient = false; ///< Colors the HP bar with a gradient from magenta to cyan.
  bool no_items = false; ///< The player cannot use the items of the Bag in a battle.
  bool same_ratio_for_all_pokeball = false;
  /// Shows the Pokémon with their real sizes, in a battle and in the menus.
  bool fix_pokemon_size = false;
  bool fixed_camera = false; ///< No split view and no camera animation.
  bool sync_team_hp = false; ///< When one Pokémon of the first team faints, all the Pokémon of this team faint.
  bool metronome_only = false; ///< All the moves are Metronome.
  bool show_type_helper = false; ///< Shows the effectiveness of the moves.

  bool no_mega_restriction = false; ///< The player and the trainers can Mega Evolve several Pokémon. The rule of the game is one Mega Evolution for each side in a battle.
  bool several_megas_per_turn = false; ///< With no_mega_restriction: all the Pokémon of a side that fight can Mega Evolve in the same turn.

  f32 exp_multiplier = 1.0f; ///< Multiplies the experience after a battle.
  f32 catch_multiplier = 1.0f; ///< Multiplies the catch rate of the Poke Balls.
  f32 money_multiplier = 1.0f; ///< Multiplies the money after a battle.

  bool short_trainer_intro = false; ///< A trainer battle starts without the VS screen and the camera (ShortTrainerIntro). ORAS only.
  bool always_escape_wild = false; ///< A wild battle always lets the player run away: no odds, no trapping ability or move. The battles of the story that forbid it still forbid it. ORAS only.
  bool escape_from_trainers = false; ///< The player can run away from a trainer battle. ORAS only.
  bool level_caps = false; ///< The Pokémon of the player gain no experience above a level that depends on the badges (17, 19, 28, 38, 42, 50, 62, 67, 80 for 0 to 8 badges), until the game is finished.
  bool one_catch_per_zone = false; ///< Nuzlocke rule: the player can catch one Pokémon on each map. The maps are remembered in the save data (the photo bits of the PSS profile).
  bool permadeath = false; ///< Nuzlocke rule: a Pokémon that fainted leaves the party when the player is back in the overworld.
  bool dynamax = false; ///< The move choice has a Dynamax button (the Mega Evolution button moves left): the first Pokémon of the player grows for three turns (Dynamax). ORAS only.
};
static_assert(std::is_standard_layout<BattleSettings>::value,
              "BattleSettings must have standard layout");

/// Changes the battles. A product sets the settings and the callbacks.
struct Battle : public BattleSettings {
  MAKE_SINGLETON(Battle)
public:
  /// Returns false to stop the capture of the wild Pokémon.
  typedef bool (*CaptureAllowedCallback)();
  /// Called after the player catches a Pokémon.
  typedef void (*CapturedCallback)();

  CaptureAllowedCallback is_capture_allowed = nullptr;
  core::Event<void()> on_captured;

  /// The game modes of the next battle and of the battle that runs
  /// (battle::TrainerMode). battle::Setup fills the first one before a trainer
  /// battle; PatchLoad() moves it to the second one, so a mode never stays
  /// after its battle.
  u16 next_modes = 0;
  u16 modes = 0;

  /// true when the battle that runs has this mode.
  bool HasMode(TrainerMode mode) const {
    return (modes & static_cast<u16>(mode)) != 0;
  }

  static void Initialize();
  /// Remembers the map of the overworld: it is the map of the next battle
  /// (one_catch_per_zone). Call it at each frame.
  static void UpdateZone();
  /// Removes the fainted Pokémon of the party (permadeath). The overworld
  /// calls it when it loads.
  static void ApplyPermadeath();
  /// Called at each frame of a battle.
  static void PatchUpdate();
  /// Called when a battle starts. Patches the code of the battle CRO.
  static void PatchLoad();

private:
  /// The animation of a shiny Pokémon that enters the battle.
  static constexpr u16 kShinyAnimationId = 621;
  static constexpr u32 kCameraOffset = GAME_CONSTANT(0, 408);
  static constexpr u32 kModelRealHeightOffset = 0x274;
  /// In a menu, a Pokémon of this height (in cm) or more fills its frame.
  static constexpr s32 kFullFrameHeight = 300;
  /// The smallest part of the frame that a Pokémon takes, in percent.
  static constexpr s32 kSmallestFramePart = 25;
  static constexpr u32 kModelShownHeightOffset = 0x278;  static constexpr u32 kModelShownScaleOffset = GAME_CONSTANT(0x3E8, 0x3F0);
  static constexpr bool kHasTrainerVisibilityFlag = GAME_CONSTANT(false, true);

  static bool CheckPokemonCapturedHook(u32 p0, u32 p1, u32 p2, u32 p3, u32 p4,
                                       u32 p5);
  static Color8 LerpColor(Color8 a, Color8 b, f32 t);
  static Color8 GetHpGaugeColor(f32 ratio);
  static void UpdateGaugeHook(uptr gauge, u16 max_hp, u32 new_hp);
  static void UpdateViewHook(uptr self);
  static bool ModelHitsCameraHook(uptr model, const Vec3* position, f32 near);
  static bool ModelInFrontOfCameraHook(uptr model);
  static void PokemonModelSettingsHook(uptr model, uptr p0, uptr p1);
  static bool PokemonModelFrameBoxHook(f32* box, uptr model, f32 yaw,
                                       bool is_on_ground);
  static void PlayAnimationHook(uptr view_manager, u16 id);

  static void StartEntryAnimationHook(void* p0, EntryAnimationData* data);
  static void StartMegaEvolutionAnimationHook(void* view, u8 target,
                                              bool is_long_animation);
  static bool LevelUpHook(void* self, Team* team, LevelUpData* data);
  static u32 BallCatchRateHook(u32 p0, u32 p1, u32 p2, u32 p3, u32 ball,
                               u32 p5);
};
} // namespace battle
