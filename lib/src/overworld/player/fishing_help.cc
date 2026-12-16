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
 * @file fishing_help.cc
 * @brief Makes fishing easier: the fish bites at once, and it never escapes.
 *
 * The declarations are in overworld/patch/player/fishing_help.h.
 *
 * The fishing event of the game counts frames in two numbers of its own
 * object: the wait for the bite, and the time that the player has to pull the
 * rod. While the event runs, the plugin changes the two numbers. The object
 * has the 6 words of every event, then its own numbers. Each number is
 * changed only when it has a value that is possible, so a wrong place
 * changes nothing.
 */

#include "overworld/patch/player/fishing_help.h"

#include <string.h>

#include "core/memory.h"
#include "core/native/event_manager.h"

namespace overworld {
namespace {
#ifdef GAME_ORAS
// The places in the object of the event, after the words that all the events
// have (see core::GameEvent).
constexpr u32 kSequence = sizeof(core::GameEvent);
constexpr u32 kSubSequence = kSequence + 4;
constexpr u32 kBiteWait = kSequence + 184;
constexpr u32 kPullWait = kSequence + 188;

// The numbers of the sequence of the event.
constexpr u32 kWaitForBite = 4;
constexpr u32 kBiting = 5;

constexpr s32 kLongWait = 100000;
#endif
} // namespace

void FishingHelp::Update() {
#ifdef GAME_ORAS
  auto& help = GetInstance();
  if (!help.instant_bite && !help.never_escapes) return;
  auto& manager = core::EventManager::GetInstance();
  core::GameEvent* event = manager.GetGameEvent();
  if (event == nullptr || event->vtable == nullptr) return;
  uptr vtable = 0;
  const char* name = manager.GetCurrentEventName(vtable);
  if (strcmp(name, "N5field12EventFishingE") != 0) return;

  const uptr address = (uptr)event;
  const u32 sequence = READ32(address + kSequence);
  if (help.instant_bite && sequence == kWaitForBite) {
    const s32 wait = (s32)READ32(address + kBiteWait);
    // The game uses 30 to 120 frames.
    if (wait > 1 && wait <= 200) WRITE32(address + kBiteWait, 1);
  }
  if (help.never_escapes && sequence == kBiting &&
      READ32(address + kSubSequence) >= 1) {
    // The game uses 10 to 60 frames. A number under 0 means the fish escaped.
    const s32 wait = (s32)READ32(address + kPullWait);
    if (wait >= 0 && wait < kLongWait) WRITE32(address + kPullWait, kLongWait);
  }
#endif
}
} // namespace overworld
