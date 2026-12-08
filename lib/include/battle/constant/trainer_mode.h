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
 * @file trainer_mode.h
 * @brief The game modes that a trainer battle can have.
 */

#pragma once

#include "common.h"

namespace battle {

/// A rule of a trainer battle. A trainer can have several of them: the values
/// are the bits of the file of Sango Studio (trainer/extra).
enum class TrainerMode : u16 {
  kSwapTeams = 1 << 0,      ///< The player and the trainer exchange their teams.
  kMetronomeOnly = 1 << 1,  ///< All the moves are Metronome.
  kFaintTogether = 1 << 2,  ///< When one Pokémon of the player faints, they all faint.
  kInverse = 1 << 3,        ///< An Inverse Battle: the type chart is reversed.
  kNoBagItems = 1 << 4,     ///< The player cannot use the items of the Bag.
};

} // namespace battle
