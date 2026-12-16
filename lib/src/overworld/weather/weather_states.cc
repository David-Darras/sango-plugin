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
 * @file weather_states.cc
 * @brief Makes the weather of the overworld change by itself.
 *
 * The declarations are in overworld/patch/weather/weather_states.h.
 */

#include "overworld/patch/weather/weather_states.h"

#include "core/native/process_manager.h"
#include "core/utils.h"
#include "overworld/native/weather_manager.h"
#include "overworld/patch/weather/weather_override.h"

namespace overworld {

// The weather of X and Y has other states: the feature works in Omega Ruby and
// Alpha Sapphire only.
#ifdef GAME_ORAS
namespace {
#define NUM_OVERWORLD_WEATHERS 9

typedef struct {
  Weather weather;
  u8 weight;
} WeatherTransition;

typedef struct {
  const WeatherTransition* transitions;
  u8 numTransitions;
  u32 minDurationSec;
  u32 maxDurationSec;
} WeatherStateData;

static const WeatherTransition sTrans_Sunny[] = {
    {Weather::kSunny, 50},
    {Weather::kCloudy, 35},
    {Weather::kDry, 15},
};

static const WeatherTransition sTrans_Cloudy[] = {
    {Weather::kCloudy, 30},
    {Weather::kRainy, 25},
    {Weather::kSunny, 20},
    {Weather::kMisty, 15},
    {Weather::kSandstorm, 10},
};

static const WeatherTransition sTrans_Rainy[] = {
    {Weather::kRainy, 35},
    {Weather::kThunderstorm, 30},
    {Weather::kCloudy, 25},
    {Weather::kMisty, 10},
};

static const WeatherTransition sTrans_Thunderstorm[] = {
    {Weather::kThunderstorm, 30},
    {Weather::kStormy, 40},
    {Weather::kRainy, 30},
};

static const WeatherTransition sTrans_Stormy[] = {
    {Weather::kStormy, 30},
    {Weather::kRainy, 45},
    {Weather::kCloudy, 25},
};

static const WeatherTransition sTrans_Misty[] = {
    {Weather::kMisty, 40},
    {Weather::kCloudy, 40},
    {Weather::kSunny, 20},
};

static const WeatherTransition sTrans_Ash[] = {
    {Weather::kAsh, 40},
    {Weather::kSandstorm, 30},
    {Weather::kDry, 20},
    {Weather::kCloudy, 10},
};

static const WeatherTransition sTrans_Sandstorm[] = {
    {Weather::kSandstorm, 35},
    {Weather::kDry, 30},
    {Weather::kAsh, 20},
    {Weather::kCloudy, 15},
};

static const WeatherTransition sTrans_Dry[] = {
    {Weather::kDry, 35},
    {Weather::kSunny, 35},
    {Weather::kAsh, 15},
    {Weather::kSandstorm, 15},
};

#define WEATHER_ENTRY(arr, tmin, tmax) \
{ arr, SIZE(arr), tmin, tmax }

static const WeatherStateData sWeatherStateData[NUM_OVERWORLD_WEATHERS] =
{
    WEATHER_ENTRY(sTrans_Sunny, 180, 600), // 0 SUNNY
    WEATHER_ENTRY(sTrans_Rainy, 120, 400), // 1 RAINY
    WEATHER_ENTRY(sTrans_Thunderstorm, 90, 300), // 2 THUNDERSTORM
    WEATHER_ENTRY(sTrans_Misty, 150, 350), // 3 MISTY
    WEATHER_ENTRY(sTrans_Ash, 200, 500), // 4 ASH
    WEATHER_ENTRY(sTrans_Sandstorm, 150, 450), // 5 SANDSTORM
    WEATHER_ENTRY(sTrans_Cloudy, 100, 300), // 6 CLOUDY
    WEATHER_ENTRY(sTrans_Stormy, 60, 240), // 7 STORMY
    WEATHER_ENTRY(sTrans_Dry, 200, 600), // 8 DRY
};


} // namespace

u32 WeatherStates::RollDuration(Weather weather) {
  const WeatherStateData* data = &sWeatherStateData[static_cast<u8>(weather)];
  const u32 range = data->maxDurationSec - data->minDurationSec;
  const u32 result =
      data->minDurationSec + (range ? core::Utils::GetRandomValue(range) : 0);
  // The time is in seconds of the game clock.
  return result >> 5;
}

Weather WeatherStates::PickNext(Weather current) {
  const WeatherStateData* data = &sWeatherStateData[static_cast<u8>(current)];
  u32 total_weight = 0;
  for (u32 i = 0; i < data->numTransitions; i++) {
    total_weight += data->transitions[i].weight;
  }
  const u32 roll = core::Utils::GetRandomValue(total_weight);
  u32 cumulative = 0;
  for (u32 i = 0; i < data->numTransitions; i++) {
    cumulative += data->transitions[i].weight;
    if (roll < cumulative) return data->transitions[i].weather;
  }
  return data->transitions[data->numTransitions - 1].weather;
}

void WeatherStates::Update() {
  auto& self = GetInstance();
  auto& override = WeatherOverride::GetInstance();
  if (!self.is_enabled) {
    // The setting goes off: the maps change the weather again.
    if (self.was_enabled_) {
      override.ignore_zone_weather = self.saved_ignore_zone_;
      self.was_enabled_ = false;
    }
    return;
  }
  if (!self.was_enabled_) {
    self.was_enabled_ = true;
    self.saved_ignore_zone_ = override.ignore_zone_weather;
    self.current_ = Weather::kSunny;
    core::Utils::GetElapsedTime(&self.start_time_);
    self.duration_seconds_ = RollDuration(self.current_);
  }
  // The weather of the maps does not apply while the states work.
  override.ignore_zone_weather = true;
  if (!core::ProcessManager::IsOverworldActive()) return;

  self.counter_++;
  if (self.counter_ <= 10) return;
  self.counter_ = 0;

  s64 now;
  core::Utils::GetElapsedTime(&now);
  s64 delta = now - self.start_time_;
  const u32 elapsed = core::Utils::ConvertTimeToSeconds(&delta);
  if (elapsed >= self.duration_seconds_) {
    self.current_ = PickNext(self.current_);
    self.start_time_ = now;
    self.duration_seconds_ = RollDuration(self.current_);
  }
  WeatherManager::GetInstance().SetWeather(self.current_);
}

#else
void WeatherStates::Update() {}
#endif

} // namespace overworld
