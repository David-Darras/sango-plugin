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
 * @file kaizo_battle.cc
 * @brief Kaizo: the level caps and the battle changes.
 */

#include "battle/native/pokemon.h"
#include "battle/patch/battle.h"
#include "core/constant/event_flag.h"
#include "core/patch/music_lock.h"
#include "core/utils.h"
#include "pokemon/native/utils.h"
#include "savedata/native/event_table.h"
#include "savedata/native/misc.h"
#include "savedata/native/settings.h"

namespace kaizo {
static const u8 LEVEL_CAPS[] = {
    17, // 0 badge
    19, // 1 badge
    28, // 2 badges
    38, // 3 badges
    42, // 4 badges
    50, // 5 badges
    62, // 6 badges
    67, // 7 badges
    80 // 8 badges
};

void ApplyLevelCaps(battle::Team* team,
                    void* raw_data) {
  auto* data = (battle::LevelUpData*)raw_data;
  u32 count = savedata::Misc::GetInstance().GetBadgesCount();
  u32 max_level = LEVEL_CAPS[count];

  if (count == 0) {
    auto& event = savedata::EventTable::GetInstance();
    if (event.Check(EventFlag::kRoute103Unlocked)) {
      max_level = 8;
    }
    if (event.Check(EventFlag::kRoute102Unlocked)) {
      max_level = 11;
    }
  }

  for (u32 i = 0; i < team->count; i++) {
    data[i].ev_hp = 0;
    data[i].ev_attack = 0;
    data[i].ev_defense = 0;
    data[i].ev_speed = 0;
    data[i].ev_special_attack = 0;
    data[i].ev_special_defense = 0;

    if (!savedata::EventTable::GetInstance().Check(EventFlag::kGameFinished)) {
      u8 new_level = pokemon::Utils::GetLevelFromExperience(
          team->pokemon[i]->species,
          team->pokemon[i]->form,
          team->pokemon[i]->experience + data[i].exp);
      if (new_level >= max_level) {
        data[i].exp = 0;
      }
    }
  }
}

void PatchBattle() {
  auto& battle = battle::Battle::GetInstance();
  battle.can_use_item = false;
  battle.fix_pokemon_size = true;
  battle.no_shader = false;
  battle.mega_restriction = false;
  battle.two_mega_per_turn = true;
  battle.same_ratio_for_all_pokeball = true;
  battle.encounter_animation = battle::AnimationLength::kShort;
  battle.mega_evolve_animation = battle::AnimationLength::kLong;
  battle.fixed_camera = true;
  battle.show_enemy_pov = false;
  battle.show_fade_in = true;
  battle.show_pokeball_animation = false;
  battle.show_shiny_animation = false;
  battle.show_trainer_animation = false;
  battle.hp_gradient = true;
  core::MusicLock::GetInstance().is_enabled = true;

  savedata::Settings::GetInstance().battle_background_id =
      core::Utils::GetRandomValue(15);
}
}
