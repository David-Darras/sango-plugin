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
 * @file item_customizer.cc
 * @brief Lets a product change the data of the items.
 *
 * The declarations are in pokemon/patch/item_customizer.h.
 */

#include "pokemon/patch/item_customizer.h"

#include <cstring>

#include "core/hook.h"
#include "pokemon/native/item_data.h"
#include "pokemon/address.h"

namespace pokemon {

namespace {
core::Hook<u32(ItemData*, u32)> get_param_hook;
} // namespace

namespace {

// The EV limit checks of the game, and the instructions that replace them:
// each check compares with 255 instead of the limit.
struct LimitPatch {
  uptr address;
  u32 instruction;
};

const LimitPatch kLimitPatches[ItemCustomizer::kLimitPatchCount] = {
    {address::kItemEvTotalLimitCheck, core::arm::Cmp(0, 255)},
    {address::kItemEvTotalLimitCheck2, core::arm::Cmp(0, 255)},
    {address::kItemEvTotalLimitClamp, core::arm::WithCondition(core::arm::kEqual, core::arm::Mov(0, 255))},
    {address::kItemEvStatLimitCheck1, core::arm::Cmp(11, 255)},
    {address::kItemEvStatLimitCheck2, core::arm::Cmp(11, 255)},
    {address::kItemEvStatLimitCheck3, core::arm::Cmp(8, 255)},
    {address::kItemEvStatLimitCheck4, core::arm::Cmp(9, 255)},
    {address::kItemEvStatLimitCheck5, core::arm::Cmp(10, 255)},
    {address::kItemEvStatLimitCheck6, core::arm::Cmp(10, 255)},
};

} // namespace

void ItemCustomizer::Initialize() {
  auto& feat = GetInstance();
  for (u32 i = 0; i < kLimitPatchCount; i++) {
    feat.original_limits_[i] = READ32(kLimitPatches[i].address);
  }
  UpdateLimitPatch();

  get_param_hook.Install(address::kItemDataGetParam, GetParamHook);
}

void ItemCustomizer::UpdateLimitPatch() {
  auto& feat = GetInstance();
  if (feat.remove_limit == feat.is_limit_removed_) return;

  svcInvalidateEntireInstructionCache();
  for (u32 i = 0; i < kLimitPatchCount; i++) {
    const uptr address = kLimitPatches[i].address;
    if (address == 0) continue;
    WRITE32(address, feat.remove_limit ? kLimitPatches[i].instruction
                                       : feat.original_limits_[i]);
    svcFlushProcessDataCache(CUR_PROCESS_HANDLE, address, 4);
  }
  feat.is_limit_removed_ = feat.remove_limit;
}

namespace {
// The changed copies of the items. A copy is kept as bytes: the constructor of
// ItemData reads the data of the game.
struct OverrideSlot {
  bool is_used;
  alignas(4) u8 data[sizeof(ItemData)];
};
OverrideSlot overrides[ItemCustomizer::kMaxOverrides];

OverrideSlot* FindOverride(ItemId id) {
  for (OverrideSlot& slot : overrides) {
    if (slot.is_used && reinterpret_cast<ItemData*>(slot.data)->id == id) {
      return &slot;
    }
  }
  return nullptr;
}
} // namespace

bool ItemCustomizer::SetOverride(const ItemData& data) {
  OverrideSlot* slot = FindOverride(data.id);
  if (slot == nullptr) {
    for (OverrideSlot& free_slot : overrides) {
      if (!free_slot.is_used) {
        slot = &free_slot;
        break;
      }
    }
  }
  if (slot == nullptr) return false;
  memcpy(slot->data, &data, sizeof(ItemData));
  slot->is_used = true;
  return true;
}

void ItemCustomizer::ClearOverride(ItemId id) {
  OverrideSlot* slot = FindOverride(id);
  if (slot != nullptr) slot->is_used = false;
}

const ItemData* ItemCustomizer::GetOverride(ItemId id) {
  OverrideSlot* slot = FindOverride(id);
  return slot != nullptr ? reinterpret_cast<const ItemData*>(slot->data)
                         : nullptr;
}

u32 ItemCustomizer::GetParamHook(ItemData* item, u32 param_id) {
  if (!item) return 0;
  UpdateLimitPatch();

  auto& feat = GetInstance();
  const ItemData* changed = GetOverride(item->id);
  if (changed != nullptr) memcpy(item, changed, sizeof(ItemData));
  feat.on_item_data.Emit(item);

  return GetParam(item, param_id);
}

s32 ItemCustomizer::GetParam(const ItemData* item, s32 param_id) {
  if (!item) return 0;

  switch (param_id) {
    case 0: return static_cast<s32>(item->id);
    case 1: return item->price;
    case 2: return item->hold_effect;
    case 3: return item->power;
    case 4: return item->pluck_effect;
    case 5: return item->fling_effect;
    case 6: return item->fling_power;
    case 7: return item->natural_gift_power;
    case 8: return item->natural_gift_type;
    case 9: return item->is_key_item;
    case 10: return item->registered_button;
    case 11: return item->overworld_pocket;
    case 12: return item->battle_pocket;
    case 13: return item->overworld_function;
    case 14: return item->battle_function;
    case 15: return item->use_on_pokemon;
    case 16: return item->item_type;
    case 17: return item->battle_hold_consume;
    case 18: return item->use_no_consume;
    case 19: return item->sort_number;
    default: break;
  }

  if (item->use_on_pokemon) {
    switch (param_id) {
      case 20: return item->cure_sleep;
      case 21: return item->cure_poison;
      case 22: return item->cure_burn;
      case 23: return item->cure_freeze;
      case 24: return item->cure_paralysis;
      case 25: return item->cure_confusion;
      case 26: return item->cure_infatuation;
      case 27: return item->guard_stat_stages;
      case 28: return item->revive;
      case 29: return item->revive_all;
      case 30: return item->level_up;
      case 31: return item->evolve;
      case 32: return item->raise_attack;
      case 33: return item->raise_defense;
      case 34: return item->raise_sp_atk;
      case 35: return item->raise_sp_def;
      case 36: return item->raise_speed;
      case 37: return item->raise_accuracy;
      case 38: return item->raise_critical_hit;
      case 39: return item->use_pp_up;
      case 40: return item->use_pp_max;
      case 41: return item->restore_pp;
      case 42: return item->restore_all_pp;
      case 43: return item->restore_hp;
      case 44: return item->raise_hp_ev;
      case 45: return item->raise_attack_ev;
      case 46: return item->raise_defense_ev;
      case 47: return item->raise_speed_ev;
      case 48: return item->raise_sp_atk_ev;
      case 49: return item->raise_sp_def_ev;
      case 50: return item->ev_limit_control;
      case 51: return item->friendship_mod_1;
      case 52: return item->friendship_mod_2;
      case 53: return item->friendship_mod_3;
      case 54: return item->hp_ev_value;
      case 55: return item->attack_ev_value;
      case 56: return item->defense_ev_value;
      case 57: return item->speed_ev_value;
      case 58: return item->sp_atk_ev_value;
      case 59: return item->sp_def_ev_value;
      case 60: return item->hp_restore_value;
      case 61: return item->pp_restore_value;
      case 62: return item->friendship_value_1;
      case 63: return item->friendship_value_2;
      case 64: return item->friendship_value_3;
      default: break;
    }
  }

  return 0;
}

} // namespace pokemon
