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
 * @file wild_spawns.cc
 * @brief Wild Pokémon that walk in the overworld, and start a battle on contact.
 *
 * The declarations are in overworld/patch/wild/wild_spawns.h.
 */

#include "overworld/patch/wild/wild_spawns.h"

#include <cmath>

#include "battle/constant/background.h"
#include "battle/constant/ground.h"
#include "core/native/event_manager.h"
#include "core/native/process_manager.h"
#include "core/utils.h"
#include "overworld/native/map_manager.h"
#include "overworld/native/model_manager.h"
#include "overworld/native/world_layout.h"
#include "overworld/patch/map/tile_editor.h"
#include "overworld/patch/wild/tall_grass.h"
#include "overworld/patch/wild/wild_encounter.h"
#include "pokemon/patch/shiny.h"
#include "renderer/native/h3d_shader_model.h"
#include "script/constant/battle_result.h"
#include "script/native/engine.h"
#include "ui/log.h"
#include "script/patch/native_table.h"

namespace overworld {
namespace {
#ifdef GAME_ORAS
constexpr f32 kPi = 3.14159265f;

s32 Abs(s32 value) { return value < 0 ? -value : value; }

// The blocks of the tiles, read one time for each frame (see Update()).
const TileEditor::Block* g_blocks = nullptr;
u32 g_block_count = 0;

constexpr u32 kTileNone = 0;
constexpr u32 kTileLand = 1;
constexpr u32 kTileWater = 2;

// Returns kTileLand for a tile to walk on (grass or free ground), kTileWater
// for a tile of water, and kTileNone for the rest.
u32 ReadTileKind(const TileEditor::Block* blocks, u32 block_count, s32 tile_x,
                 s32 tile_z, Tile* tile) {
  if (!TileEditor::Read(blocks, block_count, tile_x, tile_z, tile)) {
    return kTileNone;
  }
  if (tile->is_impassable) return kTileNone;
  return tile->is_water ? kTileWater : kTileLand;
}

f32 WrapAngle(f32 angle) {
  if (angle < -1.0e6f || angle > 1.0e6f) return 0.0f;
  return angle - 2.0f * kPi * std::floor((angle + kPi) / (2.0f * kPi));
}

// How the last wild battle ended (a script::BattleResult), or -1 when the
// game has no such function. The function of the scripts reads the result
// that the game keeps: it needs no script.
s32 ReadBattleResult() {
  static script::NativeFunction function = nullptr;
  static bool is_searched = false;
  if (!is_searched) {
    function = script::NativeTable::Find("WildBattleResultGet");
    is_searched = true;
  }
  if (function == nullptr) return -1;
  return script::NativeTable::Call(function, nullptr);
}
#endif
} // namespace

#ifndef GAME_ORAS
void WildSpawns::Update() {}
void WildSpawns::RemoveModelsBeforeBattle() {}
bool WildSpawns::TakeBattleNature(Nature*) { return false; }
#else

void WildSpawns::DropModels() {
  auto& ctx = GetInstance();
  for (Slot& slot : ctx.slots_) pokemon::ModelLoader::Drop(&slot.model);
}

void WildSpawns::DiscardModels() {
  auto& ctx = GetInstance();
  for (Slot& slot : ctx.slots_) pokemon::ModelLoader::Discard(&slot.model);
}

void WildSpawns::ClearSlots() {
  auto& ctx = GetInstance();
  for (Slot& slot : ctx.slots_) slot = Slot{};
  ctx.battle_slot_ = -1;
  ctx.is_battle_seen_ = false;
}

void WildSpawns::Release(Slot& slot) {
  pokemon::ModelLoader::Drop(&slot.model);
  const u32 frame = GetInstance().frame_;
  slot = Slot{};
  // A new Pokémon comes after some seconds.
  slot.next_frame = frame + 180 + core::Utils::GetRandomValue(420);
}

bool WildSpawns::IsTileTaken(s32 tile_x, s32 tile_z) {
  for (const Slot& slot : GetInstance().slots_) {
    if (slot.is_used && slot.tile_x == tile_x && slot.tile_z == tile_z) {
      return true;
    }
  }
  return false;
}

// Chooses a Pokémon of the table of the zone and a free tile near the player.
bool WildSpawns::TrySpawn(Slot& slot) {
  auto& ctx = GetInstance();
  PokeInfoOnAction grass_places[12];
  PokeInfoOnAction water_places[14];
  const u32 grass_count = WildEncounter::GetGrassTable(
      MapManager::GetInstance().GetMap(), grass_places, 12);
  const u32 water_count = WildEncounter::GetWaterTable(
      MapManager::GetInstance().GetMap(), water_places, 14);
  if (grass_count == 0 && water_count == 0) return false;

  auto& player = ModelManager::GetInstance().GetPlayer();
  DrawModel* draw = player.GetDrawModelOrNull();
  if (draw == nullptr) return false;
  const s32 player_x = static_cast<s32>(player.map_pos.coords.x);
  const s32 player_z = static_cast<s32>(player.map_pos.coords.z);

  TileEditor::Block blocks[TileEditor::kMaxBlocks];
  const u32 block_count =
      TileEditor::CollectBlocks(blocks, TileEditor::kMaxBlocks);
  const s32 span = 2 * kSpawnRadius + 1;
  for (u32 attempt = 0; attempt < 12; attempt++) {
    const s32 tile_x = player_x - kSpawnRadius +
                       static_cast<s32>(core::Utils::GetRandomValue(span));
    const s32 tile_z = player_z - kSpawnRadius +
                       static_cast<s32>(core::Utils::GetRandomValue(span));
    if (Abs(tile_x - player_x) < kSpawnMinimum &&
        Abs(tile_z - player_z) < kSpawnMinimum) {
      continue;
    }
    if (IsTileTaken(tile_x, tile_z)) continue;
    Tile tile;
    const u32 kind =
        ReadTileKind(blocks, block_count, tile_x, tile_z, &tile);
    if (kind == kTileNone) continue;
    // The Pokémon of the ground come from the table of the grass, the Pokémon
    // of the water from the surf and fishing tables.
    const bool is_water = kind == kTileWater;
    const u32 place_count = is_water ? water_count : grass_count;
    if (place_count == 0) continue;
    const PokeInfoOnAction* places = is_water ? water_places : grass_places;
    const PokeInfoOnAction& place =
        places[core::Utils::GetRandomValue(place_count)];
    const u32 low = place.min_level;
    const u32 high = place.max_level < low ? low : place.max_level;
    const f32 tile_size = static_cast<f32>(WorldLayout::kUnitsPerTile);
    slot = Slot{};
    slot.is_used = true;
    slot.species = static_cast<SpeciesId>(place.species);
    slot.form = static_cast<u32>(place.form);
    slot.is_shiny = pokemon::Shiny::Roll();
    slot.is_water = is_water;
    // A nature at random: it gives the character of the Pokémon, and the
    // Pokémon of the battle has the same nature.
    slot.nature = static_cast<Nature>(
        core::Utils::GetRandomValue(static_cast<u32>(Nature::kCount)));
    slot.behavior = GetBehavior(slot.nature);
    // TEST ONLY: half aggressive, half timid, whatever the nature. Remove these
    // lines to use the character of the nature again.
    slot.behavior = core::Utils::GetRandomValue(2) == 0 ? Behavior::kAggressive
                                                        : Behavior::kTimid;
    // The battle place: the grass, or the water. The numbers of the tile are
    // not the numbers of the battle places (a wrong number froze the game).
    slot.background = static_cast<s32>(is_water ? battle::BackgroundId::kWater
                                                : battle::BackgroundId::kGrass);
    slot.ground = static_cast<s32>(is_water ? battle::GroundId::kWater
                                            : battle::GroundId::kGrass);

    slot.level = low + core::Utils::GetRandomValue(high - low + 1);
    slot.tile_x = tile_x;
    slot.tile_z = tile_z;
    slot.x = (tile_x + 0.5f) * tile_size;
    slot.y = draw->position.y;
    slot.z = (tile_z + 0.5f) * tile_size;
    slot.heading = static_cast<f32>(core::Utils::GetRandomValue(628)) / 100.0f;
    slot.wander_heading = slot.heading;
    slot.is_resting = true;
    slot.move_frame = ctx.frame_ + 20 + core::Utils::GetRandomValue(80);
    slot.yaw = static_cast<f32>(core::Utils::GetRandomValue(360)) * kPi / 180.0f;
    const u32 stay = ctx.stay_seconds < 5 ? 5 : ctx.stay_seconds;
    slot.leave_frame = ctx.frame_ + stay * 60 +
                       core::Utils::GetRandomValue(stay * 60);
    return true;
  }
  return false;
}

// Loads the model of a slot at its place.
bool WildSpawns::ShowModel(Slot& slot) {
  const Vec3 position(slot.x, slot.y, slot.z);
  if (!pokemon::ModelLoader::LoadPokemon(&slot.model, slot.species,
                                         static_cast<FormId>(slot.form), slot.is_shiny,
                                         position)) {
    return false;
  }
  slot.model.model->SetTranslate(position);
  slot.model.model->SetRotate(Vec3(0.0f, slot.yaw, 0.0f));
  slot.model.model->SetScale(kModelScale, kModelScale, kModelScale);
  slot.model.is_walking = false;
  return true;
}

WildSpawns::Behavior WildSpawns::GetBehavior(Nature nature) {
  switch (nature) {
    // Fierce natures: they run to the player.
    case Nature::kAdamant:
    case Nature::kBrave:
    case Nature::kNaughty:
    case Nature::kRash:
    case Nature::kLonely:
    case Nature::kHasty:
    case Nature::kSassy:
      return Behavior::kAggressive;
    // Shy natures: they run away and hide in the grass.
    case Nature::kTimid:
    case Nature::kBashful:
    case Nature::kCareful:
    case Nature::kBold:
    case Nature::kMild:
    case Nature::kDocile:
      return Behavior::kTimid;
    default:
      return Behavior::kCalm;
  }
}

bool WildSpawns::TakeBattleNature(Nature* nature) {
  auto& ctx = GetInstance();
  if (!ctx.has_battle_nature_) return false;
  ctx.has_battle_nature_ = false;
  *nature = ctx.battle_nature_;
  return true;
}

// Looks for a tile of tall grass (a tile with encounters) near the Pokémon,
// that is not near the player.
bool WildSpawns::FindHideTile(Slot& slot, s32 player_x, s32 player_z) {
  if (slot.is_water) return false;
  TileEditor::Block blocks[TileEditor::kMaxBlocks];
  const u32 block_count =
      TileEditor::CollectBlocks(blocks, TileEditor::kMaxBlocks);
  s32 best_distance = 0x7FFFFFFF;
  bool found = false;
  for (s32 dz = -kHideRadius; dz <= kHideRadius; dz++) {
    for (s32 dx = -kHideRadius; dx <= kHideRadius; dx++) {
      const s32 tile_x = slot.tile_x + dx;
      const s32 tile_z = slot.tile_z + dz;
      if (IsTileTaken(tile_x, tile_z) && !(dx == 0 && dz == 0)) continue;
      if (Abs(tile_x - player_x) < 3 && Abs(tile_z - player_z) < 3) continue;
      Tile tile;
      if (ReadTileKind(blocks, block_count, tile_x, tile_z, &tile) !=
              kTileLand ||
          !tile.permits_encounters) {
        continue;
      }
      const s32 distance = Abs(dx) + Abs(dz);
      if (distance < best_distance) {
        best_distance = distance;
        slot.hide_x = tile_x;
        slot.hide_z = tile_z;
        found = true;
      }
    }
  }
  slot.has_hide = found;
  return found;
}

// The character of the Pokémon decides what it does when the player is near.
void WildSpawns::UpdateState(Slot& slot, f32 distance) {
  auto& ctx = GetInstance();
  const bool is_over = ctx.frame_ >= slot.state_end;
  switch (slot.state) {
    case State::kWander:
      if (slot.behavior == Behavior::kTimid && distance < kScareDistance) {
        slot.state = State::kFlee;
        slot.state_end = ctx.frame_ + 240;
        slot.has_hide = false;
        slot.hide_checked = false;
      } else if (slot.behavior == Behavior::kAggressive && !slot.is_immune &&
                 distance < kSightDistance) {
        slot.state = State::kChase;
        slot.state_end = ctx.frame_ + 900;
      }
      break;
    case State::kFlee:
      if (is_over || (distance > kSightDistance * 1.5f && !slot.has_hide)) {
        slot.state = State::kWander;
      }
      break;
    case State::kChase:
      if (is_over || distance > kLoseDistance || slot.is_immune) {
        slot.state = State::kWander;
      }
      break;
    case State::kHidden:
      // The player is too near: the Pokémon jumps out and runs.
      if (distance < 28.0f) {
        slot.state = State::kFlee;
        slot.state_end = ctx.frame_ + 240;
        slot.has_hide = false;
        slot.hide_checked = true;
      } else if (is_over) {
        slot.state = State::kWander;
      }
      break;
  }
}

void WildSpawns::Move(Slot& slot, s32 player_x, s32 player_z, f32 player_wx,
                      f32 player_wz, f32 yaw_offset) {
  auto& ctx = GetInstance();
  const f32 tile_size = static_cast<f32>(WorldLayout::kUnitsPerTile);
  const f32 away_x = slot.x - player_wx;
  const f32 away_z = slot.z - player_wz;
  const f32 distance = std::sqrt(away_x * away_x + away_z * away_z);
  UpdateState(slot, distance);
  if (slot.state == State::kFlee && !slot.hide_checked) {
    // The first frame of the flight: the tile of the hiding place.
    slot.hide_checked = true;
    FindHideTile(slot, player_x, player_z);
  }
  f32 hide_wx = 0.0f;
  f32 hide_wz = 0.0f;
  if (slot.state == State::kFlee && slot.has_hide) {
    hide_wx = (slot.hide_x + 0.5f) * tile_size;
    hide_wz = (slot.hide_z + 0.5f) * tile_size;
    // The Pokémon is in the grass: it hides.
    if (std::hypot(hide_wx - slot.x, hide_wz - slot.z) < 5.0f) {
      slot.state = State::kHidden;
      slot.state_end = ctx.frame_ + 300 + core::Utils::GetRandomValue(300);
      slot.has_hide = false;
    }
  }
  if (slot.state == State::kHidden) {
    slot.model.model->SetScale(kHiddenScale, kHiddenScale, kHiddenScale);
    slot.model.is_walking = false;
    slot.is_moving = false;
    return;
  }
  slot.model.model->SetScale(kModelScale, kModelScale, kModelScale);
  slot.is_fast = slot.state == State::kFlee || slot.state == State::kChase;

  // The direction that the Pokémon wants.
  bool wants_move = true;
  f32 desired = slot.heading;
  if (slot.state == State::kChase) {
    desired = std::atan2(player_wx - slot.x, player_wz - slot.z);
  } else if (slot.state == State::kFlee) {
    desired = slot.has_hide ? std::atan2(hide_wx - slot.x, hide_wz - slot.z)
                            : std::atan2(away_x, away_z);
  } else {
    // A calm walk: a direction for some seconds, then a rest.
    if (slot.is_resting) {
      if (ctx.frame_ >= slot.move_frame) {
        slot.is_resting = false;
        slot.wander_heading =
            static_cast<f32>(core::Utils::GetRandomValue(628)) / 100.0f;
        slot.move_frame = ctx.frame_ + 60 + core::Utils::GetRandomValue(160);
      } else {
        wants_move = false;
      }
    } else if (ctx.frame_ >= slot.move_frame) {
      slot.is_resting = true;
      slot.move_frame = ctx.frame_ + 20 + core::Utils::GetRandomValue(90);
      wants_move = false;
    }
    desired = slot.wander_heading;
  }

  bool has_moved = false;
  if (wants_move) {
    // The direction turns a little at each frame: the path is a curve.
    const f32 turn_limit = slot.is_fast ? 0.2f : 0.1f;
    f32 turn = WrapAngle(desired - slot.heading);
    if (turn > turn_limit) turn = turn_limit;
    if (turn < -turn_limit) turn = -turn_limit;
    slot.heading = WrapAngle(slot.heading + turn);

    const f32 speed = slot.is_fast ? kRunSpeed : kWalkSpeed;
    // The Pokémon tries its direction, then the directions at the side.
    static const f32 kOffsets[5] = {0.0f, 0.6f, -0.6f, 1.3f, -1.3f};
    const u32 expected = slot.is_water ? kTileWater : kTileLand;
    for (u32 i = 0; i < 5; i++) {
      const f32 heading = slot.heading + kOffsets[i];
      const f32 next_x = slot.x + std::sin(heading) * speed;
      const f32 next_z = slot.z + std::cos(heading) * speed;
      const s32 tile_x = static_cast<s32>(std::floor(next_x / tile_size));
      const s32 tile_z = static_cast<s32>(std::floor(next_z / tile_size));
      if (tile_x == player_x && tile_z == player_z) continue;
      Tile tile;
      if (ReadTileKind(g_blocks, g_block_count, tile_x, tile_z, &tile) !=
          expected) {
        continue;
      }
      // Not on another Pokémon.
      bool is_free = true;
      for (const Slot& other : ctx.slots_) {
        if (&other == &slot || !other.is_used) continue;
        if (std::hypot(other.x - next_x, other.z - next_z) < 10.0f) {
          is_free = false;
          break;
        }
      }
      if (!is_free) continue;
      slot.x = next_x;
      slot.z = next_z;
      slot.tile_x = tile_x;
      slot.tile_z = tile_z;
      slot.heading = WrapAngle(heading);
      has_moved = true;
      break;
    }
    if (!has_moved && slot.state == State::kWander) {
      // Blocked: a new direction.
      slot.wander_heading =
          static_cast<f32>(core::Utils::GetRandomValue(628)) / 100.0f;
    }
  }
  if (has_moved) {
    // The face looks at the direction of the walk, with a smooth turn.
    const f32 target = slot.heading + yaw_offset;
    slot.yaw += WrapAngle(target - slot.yaw) * 0.25f;
  }
  slot.is_moving = has_moved;
  slot.model.model->SetTranslate(Vec3(slot.x, slot.y, slot.z));
  slot.model.model->SetRotate(Vec3(0.0f, slot.yaw, 0.0f));
  slot.model.is_walking = has_moved;
  slot.model.walk.is_running = slot.is_fast;
}

void WildSpawns::RemoveModelsBeforeBattle() {
  ui::Log::Print(u"spawn: battle setup");
  DropModels();
}

// The battle is over: the Pokémon goes away or stays.
void WildSpawns::ResolveBattle() {
  auto& ctx = GetInstance();
  const s32 index = ctx.battle_slot_;
  ctx.battle_slot_ = -1;
  ctx.is_battle_seen_ = false;
  ctx.has_battle_nature_ = false;
  ctx.ready_frame_ = ctx.frame_ + kReadyFrames;
  if (index < 0 || index >= static_cast<s32>(kMaxSlots)) return;
  Slot& slot = ctx.slots_[index];
  const s32 result = ReadBattleResult();
  const bool is_gone =
      result == static_cast<s32>(script::BattleResult::kWon) ||
      result == static_cast<s32>(script::BattleResult::kCaught) ||
      result == static_cast<s32>(script::BattleResult::kFoeRan);
  if (is_gone) {
    Release(slot);
  } else {
    // The player ran away (or lost): the Pokémon waits. It cannot start the
    // battle again until the player goes away from it.
    slot.is_immune = true;
  }
}

void WildSpawns::Update() {
  auto& ctx = GetInstance();
  ctx.frame_++;

  if (!core::ProcessManager::IsOverworldActive()) {
    // The scene is gone: the models are not there any more.
    if (ctx.battle_slot_ >= 0 && core::ProcessManager::IsBattleActive()) {
      ctx.is_battle_seen_ = true;
    }
    DiscardModels();
    ctx.ready_frame_ = ctx.frame_ + kReadyFrames;
    return;
  }
  if (ctx.battle_slot_ >= 0) {
    if (ctx.is_battle_seen_ ||
        ctx.frame_ - ctx.battle_start_frame_ > kBattleTimeoutFrames) {
      ResolveBattle();
    } else {
      // The battle has not started yet (the game needs some frames).
      return;
    }
  }

  bool has_slot = false;
  for (const Slot& slot : ctx.slots_) {
    has_slot |= slot.is_used || slot.model.IsLoaded();
  }
  if (!ctx.is_enabled) {
    if (has_slot) {
      DropModels();
      ClearSlots();
    }
    return;
  }

  MapManager* maps = MapManager::GetInstanceOrNull();
  if (maps == nullptr) return;
  if (maps->GetNextMapId() != MapManager::kNoMap) {
    // A new map starts to load: the scene is still there for some frames.
    DropModels();
    ClearSlots();
    ctx.ready_frame_ = ctx.frame_ + kReadyFrames;
    return;
  }
  const u32 map = static_cast<u32>(maps->GetMap());
  if (map != ctx.last_map_) {
    ctx.last_map_ = map;
    DiscardModels();
    ClearSlots();
    ctx.ready_frame_ = ctx.frame_ + kReadyFrames;
    return;
  }
  // A script or an event runs (a talk, a door, a cutscene): the models leave
  // the scene and come back after it.
  auto* engine = script::Engine::GetInstance();
  if ((engine != nullptr && engine->IsScriptRunning()) ||
      core::EventManager::GetInstance().GetGameEvent() != nullptr) {
    DropModels();
    ctx.ready_frame_ = ctx.frame_ + kReadyFrames;
    return;
  }
  if (ctx.frame_ < ctx.ready_frame_) return;

  PokeInfoOnAction known[1];
  if (WildEncounter::GetGrassTable(static_cast<MapId>(map), known, 1) == 0 &&
      WildEncounter::GetWaterTable(static_cast<MapId>(map), known, 1) == 0) {
    // The zone has no wild Pokémon in the grass or in the water.
    if (has_slot) {
      DropModels();
      ClearSlots();
    }
    return;
  }
  DrawModel* draw = ModelManager::GetInstance().GetPlayer().GetDrawModelOrNull();
  if (draw == nullptr) return;

  // The turn of the models of the game compared to the direction. The player
  // gives it when it does not turn: a multiple of a quarter of a circle.
  {
    static f32 yaw_offset = 0.0f;
    static f32 last_player_yaw = 0.0f;
    const Vec3 facing = ModelManager::GetInstance().GetPlayer().facing_direction;
    const bool is_turning =
        std::fabs(WrapAngle(draw->rotation.y - last_player_yaw)) > 0.001f;
    last_player_yaw = draw->rotation.y;
    if (!is_turning && (facing.x != 0.0f || facing.z != 0.0f)) {
      const f32 raw = WrapAngle(draw->rotation.y - std::atan2(facing.x, facing.z));
      yaw_offset = std::floor(raw / (kPi / 2.0f) + 0.5f) * (kPi / 2.0f);
    }
    ctx.yaw_offset_ = yaw_offset;
  }
  auto& player_model = ModelManager::GetInstance().GetPlayer();
  const s32 player_x = static_cast<s32>(player_model.map_pos.coords.x);
  const s32 player_z = static_cast<s32>(player_model.map_pos.coords.z);

  TileEditor::Block blocks[TileEditor::kMaxBlocks];
  g_block_count = TileEditor::CollectBlocks(blocks, TileEditor::kMaxBlocks);
  g_blocks = blocks;
  struct ResetBlocks {
    ~ResetBlocks() { g_blocks = nullptr; }
  } reset_blocks;

  const u32 wanted =
      ctx.count < 1 ? 1 : (ctx.count > kMaxSlots ? kMaxSlots : ctx.count);
  bool has_built = false;
  for (u32 i = 0; i < kMaxSlots; i++) {
    Slot& slot = ctx.slots_[i];
    if (i >= wanted) {
      if (slot.is_used) {
        pokemon::ModelLoader::Drop(&slot.model);
        slot = Slot{};
      }
      continue;
    }
    if (!slot.is_used) {
      if (ctx.frame_ >= slot.next_frame && !has_built) {
        if (TrySpawn(slot)) {
          has_built = true;
        } else {
          slot.next_frame = ctx.frame_ + 30;
        }
      }
      continue;
    }
    const f32 dx = slot.x - draw->position.x;
    const f32 dz = slot.z - draw->position.z;
    const f32 distance = std::sqrt(dx * dx + dz * dz);
    if (ctx.frame_ >= slot.leave_frame || distance > kLeaveDistance) {
      Release(slot);
      continue;
    }
    if (!slot.model.IsLoaded()) {
      // One model for each frame: the loading takes time.
      if (has_built) continue;
      has_built = true;
      if (!ShowModel(slot)) slot.leave_frame = ctx.frame_;
      continue;
    }
    Move(slot, player_x, player_z, draw->position.x, draw->position.z,
         ctx.yaw_offset_);
    if (slot.is_immune) {
      if (distance > kImmuneDistance) slot.is_immune = false;
      continue;
    }
    if (distance < kContactDistance && ctx.battle_slot_ < 0) {
      ctx.battle_slot_ = static_cast<s32>(i);
      ctx.is_battle_seen_ = false;
      ctx.battle_start_frame_ = ctx.frame_;
      ctx.battle_nature_ = slot.nature;
      ctx.has_battle_nature_ = true;
      ui::Log::Print(u"spawn: contact, species %u nature %u",
                     static_cast<u32>(slot.species),
                     static_cast<u32>(slot.nature));
      if (!TallGrass::StartWildBattle(
              slot.species, slot.form, slot.level,
              slot.is_shiny ? ShinyRoll::kShiny : ShinyRoll::kNotShiny,
              slot.background, slot.ground)) {
        ctx.battle_slot_ = -1;
        ctx.has_battle_nature_ = false;
        slot.is_immune = true;
      } else {
        // As the grass does: the models leave the scene at once, before the
        // game starts to destroy it.
        DropModels();
        ui::Log::Print(u"spawn: models removed");
        return;
      }
    }
  }
}
#endif

} // namespace overworld
