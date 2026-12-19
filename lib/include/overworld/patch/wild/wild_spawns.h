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
 * @file wild_spawns.h
 * @brief Wild Pokémon that walk in the overworld, and start a battle on contact.
 */

#pragma once

#include "common.h"
#include "pokemon/constant/nature.h"
#include "pokemon/constant/species.h"
#include "pokemon/patch/model/model_loader.h"

namespace overworld {

/**
 * @brief Shows some wild Pokémon of the zone in the overworld.
 *
 * When the zone has a table of wild Pokémon for the tall grass, the library
 * puts a few Pokémon of this table on free tiles near the player. When the
 * player touches one of them, a wild battle against this Pokémon starts.
 * After the battle:
 * - the Pokémon is gone when the player caught it, or won the battle (or when
 *   the Pokémon ran away);
 * - the Pokémon stays when the player ran away: it cannot start the battle
 *   again until the player goes away from it.
 *
 * From time to time a Pokémon goes away and a new one comes. A Pokémon also
 * goes away when the player is far from it. ORAS only. The setting is off by
 * default.
 */
class WildSpawns {
  MAKE_SINGLETON(WildSpawns)

public:
  static constexpr u32 kMaxSlots = 6;

  /// The switch of the menu.
  bool is_enabled = false;
  /// The number of Pokémon in the overworld (1 to kMaxSlots).
  u32 count = 3;
  /// The seconds that a Pokémon stays before it goes away (about).
  u32 stay_seconds = 40;

  /// Moves the Pokémon one frame. Call it at each frame.
  static void Update();
  /// Gives the nature of the Pokémon of the battle that a Pokémon of the
  /// overworld started, once, and returns true. The battle setup calls it: the
  /// Pokémon of the battle gets the nature of the overworld, and keeps it
  /// after the capture.
  static bool TakeBattleNature(Nature* nature);
  /// Removes the models before a battle starts: the game destroys the scene.
  static void RemoveModelsBeforeBattle();

private:
  /// The character of a Pokémon, chosen when it comes.
  enum class Behavior : u8 {
    kCalm, ///< Walks without fear.
    kTimid, ///< Runs away from the player, and hides in the tall grass.
    kAggressive, ///< Runs to the player when it sees the player.
  };
  /// What a Pokémon does now.
  enum class State : u8 {
    kWander,
    kFlee,
    kChase,
    kHidden, ///< Small, still, in the tall grass.
  };

  struct Slot {
    pokemon::LoadedModel model;
    bool is_used = false; ///< The slot has a Pokémon (the model can be absent).
    bool is_immune = false; ///< The Pokémon cannot start a battle now.
    SpeciesId species = SpeciesId::kNone;
    u32 form = 0;
    u32 level = 1;
    bool is_shiny = false; ///< The model and the battle are shiny.
    bool is_water = false; ///< The Pokémon of the water stays on water tiles.
    bool is_moving = false; ///< The Pokémon walks to the tile of goal_x, goal_z.
    s32 background = 0; ///< The battle place of the tile.
    s32 ground = 0;
    Nature nature = Nature::kHardy; ///< It gives the character below.
    Behavior behavior = Behavior::kCalm;
    State state = State::kWander;
    u32 state_end = 0; ///< The frame where the state stops.
    bool has_hide = false; ///< A tile of tall grass to hide in.
    bool hide_checked = false; ///< The code looked for the hiding place.
    s32 hide_x = 0;
    s32 hide_z = 0;
    bool is_fast = false; ///< The Pokémon runs.
    f32 heading = 0.0f; ///< The direction of the walk (atan2 of x and z).
    f32 wander_heading = 0.0f; ///< The direction that a calm walk follows.
    bool is_resting = false;
    u32 move_frame = 0; ///< The Pokémon moves again at this frame.
    s32 tile_x = 0;
    s32 tile_z = 0;
    f32 x = 0.0f; ///< The position in the world.
    f32 y = 0.0f;
    f32 z = 0.0f;
    f32 yaw = 0.0f;
    u32 leave_frame = 0; ///< The Pokémon goes away at this frame.
    u32 next_frame = 0; ///< An empty slot gets a Pokémon at this frame.
  };

  static constexpr u32 kReadyFrames = 60;
  static constexpr u32 kBattleTimeoutFrames = 1800;
  static constexpr f32 kContactDistance = 14.0f; ///< World units (a tile has 18).
  static constexpr f32 kImmuneDistance = 54.0f;
  static constexpr f32 kLeaveDistance = 216.0f;
  static constexpr s32 kSpawnRadius = 8;
  static constexpr s32 kSpawnMinimum = 3;
  static constexpr f32 kModelScale = 0.25f;
  static constexpr f32 kWalkSpeed = 1.0f; ///< World units for each frame.
  static constexpr f32 kRunSpeed = 1.9f;
  static constexpr f32 kHiddenScale = 0.08f;
  static constexpr f32 kScareDistance = 90.0f; ///< A timid Pokémon runs away.
  static constexpr f32 kSightDistance = 126.0f; ///< An aggressive Pokémon sees the player.
  static constexpr f32 kLoseDistance = 216.0f; ///< It stops to chase the player.
  static constexpr s32 kHideRadius = 6; ///< The distance in tiles to the grass.

  /// The character of a nature: bold natures attack, shy natures run.
  static Behavior GetBehavior(Nature nature);
  static void DropModels();
  static void DiscardModels();
  static void ClearSlots();
  static void Release(Slot& slot);
  static bool TrySpawn(Slot& slot);
  static bool ShowModel(Slot& slot);
  /// Moves the Pokémon one frame. It walks in a free direction (not on a grid):
  /// the direction turns a little at each frame, and the Pokémon stays on
  /// tiles of its own kind (the ground or the water).
  static void Move(Slot& slot, s32 player_x, s32 player_z, f32 player_wx,
                   f32 player_wz, f32 yaw_offset);
  /// Looks for a tile of tall grass near the Pokémon, away from the player.
  static bool FindHideTile(Slot& slot, s32 player_x, s32 player_z);
  /// Changes the state of the Pokémon from what it sees.
  static void UpdateState(Slot& slot, f32 distance);
  static void ResolveBattle();
  static bool IsTileTaken(s32 tile_x, s32 tile_z);

  Slot slots_[kMaxSlots];
  u32 frame_ = 0;
  f32 yaw_offset_ = 0.0f;
  u32 ready_frame_ = 0;
  u32 last_map_ = 0xFFFFFFFF;
  s32 battle_slot_ = -1; ///< The slot of the battle that runs, or -1.
  bool is_battle_seen_ = false;
  bool has_battle_nature_ = false;
  Nature battle_nature_ = Nature::kHardy;
  u32 battle_start_frame_ = 0;
};

} // namespace overworld
