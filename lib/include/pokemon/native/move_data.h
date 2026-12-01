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
 * @file move_data.h
 * @brief The data of one move.
 *
 * @see docs/tutorials/04-add-a-move.md (the table of the values)
 */

#pragma once

#include "common.h"
#include "battle/constant/status_condition.h"
#include "pokemon/constant/move.h"
#include "pokemon/constant/move_data_kind.h"
#include "pokemon/constant/type.h"
#include "pokemon/address.h"

namespace pokemon {
/// The data of one move: type, power, accuracy, effects...
struct MoveData {
#ifdef GAME_XY
  STATIC_INLINE MoveData& GetInstance(const MoveId move) {
    static struct {
      void* heap;
      u16 move;
      u16 _0;
      MoveData* data;
    } accessor = {nullptr, 0, 0, nullptr};
    static u32 buffer[16];
    accessor.data = (MoveData*)buffer;
    core::GameFunction<void(void*, u16)>::Call(
        address::kLoadMoveData, &accessor, static_cast<u16>(move));
    return *accessor.data;
  }
#else
  STATIC_INLINE MoveData* GetTable() {
    return (MoveData*)READ32(address::kMoveDataTable);
  }

  STATIC_INLINE MoveData& GetInstance(const MoveId move) {
    return GetTable()[static_cast<u16>(move)];
  }
#endif

  /// Forgets the move data that the game keeps: the next request of a move
  /// loads its data again. Call it after a change of the data. ORAS only: the
  /// other games do nothing.
  STATIC_INLINE void ForgetLoaded() {
    if (address::kMoveDataCache == 0) return;
    // The buffer of the last move, and each place of the cache, keep the id of
    // their move at offset 4. An id that no move has forces a new load.
    constexpr u16 kNoMove = 0xFFFF;
    const uptr last = READ32(address::kMoveDataCache + 4);
    if (last != 0) WRITE16(last + 4, kNoMove);
    // The cache has a list of places (offset 4) and their number (offset 8).
    const uptr cache = READ32(address::kMoveDataCache + 8);
    if (cache == 0) return;
    const uptr* places = reinterpret_cast<const uptr*>(READ32(cache + 4));
    const u32 number = READ8(cache + 8);
    if (places == nullptr) return;
    for (u32 i = 0; i < number; i++) {
      if (places[i] != 0) WRITE16(places[i] + 4, kNoMove);
    }
  }

  TypeId type; ///< The type.
  MoveCategory category; ///< What the move does: damage, status, stat change...
  DamageCategory damage_category; ///< Status, physical or special.
  u8 power; ///< The power. 0 for a status move.

  u8 accuracy; ///< The accuracy in percent. 101: the move never misses.
  u8 base_pp; ///< The PP.
  s8 priority; ///< The priority, from -7 to +5.
  u8 hit_count; ///< The number of hits.

  StatusCondition effect_id; ///< The status condition that the move gives.
  u8 _1;
  u8 effect_rate; ///< The chance of the status condition, in percent.
  EffectTurnType effect_turn_type; ///< How long the status condition stays.

  u8 min_turns; ///< The minimum number of turns of the effect.
  u8 max_turns; ///< The maximum number of turns of the effect.
  u8 crit_stage; ///< The critical hit stage.
  u8 flinch_rate; ///< The chance of a flinch, in percent.

  u16 _0;
  s8 recoil; ///< The recoil in percent of the damage (negative value).
  s8 drain; ///< The HP drain in percent of the damage.

  MoveTarget target; ///< The Pokémon that the move hits.
  MoveStat stat_id[3]; ///< The stats that the move changes.
  s8 stat_stages[3]; ///< The number of stages for each stat.
  u8 stat_rate[3]; ///< The chance of each stat change, in percent.

  u32 flags; ///< The flags: contact, sound, punch...
};
} // namespace pokemon
