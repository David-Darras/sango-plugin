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
 * @file player_show.h
 * @brief Makes the player play a motion or an effect, from the menu.
 */

#pragma once

#include "common.h"
#include "overworld/constant/action_command.h"
#include "script/patch/context.h"

namespace overworld {

/// An effect that the player can play. The order is the order of the names in
/// the menu (see page_player.cc).
enum class PlayerEffect : u8 {
  kExclamationMark,
  kExclamationMarkWithSound,
  kQuestionMark,
  kQuestionMarkWithSound,
  kRedOrb,
  kBlueOrb,
  kMegaBangle,
  kCut,
  kRockSmash,
  kWallSmash,
  kDig,
  kEscapeRope,
  kTeleport,
  kFlash,
  kWaterfall,
  kCount,
};

/**
 * @brief Makes the player play a motion or an effect.
 *
 * The functions close nothing: call them after the menu closes. They start a
 * script of the library that runs the motion or the effect, like a script of
 * the game. ORAS only: X and Y do nothing.
 */
class PlayerShow {
  MAKE_SINGLETON(PlayerShow)

public:
  static void Initialize();

  /// Returns true when the game can play the motions and the effects.
  static bool IsAvailable();

  /// Returns true from the start of a motion or an effect until it ends. A new
  /// one does not start in this time.
  static bool IsBusy() { return GetInstance().is_busy_; }

  /// Plays one movement of the player (a bow, a happy jump...).
  static void PlayMotion(ActionCommand motion);

  /// Plays one effect (the exclamation mark, the Red Orb...).
  static void PlayEffect(PlayerEffect effect);

  /// Starts the script of the library with this id, as an event of the game.
  /// Use it after the menu closes. ORAS only: X and Y do nothing.
  static void StartScript(ScriptId id);

private:
  static void Run(script::Context& script);
  static void Start();
  static void RunEffect(script::Context& script, PlayerEffect effect);
  static void WaitUntil(script::Context& script, const c8* native);
  static void Animate(script::Context& script, ActionCommand command);

  bool is_effect_ = false;
  bool is_busy_ = false;
  ActionCommand motion_ = ActionCommand::kNone;
  PlayerEffect effect_ = PlayerEffect::kExclamationMark;
};
} // namespace overworld
