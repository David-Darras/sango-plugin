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

#include "overworld/patch/player/game_apps.h"

#include "core/native/process_manager.h"
#include "overworld/patch/player/player_show.h"
#include "script/patch/native_script.h"

namespace overworld {
namespace {
// The frames that the script waits after it asks for a screen: the game
// starts the screen as an event and gives the script back when it ends.
constexpr u32 kStartFrames = 2;
} // namespace

void GameApps::Initialize() {
  script::NativeScript::Register(ScriptId::kGameApps, Run);
}

void GameApps::Open(GameApp app, u32 value) {
  if (!PlayerShow::IsAvailable()) return;
  auto& ctx = GetInstance();
  ctx.app_ = app;
  ctx.value_ = value;
  PlayerShow::StartScript(ScriptId::kGameApps);
}

void GameApps::Run(script::Context& script) {
  auto& ctx = GetInstance();
  switch (ctx.app_) {
    case GameApp::kShopBuy:
      script.CallNative("CallFriendlyShopBuy", ctx.value_);
      break;
    case GameApp::kShopSell:
      script.CallNative("CallFriendlyShopSell");
      break;
    case GameApp::kEggDemo:
      script.CallNative("CallEggDemoEvent", ctx.value_);
      break;
    case GameApp::kRenamePokemon:
      if (ctx.value_ < script.GetPartyCount()) {
        script.InputPartyNickname(ctx.value_);
      }
      break;
    case GameApp::kCaptureDemo:
      script.CallNative("CallCaptureDemo");
      break;
    case GameApp::kHallOfFameDemo:
      script.CallNative("CallDendouDemo");
      break;
    case GameApp::kCount:
      return;
  }
  script.Wait(kStartFrames);
}
} // namespace overworld
