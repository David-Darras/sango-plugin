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
 * @file shiny.cc
 * @brief Changes the shiny rate.
 *
 * The declarations are in pokemon/patch/shiny.h.
 */

#include "pokemon/patch/shiny.h"

#include "core/hook.h"
#include "core/utils.h"
#include "pokemon/address.h"
#include "ui/log.h"

namespace pokemon {

namespace {
core::Hook<void(void*, const void*)> start_settings_hook;
/// The chance that Sango Studio sets, in 65536ths: Shiny::kGameThreshold for the chance of the game.
u32 threshold = Shiny::kGameThreshold;

/// The place of the shiny request in the starting settings: two u32 values.
constexpr u32 kRequestOffset = 8;
/// The low half of every shiny request.
constexpr u32 kRequestLow = 0xFFFFFFFFu;
/// The high half of the request "shiny or not shiny, as the draw decides".
constexpr u32 kRequestRandom = 3;
/// The high half of the request "not shiny".
constexpr u32 kRequestNotShiny = 1;
/// The high half of the request "shiny".
constexpr u32 kRequestShiny = 2;
} // namespace

void Shiny::SetThreshold(u32 value) { threshold = value; }

void Shiny::Initialize() {
  start_settings_hook.Install(address::kResolveStartSettings, StartSettingsHook);
}

bool Shiny::IsCustom() {
  return IsPercentCustom() || threshold != kGameThreshold;
}

bool Shiny::IsPercentCustom() {
  const Shiny& shiny = GetInstance();
  // A chance that is not the one of the game counts as a choice, even when the switch is off.
  return shiny.is_enabled || shiny.percent != kGamePercent;
}

bool Shiny::Roll() {
  const Shiny& shiny = GetInstance();
  if (IsPercentCustom()) {
    // One draw out of 1000000: a step of 0.0001 percent.
    f32 percent = shiny.percent;
    if (percent < 0.0f) percent = 0.0f;
    if (percent > 100.0f) percent = 100.0f;
    const u32 limit = static_cast<u32>(percent * 10000.0f + 0.5f);
    return core::Utils::GetRandomValue(1000000) < limit;
  }
  if (threshold == kGameThreshold) return core::Utils::GetRandomValue(4096) == 0u;
  return core::Utils::GetRandomValue(65536) < threshold;
}

void Shiny::StartSettingsHook(void* out, const void* in) {
  if (IsCustom()) {
    // The game draws the shiny value itself, and the Shiny Charm adds draws. Here the request
    // "as the draw decides" becomes "shiny" or "not shiny" with one draw of the chosen chance.
    // The game then makes a shiny value that follows its own rule, so the value stays right when
    // the setting changes later.
    u32* request = reinterpret_cast<u32*>(
        reinterpret_cast<u8*>(const_cast<void*>(in)) + kRequestOffset);
    if (request[0] == kRequestLow && request[1] == kRequestRandom) {
      request[1] = Roll() ? kRequestShiny : kRequestNotShiny;
      ui::Log::Print(u"shiny: the request is changed to %u", request[1]);
    } else {
      // Another request (a fixed value of a script, a gift...): the plugin keeps it.
      ui::Log::Print(u"shiny: the request %08X %08X is kept", request[0], request[1]);
    }
  }
  start_settings_hook(out, in);
}

} // namespace pokemon
