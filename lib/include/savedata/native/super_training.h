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
 * @file super_training.h
 * @brief The data of Super Training: the training bags of the player.
 */

#pragma once

#include "savedata/native/savedata.h"

namespace savedata {
/// The data of Super Training. Only for ORAS. Only the bags are known.
struct SuperTraining {
  SINGLETON(SuperTraining)

  STATIC_INLINE SuperTraining& GetInstance() {
    return SaveData::GetInstance().GetSuperTraining();
  }

  /// The number of training bags that the player can hold.
  static constexpr u32 kMaxBags = 12;
  /// The number of kinds of training bag (1 to 26). 0: no bag.
  static constexpr u32 kBagKindCount = 26;

  void* vtable;
  u8 _0[8];
  f32 _1[96];
  u32 _2[96];
  u8 bags[kMaxBags]; ///< The kind of each bag. 0: empty slot.
  s32 _3;
};
} // namespace savedata
