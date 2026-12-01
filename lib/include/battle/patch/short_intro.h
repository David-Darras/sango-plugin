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
 * @file short_intro.h
 * @brief A short start of the battles against a trainer.
 */

#pragma once

#include "common.h"

namespace battle {
class MoveChoreography;

/**
 * @brief Makes the choreographies of the start of the trainer battles short.
 *
 * It removes the parts that only decorate: the VS screen with its layouts, the
 * pictures that stay on the screen, and the movements of the camera. The
 * messages, the trainer and the Poke Balls stay. Then it removes the empty
 * time between the steps. ORAS only. The setting is
 * BattleSettings::short_trainer_intro, and battle::MoveChoreographies calls
 * this class.
 */
class ShortTrainerIntro {
public:
  /// The most frames that stay between two moments of a short choreography.
  static constexpr s32 kMaxGap = 12;

  /// True when the setting is on and the choreography file is the start of a
  /// trainer battle.
  static bool Owns(u32 file_id);

  /// Makes the choreography short.
  static void Apply(MoveChoreography& choreography);
};
} // namespace battle
