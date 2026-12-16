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
 * @file mixer.h
 * @brief A mixing desk: one volume for the music, one for the sound effects
 *        and one for the Pokémon cries.
 */

#pragma once

#include "common.h"

namespace core {

/**
 * @brief Multiplies the volume of each kind of sound.
 *
 * The game keeps the sounds in groups that have each one volume (the
 * players of the sound system). The game changes these volumes itself, for
 * example to fade out the music. The mixer sits on the one function that
 * writes the volume of a group: it multiplies the volume that the game asks
 * for by the factor of the kind of sound. A factor of 1 gives the volume of
 * the game, so the default settings change nothing.
 *
 * Kinds of sound:
 * - Music: the music of the game, and the music files of the SD card.
 * - Sound effects: the menu sounds, the battle sounds, the footsteps and the
 *   sounds of the places (water, wind).
 * - Cries: the cries of the Pokémon, in the battles, the menus and the
 *   overworld.
 *
 * The values are factors from 0 (silent) to 2 (twice as loud). A value above
 * 1 can make the sound distort. Only Omega Ruby and Alpha Sapphire have the
 * addresses.
 */
class Mixer {
  MAKE_SINGLETON(Mixer)
public:
  /// The factor of the music.
  f32 music = 1.0f;
  /// The factor of the sound effects.
  f32 effects = 1.0f;
  /// The factor of the Pokémon cries.
  f32 cries = 1.0f;

  /// Installs the two hooks.
  static void Initialize();

  /// Gives the new factors to the groups of sounds when they changed. The
  /// plugin calls it each frame.
  static void Update();

  /// Gives the factors to the groups of sounds now (the menu calls it).
  static void Apply();

private:
  /// The number of groups of sounds that the mixer follows.
  static constexpr u32 kSlotCount = 10;

  static void SetVolumeHook(uptr system, u32 id, f32 volume);
  static f32 GetVolumeHook(uptr system, u32 id);

  /// Returns the sound system of the game, or 0 when it does not exist yet.
  static uptr GetSystem();
  /// Finds the ids of the groups of sounds. Returns false when the game
  /// does not know them yet.
  bool FindIds();
  /// Returns the place of the group of sounds, or -1 when the mixer does not
  /// follow it.
  s32 FindSlot(u32 id) const;
  /// Returns the factor of a group of sounds.
  f32 GetFactor(u32 slot) const;

  u32 ids_[kSlotCount] = {};
  /// The volume that the game asked for, without the factor.
  f32 asked_[kSlotCount] = {};
  bool has_asked_[kSlotCount] = {};
  bool has_ids_ = false;
  /// The factors that the groups have now.
  f32 applied_music_ = 1.0f;
  f32 applied_effects_ = 1.0f;
  f32 applied_cries_ = 1.0f;
};
} // namespace core
