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
 * @file day_care.cc
 * @brief Faster Eggs and experience at the Day Care.
 *
 * The declarations are in overworld/patch/day_care.h.
 */

#include "overworld/patch/day_care.h"
#include "pokemon/address.h"

namespace overworld {
namespace {
/// "strne rd, [rn, #offset]"
constexpr u32 StoreIfNotEqual(u32 rd, u32 rn, u32 offset) {
  return core::arm::WithCondition(core::arm::kNotEqual,
                                  core::arm::Str(rd, rn, offset));
}
constexpr u32 kMaxExpOriginal0 =
    GAME_CONSTANT(StoreIfNotEqual(3, 0, 4), StoreIfNotEqual(12, 2, 4));
constexpr u32 kMaxExpInstant0 =
    GAME_CONSTANT(StoreIfNotEqual(2, 0, 4), StoreIfNotEqual(4, 2, 4));
constexpr u32 kMaxExpOriginal1 =
    GAME_CONSTANT(StoreIfNotEqual(1, 0, 0xF4), StoreIfNotEqual(12, 2, 0xF4));
constexpr u32 kMaxExpInstant1 =
    GAME_CONSTANT(StoreIfNotEqual(2, 0, 0xF4), StoreIfNotEqual(4, 2, 0xF4));
/// The egg hatches at the next step: "b". The game: "beq".
constexpr u32 kEggHatchInstant = core::arm::B(7);
constexpr u32 kEggHatchOriginal =
    core::arm::WithCondition(core::arm::kEqual, core::arm::B(7));
} // namespace

void DayCare::PatchLoad() {
  auto& day_care = GetInstance();
  if (pokemon::address::kEggHatch) {
    WRITE32(pokemon::address::kEggHatch,
            day_care.instant_egg_hatch ? kEggHatchInstant : kEggHatchOriginal);
  }
  if (pokemon::address::kDayCareMaxExp) {
    WRITE32(pokemon::address::kDayCareMaxExp,
            day_care.instant_max_exp ? kMaxExpInstant0 : kMaxExpOriginal0);
    WRITE32(pokemon::address::kDayCareMaxExp + 0x20,
            day_care.instant_max_exp ? kMaxExpInstant1 : kMaxExpOriginal1);
  }
}

void DayCare::ApplyEggHatch(void*) {
  SAFE_WRITE32(
      pokemon::address::kEggHatch,
      GetInstance().instant_egg_hatch ? kEggHatchInstant : kEggHatchOriginal
  );
}

void DayCare::ApplyMaxExp(void*) {
  auto& day_care = GetInstance();
  SAFE_WRITE32(pokemon::address::kDayCareMaxExp,
               day_care.instant_max_exp ? kMaxExpInstant0 : kMaxExpOriginal0);
  SAFE_WRITE32(pokemon::address::kDayCareMaxExp + 0x20,
               day_care.instant_max_exp ? kMaxExpInstant1 : kMaxExpOriginal1);
}

} // namespace overworld
