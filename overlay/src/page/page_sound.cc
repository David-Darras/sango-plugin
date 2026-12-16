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
 * @file page_sound.cc
 * @brief The menu page of the sounds and the music.
 */

#include "core/patch/audio/mixer.h"
#include "core/patch/audio/music_files.h"
#include "core/patch/audio/music_lock.h"
#include "ui/page/enum_names.h"
#include "ui/main_application.h"
#include "system/native/sound.h"

namespace ui {
static SpeciesId pokemon_cry_species = SpeciesId::kNone;
static u16 sound_effect_id = 0;
static BackgroundMusicId background_music = BackgroundMusicId::kDefault;
static const c8* const kVolumeDescription =
    "1 is the volume of the game. 0 is silent. A value above 1 can distort "
    "the sound.";
static u32 sd_music = 0;
static u32 sd_music_count = 0;
static const c8* sd_music_names[core::MusicFiles::kMaxFiles];

void PlayPokemonCry(void*) {
  sys::Sound::PlayPokemonCry(pokemon_cry_species);
}

void PlaySoundEffect(void*) {
  sys::Sound::PlaySoundEffect(sound_effect_id);
}

void PlayBackgroundMusic(void*) {
  core::MusicLock::Play(background_music);
}

void PlaySdMusic(void*) {
  auto& files = core::MusicFiles::GetInstance();
  files.PlayFile(sd_music);
}

void LoadSoundPage(MainApplication& app, void* args) {
  auto& files = core::MusicFiles::GetInstance();
  auto& mixer = core::Mixer::GetInstance();
  sd_music_count = files.LoadList();
  for (u32 i = 0; i < sd_music_count; i++) {
    sd_music_names[i] = files.GetTitle(i);
  }
  app.OnChange([](void*) { core::MusicLock::OnToggle(); })
      .Add("Lock Music", core::MusicLock::GetInstance().is_enabled)
      .WithDescription("On: the music that plays now stays. It does not "
                       "change in a battle, when the zone changes, or in "
                       "the other places where the game changes its music. "
                       "The music of this page still plays.")
      .Add("Music Volume", mixer.music)
      .WithMin(0)
      .WithMax(2)
      .WithFactor(0.1f)
      .WithDescription(kVolumeDescription)
      .Add("Sound Effects Volume", mixer.effects)
      .WithMin(0)
      .WithMax(2)
      .WithFactor(0.1f)
      .WithDescription(kVolumeDescription)
      .Add("Pokemon Cries Volume", mixer.cries)
      .WithMin(0)
      .WithMax(2)
      .WithFactor(0.1f)
      .WithDescription(kVolumeDescription)
      .AddSpecies("Pokemon Cry", pokemon_cry_species)
      .WithCallback(PlayPokemonCry)
      .WithDescription("Press {X} to play the cry. Press {A} to choose it.")
      .Add("Sound Effect", sound_effect_id)
#ifndef GAME_XY
      .WithArray(kSoundEffectNames, SIZE(kSoundEffectNames))
#endif
      .WithCallback(PlaySoundEffect)
      .WithDescription("Press {X} to play the sound effect. Press {A} to choose it.")
      .Add("Background Music", background_music)
      .WithArray(kBackgroundMusicNames, SIZE(kBackgroundMusicNames))
      .WithCallback(PlayBackgroundMusic)
      .WithDescription("Press {X} to play the music. Press {A} to choose it.");
  if (sd_music_count > 0) {
    app.Add("SD Music", sd_music)
        .WithArray(sd_music_names, sd_music_count)
        .WithCallback(PlaySdMusic)
        .WithDescription("Press {X} to play a file of sdmc:/sango-studio/music/list.txt. Press {A} to choose it.");
  }
}
} // namespace ui
