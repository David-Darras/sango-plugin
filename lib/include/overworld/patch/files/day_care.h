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
 * @file day_care.h
 * @brief Faster Eggs at the Day Care.
 */

#pragma once

#include "common.h"

namespace overworld {

/// Makes the eggs hatch at the next step. While it is on, the game sees an egg
/// as an egg that has no steps left. ORAS only.
class DayCare {
  MAKE_SINGLETON(DayCare)

public:
  bool instant_egg_hatch = false;

  /// Installs the hook.
  static void Initialize();
};

} // namespace overworld
