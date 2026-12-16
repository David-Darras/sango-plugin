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
 * @brief Faster Eggs at the Day Care.
 *
 * The declarations are in overworld/patch/files/day_care.h.
 */

#include "overworld/patch/files/day_care.h"
#include "pokemon/address.h"

namespace overworld {
namespace {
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
}

void DayCare::ApplyEggHatch(void*) {
  SAFE_WRITE32(
      pokemon::address::kEggHatch,
      GetInstance().instant_egg_hatch ? kEggHatchInstant : kEggHatchOriginal
  );
}


} // namespace overworld
