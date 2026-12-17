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
 * @file overworld.cc
 * @brief The overworld: a callback when it loads, and the background music.
 *
 * The declarations are in overworld/patch/overworld.h.
 */

#include "overworld/patch/overworld.h"
#include "battle/patch/battle.h"
#include "core/hook.h"
#include "core/patch/audio/music_files.h"
#include "core/patch/audio/music_lock.h"
#include "overworld/patch/files/day_care.h"
#include "system/native/sound.h"
#include "overworld/address.h"
#include "overworld/patch/player/field_move.h"
#include "overworld/patch/files/berry_tree_files.h"
#include "overworld/patch/wild/fixed_pokemon.h"
#include "overworld/patch/files/training_bag_files.h"
#include "system/address.h"

namespace overworld {

namespace {
core::Hook<u32(u32, u32, u32)> get_background_music_hook;
} // namespace

void Overworld::Initialize() {
  get_background_music_hook.Install(address::kGetOverworldBackgroundMusic,
                                    GetBackgroundMusic);
  DayCare::Initialize();
}

void Overworld::PatchLoad() {
  MEMORY_SCOPE(sys::address::kMemoryRegionCro, 0xF1000);
  auto& feat = GetInstance();
  feat.on_overworld_load.Emit();
  battle::Battle::ApplyPermadeath();

  BerryTreeFiles::PatchLoad();
  TrainingBagFiles::PatchLoad();
  FixedPokemon::Update();
  FieldMove::PatchFlyCheck();

  if (address::kSimulateButtonPress) {
    ARM_NOP(address::kSimulateButtonPress);
  }
}

u32 Overworld::GetBackgroundMusic(u32 sound_manager, u32 map_id, u32 player_form) {
  auto& instance = GetInstance();
  // The lock keeps the music that plays, whatever the map.
  const auto& lock = core::MusicLock::GetInstance();
  if (lock.IsHolding()) return lock.GetKept();
  if (instance.freeze_background_music) {
    return sys::Sound::kBankBackgroundMusic +
           static_cast<u32>(instance.background_music);
  }
  return core::MusicFiles::GetInstance().ResolveMapMusic(
      get_background_music_hook(sound_manager, map_id, player_form));
}

} // namespace overworld
