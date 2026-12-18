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
 * @file battle.cc
 * @brief Changes the battles: animations, health bars, capture rules, Mega Evolutions.
 *
 * The declarations are in battle/patch/battle.h.
 */

#include "battle/patch/choreography/move_choreography.h"
#include "battle/patch/battle.h"
#include "battle/patch/dynamax.h"
#include "battle/patch/choreography/ground.h"
#include "battle/patch/choreography/idle_effect.h"
#include "battle/patch/choreography/rest_camera.h"
#include "battle/patch/extension/status_reaction.h"
#include "battle/patch/extension/item_extension.h"
#include "battle/patch/trainer/trainer_model_extension.h"

#include "battle/native/manager.h"
#include "battle/patch/extension/game_extension.h"
#include "battle/patch/extension/type_chart.h"
#include "core/hook.h"
#include "core/constant/event_flag.h"
#include "core/native/process_manager.h"
#include "overworld/native/map_manager.h"
#include "pokemon/native/utils.h"
#include "savedata/native/event_table.h"
#include "savedata/native/misc.h"
#include "savedata/native/pokemon_team.h"
#include "savedata/native/pss_photo.h"
#include "overworld/patch/player/camera.h"
#include "overworld/patch/overworld.h"
#include "system/native/sound.h"
#include "pokemon/address.h"
#include "battle/address.h"
#include "renderer/address.h"
#include "system/address.h"

namespace battle {

namespace {
core::Hook<bool(void*, Team*, LevelUpData*)> level_up_hook;
core::Hook<void(void*, u8, bool)> start_mega_evolution_animation_hook;
core::Hook<void(void*, EntryAnimationData*)> start_entry_animation_hook;
core::Hook<void(uptr, u16)> play_animation_hook;
core::Hook<void(uptr)> update_view_hook;
core::Hook<bool(uptr, const Vec3*, f32)> model_hits_camera_hook;
core::Hook<bool(uptr)> model_in_front_of_camera_hook;
core::Hook<void(uptr, uptr, uptr)> pokemon_model_settings_hook;
core::Hook<bool(f32*, uptr, f32, bool)> pokemon_model_frame_box_hook;
// The update of the model of one Pokémon (sub_47748C, Alpha Sapphire): it reads the model at +0x1D0
// too, and it runs for each Pokémon of the list that the game keeps (the PC box has them).
/// The offset of the 3D model of a Pokémon model (PokeModel) in the game (Alpha Sapphire).
constexpr uptr kModelPointerOffset = 0x1D0;
#ifdef GAME_ORAS
constexpr uptr kPokemonModelUpdate = GAME_ADDRESS(0, 0x0047748C);
core::Hook<void(uptr)> pokemon_model_update_hook;

// The game calls the update of a model for a Pokémon whose model was never created (for example in
// the PC box): the game reads the model at +0x1D0 and crashes. Without the model, do nothing.
void PokemonModelUpdateHook(uptr model) {
  if (model == 0 || READ32(model + kModelPointerOffset) == 0) return;
  pokemon_model_update_hook(model);
}
#endif
core::Hook<bool(u32, u32, u32, u32, u32, u32)> check_pokemon_captured_hook;
core::Hook<void(uptr, u16, u32)> update_gauge_hook;
core::Hook<u32(u32, u32, u32, u32, u32, u32)> ball_catch_rate_hook;

// The catch rate of a Poke Ball is a fixed-point number: 0x1000 is 1.
constexpr u32 kCatchRateOne = 0x1000;
// The experience of the Pokemon of the team after a battle: one LevelUpData
// for each slot.
constexpr u32 kLevelUpSlots = 6;

// The maps where the player caught a Pokemon (Battle::one_catch_per_zone): one
// bit for each map, in the photo bits of the PSS profile.
u32 zone_map = 0xFFFFFFFF;

u8* GetZoneBits() { return &savedata::PssPhoto::GetInstance().photo[0]; }

bool IsZoneCaught() {
  if (zone_map >= 0xC80u * 8u) return false;
  return (GetZoneBits()[zone_map / 8] & (1U << (zone_map % 8))) != 0;
}

void SetZoneCaught() {
  if (zone_map >= 0xC80u * 8u) return;
  GetZoneBits()[zone_map / 8] |= (1U << (zone_map % 8));
}

// The highest level that the player can reach, for 0 to 8 badges.
constexpr u8 kLevelCaps[] = {17, 19, 28, 38, 42, 50, 62, 67, 80};

/// Battle::sync_team_hp: the Pokemon of the first team that were alive in this
/// battle. A Pokemon that was already fainted at the start does not count.
const Pokemon* alive_pokemon[kLevelUpSlots] = {};

void ForgetAlivePokemon() {
  for (auto& pokemon : alive_pokemon) pokemon = nullptr;
}

/// true: a Pokemon of `team` that was alive is now fainted. The game changes
/// the order of the team, thus the list keeps the Pokemon, not the places.
bool HasNewFaint(const Team& team) {
  bool has_new_faint = false;
  for (u32 i = 0; i < team.count && i < kLevelUpSlots; i++) {
    const Pokemon* pokemon = team.pokemon[i];
    if (pokemon == nullptr) continue;
    u32 place = 0;
    while (place < kLevelUpSlots && alive_pokemon[place] != pokemon &&
           alive_pokemon[place] != nullptr) {
      place++;
    }
    if (place == kLevelUpSlots) continue;
    if (pokemon->hp != 0) {
      alive_pokemon[place] = pokemon;
    } else if (alive_pokemon[place] == pokemon) {
      has_new_faint = true;
    }
  }
  return has_new_faint;
}

/// The offset of the camera of the game in the battle view.
constexpr u32 kViewCameraOffset = 0x1F4;

uptr kept_angle_view = 0; ///< The view that has the kept angle (0: none).
f32 kept_angle = 0.0f;    ///< The field of view that stays.

/// Returns true when a camera mode of the plugin replaces the camera of the
/// game in battle.
bool HasPluginCamera() {
  return overworld::Camera::GetInstance().battle_state !=
         overworld::CameraState::kIdle;
}

/// Keeps the field of view while the camera is one of the plugin: the game
/// cannot zoom. Call it before the update of the view to read the angle, and
/// after it to set the angle again.
void KeepViewAngle(uptr view, bool is_after_update) {
#ifdef GAME_ORAS
  if (!HasPluginCamera()) {
    kept_angle_view = 0;
    return;
  }
  const uptr camera = READ32(view + kViewCameraOffset);
  if (camera == 0) return;
  if (!is_after_update && kept_angle_view != view) {
    kept_angle = core::GameFunction<f32(uptr)>::Call(
        renderer::address::kCameraGetFovY, camera);
    kept_angle_view = view;
  } else if (is_after_update && kept_angle_view == view) {
    core::GameFunction<void(uptr, f32)>::Call(renderer::address::kCameraSetFovY,
                                              camera, kept_angle);
  }
#else
  (void)view;
  (void)is_after_update;
#endif
}

void FaintTeam(Team& team) {
  for (u32 i = 0; i < team.count && i < kLevelUpSlots; i++) {
    if (team.pokemon[i] != nullptr) team.pokemon[i]->hp = 0;
  }
}
} // namespace

void Battle::Initialize() {
  TypeChart::Initialize();
  IdleEffects::Initialize();
  Dynamax::Initialize();
  StatusReaction::Initialize();
  level_up_hook.Install(address::kLevelUp, LevelUpHook, address::kVtable);
  start_mega_evolution_animation_hook.Install(
      address::kStartMegaEvolutionAnimation, StartMegaEvolutionAnimationHook,
      address::kVtable);
  start_entry_animation_hook.Install(address::kStartEntryAnimation,
                                     StartEntryAnimationHook, address::kVtable);
  play_animation_hook.Install(address::kPlayAnimation, PlayAnimationHook,
                              address::kVtable);
  update_view_hook.Install(address::kUpdateView, UpdateViewHook,
                           address::kVtable);
#ifdef GAME_ORAS
  model_hits_camera_hook.Install(address::kPokemonModelHitsCamera,
                                 ModelHitsCameraHook, address::kVtable);
  model_in_front_of_camera_hook.Install(address::kPokemonModelInFrontOfCamera,
                                        ModelInFrontOfCameraHook,
                                        address::kVtable);
  pokemon_model_update_hook.Install(kPokemonModelUpdate, PokemonModelUpdateHook);
#endif
  pokemon_model_settings_hook.Install(pokemon::address::kPokemonModelSettings,
                                      PokemonModelSettingsHook);
  pokemon_model_frame_box_hook.Install(pokemon::address::kPokemonModelFrameBox,
                                       PokemonModelFrameBoxHook);
  check_pokemon_captured_hook.Install(
      pokemon::address::kBattleCheckPokemonCaptured, CheckPokemonCapturedHook,
      address::kVtable);
  update_gauge_hook.Install(address::kUpdateGauge, UpdateGaugeHook,
                            address::kVtable);
  ball_catch_rate_hook.Install(address::kBallCatchRate, BallCatchRateHook,
                               address::kVtable);
}

void Battle::UpdateZone() {
  if (!core::ProcessManager::IsOverworldActive()) return;
  // The manager does not exist in the first frames of the overworld.
  const overworld::MapManager* maps = overworld::MapManager::GetInstanceOrNull();
  if (maps == nullptr) return;
  zone_map = static_cast<u32>(maps->GetMap());
}

void Battle::ApplyPermadeath() {
  if (!GetInstance().permadeath) return;
  savedata::PokemonTeam::GetInstance().ThrowAllDeadPokemons();
}

void Battle::PatchUpdate() {
  auto& feat = GetInstance();
  const bool metronome =
      feat.metronome_only || feat.HasMode(TrainerMode::kMetronomeOnly);
  const bool shared_hp =
      feat.sync_team_hp || feat.HasMode(TrainerMode::kFaintTogether);
  if (!metronome && !shared_hp) return;
  if (!Process::GetInstance().HasManager()) return;

  // Each frame: the other Pokemon must faint before the game asks for the next
  // one.
  if (metronome) {
    for (u32 j = 0; j < 2; j++) {
      for (u32 is_server = 0; is_server < 2; is_server++) {
        Team& team = Manager::GetTeam(is_server != 0, j);
        for (u32 i = 0; i < team.count && i < kLevelUpSlots; i++) {
          if (team.pokemon[i] != nullptr) team.pokemon[i]->SetMetronome();
        }
      }
    }
  }

  if (shared_hp && HasNewFaint(Manager::GetTeam(true, 0))) {
    FaintTeam(Manager::GetTeam(true, 0));
    FaintTeam(Manager::GetTeam(false, 0));
  }
}

void Battle::PatchLoad() {
  MEMORY_SCOPE(sys::address::kMemoryRegionCro, 0xD8000);
  TypeChart::PatchLoad();
  ItemExtension::PatchBattleLoad();
  IdleEffects::OnBattleStart();
  MoveChoreographies::ForgetSpeciesVariants();
  RestCamera::OnBattleStart();
  Dynamax::OnBattleStart();
  Ground::OnBattleStart();
  StatusReaction::PatchLoad();
  ForgetAlivePokemon();
#ifdef GAME_ORAS
  {
    // The Run command. Each word has the instruction of the game when the setting is off.
    const auto& run = GetInstance();
    // Trainer: the branch goes to the test of the trapping abilities, not to the message.
    ARM_BEQ(address::kRunTrainerBranch, run.escape_from_trainers ? 19 : 2);
    // "cmp r0, r0": no trapping ability or move stops the player.
    if (run.always_escape_wild) {
      ARM_CMP_REG(address::kRunTrapCompare, 0, 0);
    } else {
      ARM_CMP(address::kRunTrapCompare, 0, 5);
    }
    // "cmn r0, #1": the chance of running away is never tested.
    if (run.always_escape_wild) {
      ARM_CMN(address::kRunChanceCompare, 0, 1);
    } else {
      ARM_CMP(address::kRunChanceCompare, 0, 0);
    }
  }
#endif

  auto& feat = GetInstance();
  feat.modes = feat.next_modes;
  feat.next_modes = 0;
  if (feat.no_items || feat.HasMode(TrainerMode::kNoBagItems)) {
    WRITE8(address::kMenuEntryHpPp, 2);
    WRITE8(address::kMenuEntryStatus, 2);
    WRITE8(address::kMenuEntryBattle, 2);
  }

  if (feat.same_ratio_for_all_pokeball) {
    // BallCatchRateHook() gives the same rate to all the balls.
    ARM_NOP(address::kMasterBallCheck);
    ARM_NO_COND(address::kMasterBallBranch);
  }

  if (feat.no_shader) {
    ARM_RET(renderer::address::kApplyShader);
    ARM_RET(renderer::address::kApplyShader2);
  }

  // Only the limits go away: a Pokemon still needs its Mega Stone.
  if (feat.no_mega_restriction) {
    ARM_NOP(address::kMegaUsedByOpponent);
    // r0 = 0: no Mega Evolution was used.
    ARM_MOV(address::kMegaButtonUsedCall, 0, 0);

    if (feat.several_megas_per_turn) {
      ARM_NOP(address::kMegaChosenThisTurn);
      ARM_NOP(address::kMegaButtonTurnBranch);
    }
  }
}

bool Battle::CheckPokemonCapturedHook(u32 p0, u32 p1, u32 p2, u32 p3, u32 p4,
                                      u32 p5) {
  auto& feat = GetInstance();
  u8* battle_type = (u8*)(READ32(READ32(p1 + 4) + 0x10));
  const u8 original_type = *battle_type;
  if ((feat.is_capture_allowed != nullptr && !feat.is_capture_allowed()) ||
      (feat.one_catch_per_zone && IsZoneCaught())) {
    *battle_type = 1;
  }
  bool result = check_pokemon_captured_hook(p0, p1, p2, p3, p4, p5);
  if (result) {
    if (feat.one_catch_per_zone) SetZoneCaught();
    feat.on_captured.Emit();
  } else {
    *battle_type = original_type;
  }

  return result;
}

Color8 Battle::LerpColor(Color8 a, Color8 b, f32 t) {
  Color8 c;
  c.r = a.r + (u8)((f32)(b.r - a.r) * t);
  c.g = a.g + (u8)((f32)(b.g - a.g) * t);
  c.b = a.b + (u8)((f32)(b.b - a.b) * t);
  c.a = 255;
  return c;
}

Color8 Battle::GetHpGaugeColor(f32 ratio) {
  if (ratio < 0.0f) ratio = 0.0f;
  if (ratio > 1.0f) ratio = 1.0f;

  Color8 magenta = {255, 0, 180, 255};
  Color8 red = {255, 0, 60, 255};
  Color8 orange = {255, 100, 0, 255};
  Color8 yellow = {255, 230, 0, 255};
  Color8 green = {0, 255, 90, 255};
  Color8 cyan = {0, 230, 255, 255};

  if (ratio < 0.2f) {
    return LerpColor(magenta, red, ratio / 0.2f);
  } else if (ratio < 0.4f) {
    return LerpColor(red, orange, (ratio - 0.2f) / 0.2f);
  } else if (ratio < 0.6f) {
    return LerpColor(orange, yellow, (ratio - 0.4f) / 0.2f);
  } else if (ratio < 0.8f) {
    return LerpColor(yellow, green, (ratio - 0.6f) / 0.2f);
  } else {
    return LerpColor(green, cyan, (ratio - 0.8f) / 0.2f);
  }
}

void Battle::UpdateGaugeHook(uptr gauge, u16 max_hp, u32 new_hp) {
  update_gauge_hook(gauge, max_hp, new_hp);
  if (!GetInstance().hp_gradient) return;
  uptr res = core::GameFunction<uptr(uptr)>::Call(
      address::kGetHpGaugePane, READ32(gauge + 48));

  f32 ratio = (max_hp > 0) ? (f32)new_hp / (f32)max_hp : 0.0f;
  Color8 color = GetHpGaugeColor(ratio);

  WRITE32(res + 16, color.GetRaw());
}

void Battle::UpdateViewHook(uptr self) {
  // The camera of the game does not zoom or move: with the setting, and while
  // Dynamax lasts.
  if (kCameraOffset != 0 &&
      (GetInstance().fixed_camera || Dynamax::IsActive())) {
    u32* camera = *(u32**)(self + kCameraOffset);
    camera[4] = 0; ///< Do not use the split view.
    camera[5] = 0x7FFFFFFF; ///< Disable the camera animation.
  }

  IdleEffects::Update(self);
  RestCamera::Update();
  Dynamax::Update(self);
  KeepViewAngle(self, false);
  update_view_hook(self);
  KeepViewAngle(self, true);
  Dynamax::AfterUpdate(self);
  Ground::Update(self);
}

bool Battle::ModelHitsCameraHook(uptr model, const Vec3* position, f32 near) {
  // The game hides this Pokémon for its own camera, which is not on the screen.
  if (HasPluginCamera()) return false;
  return model_hits_camera_hook(model, position, near);
}

bool Battle::ModelInFrontOfCameraHook(uptr model) {
  if (HasPluginCamera()) return true;
  return model_in_front_of_camera_hook(model);
}

void Battle::PokemonModelSettingsHook(uptr model, uptr p0, uptr p1) {
  // The game calls this function (0x46F950) for a Pokémon whose model was never created (for example
  // in the PC box): the game then reads the model at +0x1D0 and crashes. Without the model, do nothing.
  if (model == 0 || READ32(model + kModelPointerOffset) == 0) return;
  pokemon_model_settings_hook(model, p0, p1);
  Ground::OnModelSettings(model);
  if (!GetInstance().fix_pokemon_size) return;

  WRITE32(model + kModelShownHeightOffset, READ32(model + kModelRealHeightOffset));
  WRITE32(model + kModelShownScaleOffset, 0x3F800000);
}

bool Battle::PokemonModelFrameBoxHook(f32* box, uptr model, f32 yaw,
                                      bool is_on_ground) {
  const bool has_box =
      pokemon_model_frame_box_hook(box, model, yaw, is_on_ground);
  if (!has_box || model == 0 || !GetInstance().fix_pokemon_size) {
    return has_box;
  }
  // The screen fits the box in its frame, so all the Pokémon look the same
  // size. A box that is too big for a small Pokémon makes it smaller.
  s32 height = static_cast<s32>(READ32(model + kModelRealHeightOffset));
  if (height >= kFullFrameHeight) return has_box;
  const s32 smallest = kFullFrameHeight * kSmallestFramePart / 100;
  if (height < smallest) height = smallest;
  const f32 factor =
      static_cast<f32>(kFullFrameHeight) / static_cast<f32>(height);
  // The box is two corners: x, y, z of the lowest one, then of the highest one.
  box[0] *= factor;
  box[3] *= factor;
  box[4] = box[1] + (box[4] - box[1]) * factor;
  return has_box;
}

void Battle::PlayAnimationHook(uptr view_manager, u16 id) {
  if (id == kShinyAnimationId && GetInstance().no_shiny_animation) return;
  IdleEffects::OnChoreographyStart();
  return play_animation_hook(view_manager, id);
}

void Battle::StartEntryAnimationHook(void* p0, EntryAnimationData* data) {
  auto& config = GetInstance();
  // Only a setting that is not the one of the game changes the data: the
  // game chooses the rest for each battle.
  if (config.encounter_animation != AnimationLength::kGame) {
    data->is_long_encounter_animation =
        config.encounter_animation == AnimationLength::kLong;
  }
  if (config.show_enemy_pov) data->use_trainer_pov = false;
  if (config.show_fade_in) data->show_fade_in = true;
  if (config.no_pokeball_animation) data->skip_pokeball_animation = true;
  if (config.no_shiny_animation) data->show_shiny_animation = false;
  if (kHasTrainerVisibilityFlag && config.no_trainer_animation)
    data->dont_show_trainer = true;

  TrainerModelExtension::OnEntryAnimation(data->view, data->trainer_model);
  start_entry_animation_hook(p0, data);
}

void Battle::StartMegaEvolutionAnimationHook(void* view, u8 target,
                                             bool is_long_animation) {
  const AnimationLength length = GetInstance().mega_evolve_animation;
  if (length != AnimationLength::kGame) {
    is_long_animation = length == AnimationLength::kLong;
  }
  start_mega_evolution_animation_hook(view, target, is_long_animation);
}

bool Battle::LevelUpHook(void* self, Team* team,
                         LevelUpData* data) {
  // The game adds the experience of all the opponents into the table, then
  // gives it to the Pokemon.
  const f32 multiplier = GetInstance().exp_multiplier;
  if (multiplier != 1.0f && multiplier >= 0.0f && data != nullptr) {
    for (u32 i = 0; i < kLevelUpSlots; i++) {
      const f32 exp = (f32)data[i].exp * multiplier;
      data[i].exp = exp > 4000000000.0f ? 4000000000u : (u32)exp;
    }
  }
  if (GetInstance().level_caps && data != nullptr && team != nullptr &&
      !savedata::EventTable::GetInstance().Check(EventFlag::kGameFinished)) {
    const u32 badges = savedata::Misc::GetInstance().GetBadgesCount();
    const u32 max_level = kLevelCaps[badges > 8 ? 8 : badges];
    for (u32 i = 0; i < team->count && i < kLevelUpSlots; i++) {
      const Pokemon* pokemon = team->pokemon[i];
      if (pokemon == nullptr) continue;
      const u8 new_level = pokemon::Utils::GetLevelFromExperience(
          pokemon->species, pokemon->form, pokemon->experience + data[i].exp);
      if (new_level >= max_level) data[i].exp = 0;
    }
  }
  return level_up_hook(self, team, data);
}

u32 Battle::BallCatchRateHook(u32 p0, u32 p1, u32 p2, u32 p3, u32 ball,
                              u32 p5) {
  auto& feat = GetInstance();
  u32 rate = feat.same_ratio_for_all_pokeball
                 ? kCatchRateOne
                 : ball_catch_rate_hook(p0, p1, p2, p3, ball, p5);
  if (feat.catch_multiplier != 1.0f && feat.catch_multiplier >= 0.0f) {
    rate = (u32)((f32)rate * feat.catch_multiplier);
  }
  return rate;
}
} // namespace battle