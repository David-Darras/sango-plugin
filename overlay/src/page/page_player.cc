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
 * @file page_player.cc
 * @brief The menu page of the player: its model, its motions and its effects.
 */

#include "overworld/address.h"
#include "overworld/constant/action_command.h"
#include "overworld/native/model_manager.h"
#include "core/cheat_code_manager.h"
#include "overworld/patch/player/auto_surf.h"
#include "overworld/patch/player/player_cheats.h"
#include "overworld/patch/player/player_show.h"
#include "overworld/patch/player/run_animation.h"
#include "ui/main_application.h"
#include "ui/page/page_common.h"
#include "ui/page/pages.h"

namespace ui {
#ifdef GAME_ORAS
namespace {
const c8* kStepFrames[] = {"1", "2", "3", "4", "5", "6", "7", "8", "12"};

using overworld::ActionCommand;
using overworld::PlayerEffect;

struct Motion {
  const c8* name;
  ActionCommand command;
};

// The movements that end by themselves and leave the player free.
constexpr Motion kMotions[] = {
    {"Bow", ActionCommand::kBow},
    {"Hold Out Hands", ActionCommand::kHoldOutHands},
    {"Pull Toward Oneself", ActionCommand::kPullTowardOneself},
    {"Put In Bag", ActionCommand::kPutInBag},
    {"Take Out Of Bag", ActionCommand::kTakeOutBag},
    {"Talk Gesture", ActionCommand::kTalkGesture},
    {"Get Item", ActionCommand::kGetItem},
    {"Angry", ActionCommand::kAngry},
    {"Happy", ActionCommand::kHappy},
    {"Sad", ActionCommand::kSad},
    {"Surprised", ActionCommand::kSurprised},
    {"Pose", ActionCommand::kPose},
    {"Jump In Place", ActionCommand::kJumpInPlace16Frames},
    {"Walk In Place", ActionCommand::kWalkInPlace16Frames},
    {"Harvest Berries", ActionCommand::kHarvestBerries},
    {"Put On Devon Scope", ActionCommand::kPutOnDevonScope},
};

// The names follow the order of PlayerEffect.
const c8* kEffectNames[] = {
    "Exclamation Mark",
    "Exclamation Mark With Sound",
    "Question Mark",
    "Question Mark With Sound",
    "Red Orb",
    "Blue Orb",
    "Mega Bangle",
    "Cut",
    "Rock Smash",
    "Wall Smash",
    "Dig",
    "Escape Rope",
    "Teleport",
    "Flash",
    "Waterfall",
};
static_assert(SIZE(kEffectNames) ==
                  static_cast<u32>(PlayerEffect::kCount),
              "one name for each effect");

const c8* motion_names[SIZE(kMotions)];
u32 selected_motion = 0;
u32 selected_effect = 0;

void PlaySelectedMotion(void*) {
  overworld::PlayerShow::PlayMotion(kMotions[selected_motion].command);
  MainApplication::GetInstance().ForceClose();
}

void PlaySelectedEffect(void*) {
  overworld::PlayerShow::PlayEffect(static_cast<PlayerEffect>(selected_effect));
  MainApplication::GetInstance().ForceClose();
}
} // namespace
#endif

void LoadPlayerPage(MainApplication& app, void* args) {
  if (app.CheckProcess(overworld::address::kVtable)) return;

  app.AddSection("Skin");
  AddModelEntries(app, overworld::ModelManager::GetInstance().GetPlayer());

  auto& cheats = overworld::PlayerCheats::GetInstance();
  (void)cheats;
  app.AddSection("Movement")
     .Add("Noclip", CheatCodeId::kNoclip)
     .WithDescription("Fly through walls. D-pad moves, R up, L down, "
                      "L + R let go: back to the ground.")
#ifdef GAME_ORAS
     .Add("No Collision", cheats.no_collision)
     .Add("Walk Frames Per Tile", cheats.walk_frames)
     .WithArray(kStepFrames, SIZE(kStepFrames))
     .Add("Run Frames Per Tile", cheats.run_frames)
     .WithArray(kStepFrames, SIZE(kStepFrames))
#endif
     .Add("Auto Surf", overworld::AutoSurf::GetInstance().is_enabled)
     .WithDescription("Surf starts when you walk into water.")
     .Add("Run Animation", overworld::RunAnimation::GetInstance().enabled)
     .WithDescription("Walk animation, faster, for a model with no run "
                      "animation (else T-pose).");

#ifdef GAME_ORAS
  for (u32 i = 0; i < SIZE(kMotions); i++) motion_names[i] = kMotions[i].name;
  app.AddSection("Motion")
     .Add("Motion", selected_motion)
     .WithArray(motion_names, SIZE(motion_names))
     .WithCallback(PlaySelectedMotion)
     .WithDescription("Select a motion with {A}, then press {X}: the menu "
                      "closes and the player plays it.")
     .AddSection("Effect")
     .Add("Effect", selected_effect)
     .WithArray(kEffectNames, SIZE(kEffectNames))
     .WithCallback(PlaySelectedEffect)
     .WithDescription("Select an effect with {A}, then press {X}: the menu "
                      "closes and the player plays it. The effects of the "
                      "moves last about 1.5 seconds.");
#endif
}
} // namespace ui
