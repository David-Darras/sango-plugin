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

#include "overworld/patch/player/player_show.h"

#include "core/game_function.h"
#include "core/native/game_manager.h"
#include "core/native/process_manager.h"
#include "overworld/address.h"
#include "script/patch/native_script.h"

namespace overworld {
namespace {
// The frames to wait after an effect that has no native to ask whether it is
// over.
constexpr u32 kEffectFrames = 90;
} // namespace

void PlayerShow::Initialize() {
  script::NativeScript::Register(ScriptId::kPlayerShow, Run);
}

bool PlayerShow::IsAvailable() {
  // A script that the game stopped (a map change) never ends: free the lock.
  if (!core::ProcessManager::IsOverworldActive()) GetInstance().is_busy_ = false;
  return address::kStartScript != 0 &&
         core::ProcessManager::IsOverworldActive();
}

void PlayerShow::PlayMotion(ActionCommand motion) {
  if (!IsAvailable() || IsBusy()) return;
  auto& ctx = GetInstance();
  ctx.is_effect_ = false;
  ctx.motion_ = motion;
  Start();
}

void PlayerShow::PlayEffect(PlayerEffect effect) {
  if (!IsAvailable() || IsBusy()) return;
  auto& ctx = GetInstance();
  ctx.is_effect_ = true;
  ctx.effect_ = effect;
  Start();
}

void PlayerShow::Start() {
  GetInstance().is_busy_ = true;
  StartScript(ScriptId::kPlayerShow);
}

void PlayerShow::StartScript(ScriptId id) {
  if (address::kStartScript == 0) return;
  core::GameFunction<void*(core::GameManager*, u32, void*, u32, u32, u32,
                           u32)>::Call(
      address::kStartScript, &core::GameManager::GetInstance(),
      static_cast<u32>(id), nullptr, 0, 0, 0, 0);
}

void PlayerShow::Animate(script::Context& script, ActionCommand command) {
  const script::Step step[] = {{command, Facing::kInvalid, 1}};
  script.Animate(script::kPlayerObject, step, 1);
  script.WaitAnimation(script::kPlayerObject);
}

void PlayerShow::WaitUntil(script::Context& script, const c8* native) {
  while (script.CallNative(native) == 0) script.Yield();
}

void PlayerShow::Run(script::Context& script) {
  auto& ctx = GetInstance();
  if (ctx.is_effect_) {
    RunEffect(script, ctx.effect_);
  } else {
    Animate(script, ctx.motion_);
  }
  ctx.is_busy_ = false;
}

void PlayerShow::RunEffect(script::Context& script, PlayerEffect effect) {
  switch (effect) {
    case PlayerEffect::kExclamationMark:
      Animate(script, ActionCommand::kExclamationMark);
      return;
    case PlayerEffect::kExclamationMarkWithSound:
      Animate(script, ActionCommand::kExclamationMarkWithSound);
      return;
    case PlayerEffect::kQuestionMark:
      Animate(script, ActionCommand::kQuestionMark);
      return;
    case PlayerEffect::kQuestionMarkWithSound:
      Animate(script, ActionCommand::kQuestionMarkWithSound);
      return;
    case PlayerEffect::kRedOrb:
      script.CallNative("BootBallPowerRed");
      WaitUntil(script, "IsBallPowerFinishedRed");
      return;
    case PlayerEffect::kBlueOrb:
      script.CallNative("BootBallPowerBlue");
      WaitUntil(script, "IsBallPowerFinishedBlue");
      return;
    case PlayerEffect::kMegaBangle:
      script.CallNative("BootMegaBangleEffect");
      WaitUntil(script, "IsBootMegaBangleEffectFinished");
      return;
    case PlayerEffect::kCut:
      script.CallNative("CallIaigiriEffect");
      break;
    case PlayerEffect::kRockSmash:
      script.CallNative("CallIwakudakiEffect");
      break;
    case PlayerEffect::kWallSmash:
      script.CallNative("CallKabekudakiEffect");
      break;
    case PlayerEffect::kDig:
      script.CallNative("CallAnawohoruEffect");
      break;
    case PlayerEffect::kEscapeRope:
      script.CallNative("CallAnanukenohimoEffect");
      break;
    case PlayerEffect::kTeleport:
      script.CallNative("CallTeleportEffect");
      break;
    case PlayerEffect::kFlash:
      script.CallNative("CallFlashEffect");
      break;
    case PlayerEffect::kWaterfall:
      script.CallNative("CallTakinoboriEffect");
      break;
    case PlayerEffect::kCount:
      return;
  }
  script.Wait(kEffectFrames);
}
} // namespace overworld
