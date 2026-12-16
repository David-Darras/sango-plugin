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
 * @file weather_states.h
 * @brief Makes the weather of the overworld change by itself, from one state to the next.
 */

#pragma once

#include "common.h"
#include "overworld/constant/weather.h"

namespace overworld {

/// A weather that follows a chain of states. The weather stays for a time, then
/// it goes to a next weather that a table of weights chooses: after sunny
/// weather, clouds come; after clouds, rain; after rain, a storm. Every state
/// has its own time.
///
/// While it works, the weather of the maps does not apply (see
/// WeatherOverride::ignore_zone_weather). Off by default.
class WeatherStates {
  MAKE_SINGLETON(WeatherStates)

public:
  /// true: the weather changes by itself.
  bool is_enabled = false;

  /// Call it at each frame. It does nothing when the feature is off, and it
  /// gives the old behavior back after it was on.
  static void Update();

private:
  static Weather PickNext(Weather current);
  static u32 RollDuration(Weather weather);

  bool was_enabled_ = false;
  bool saved_ignore_zone_ = false;
  Weather current_ = Weather::kSunny;
  s64 start_time_ = 0;
  u32 duration_seconds_ = 0;
  u32 counter_ = 0;
};

} // namespace overworld
