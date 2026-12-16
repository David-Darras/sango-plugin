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
 * @file mixer.cc
 * @brief A mixing desk: one volume for the music, one for the sound effects
 *        and one for the Pokémon cries.
 *
 * The declarations are in core/patch/audio/mixer.h.
 */

#include "core/patch/audio/mixer.h"

#include "core/hook.h"
#include "system/address.h"

namespace core {

namespace {
core::Hook<void(uptr, u32, f32)> set_volume_hook;
core::Hook<f32(uptr, u32)> get_volume_hook;

/// The kinds of sound of a group.
enum Kind : u8 { kMusic, kEffects, kCries };

/// The sound ids of the groups, in the order of the slots of the mixer: two
/// for the music, seven for the sound effects (the menus, the battles, the
/// sounds of the places and the footsteps), one for the cries. A sound id has
/// the number of its bank in the 16 high bits.
constexpr u32 kGroupSoundIds[] = {
    (4u << 16) + 0, (4u << 16) + 1, (9u << 16) + 0, (9u << 16) + 1,
    (9u << 16) + 2, (9u << 16) + 3, (9u << 16) + 4, (9u << 16) + 5,
    (9u << 16) + 6, (22u << 16) + 0,
};
constexpr Kind kGroupKinds[] = {
    kMusic,   kMusic,   kEffects, kEffects, kEffects,
    kEffects, kEffects, kEffects, kEffects, kCries,
};

/// The sound system is the object at +4 of the object at +0x10 of the sound
/// manager.
constexpr u32 kSoundObjectOffset = 0x10;
constexpr u32 kSoundSystemOffset = 4;

constexpr f32 kMaxFactor = 2.0f;
} // namespace

void Mixer::Initialize() {
  set_volume_hook.Install(sys::address::kSoundSetPlayerVolume, SetVolumeHook);
  get_volume_hook.Install(sys::address::kSoundGetPlayerVolume, GetVolumeHook);
}

uptr Mixer::GetSystem() {
  if (sys::address::kSoundManager == 0) return 0;
  const uptr object = READ32(sys::address::kSoundManager + kSoundObjectOffset);
  return object != 0 ? READ32(object + kSoundSystemOffset) : 0;
}

bool Mixer::FindIds() {
  if (has_ids_) return true;
  if (sys::address::kSoundGetItemId == 0) return false;
  for (u32 i = 0; i < kSlotCount; i++) {
    ids_[i] = core::GameFunction<u32(u32)>::Call(
        sys::address::kSoundGetItemId, kGroupSoundIds[i]);
  }
  has_ids_ = true;
  return true;
}

s32 Mixer::FindSlot(u32 id) const {
  for (u32 i = 0; i < kSlotCount; i++) {
    if (ids_[i] == id) return static_cast<s32>(i);
  }
  return -1;
}

f32 Mixer::GetFactor(u32 slot) const {
  f32 factor = 1.0f;
  switch (kGroupKinds[slot]) {
    case kMusic: factor = music; break;
    case kEffects: factor = effects; break;
    case kCries: factor = cries; break;
  }
  if (factor < 0.0f) return 0.0f;
  return factor > kMaxFactor ? kMaxFactor : factor;
}

void Mixer::SetVolumeHook(uptr system, u32 id, f32 volume) {
  auto& ctx = GetInstance();
  if (!ctx.FindIds()) {
    set_volume_hook(system, id, volume);
    return;
  }
  const s32 slot = ctx.FindSlot(id);
  if (slot < 0) {
    set_volume_hook(system, id, volume);
    return;
  }
  ctx.asked_[slot] = volume;
  ctx.has_asked_[slot] = true;
  set_volume_hook(system, id, volume * ctx.GetFactor(slot));
}

f32 Mixer::GetVolumeHook(uptr system, u32 id) {
  auto& ctx = GetInstance();
  // The game reads the volume to fade from it: give it the volume without the
  // factor, or the factor would grow at each fade.
  if (ctx.has_ids_) {
    const s32 slot = ctx.FindSlot(id);
    if (slot >= 0 && ctx.has_asked_[slot]) return ctx.asked_[slot];
  }
  return get_volume_hook(system, id);
}

void Mixer::Apply() {
  auto& ctx = GetInstance();
  const uptr system = GetSystem();
  if (system == 0 || !ctx.FindIds()) return;
  for (u32 i = 0; i < kSlotCount; i++) {
    // A group that the game never set keeps its volume: read it once.
    if (!ctx.has_asked_[i]) {
      ctx.asked_[i] = get_volume_hook(system, ctx.ids_[i]);
      ctx.has_asked_[i] = true;
    }
    set_volume_hook(system, ctx.ids_[i], ctx.asked_[i] * ctx.GetFactor(i));
  }
  ctx.applied_music_ = ctx.music;
  ctx.applied_effects_ = ctx.effects;
  ctx.applied_cries_ = ctx.cries;
}

void Mixer::Update() {
  auto& ctx = GetInstance();
  if (ctx.music == ctx.applied_music_ && ctx.effects == ctx.applied_effects_ &&
      ctx.cries == ctx.applied_cries_) {
    return;
  }
  Apply();
}
} // namespace core
