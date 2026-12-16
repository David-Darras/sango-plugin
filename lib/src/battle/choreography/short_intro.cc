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
 * @file short_intro.cc
 * @brief A short start of the battles against a trainer.
 */

#include "battle/patch/choreography/short_intro.h"

#include <algorithm>

#include "battle/patch/battle.h"
#include "battle/patch/choreography/move_choreography.h"

namespace battle {
namespace {

using Kind = ChoreographyStepKind;

/// The choreography files of the start of a trainer battle (first and last),
/// ORAS: the trainers with a 3D model, then the trainers with pictures, the
/// Gym Leaders, the Elite Four and the teams.
constexpr u32 kModelFiles[2] = {793, 810};
constexpr u32 kPictureFiles[2] = {842, 860};

/// The most steps of an intro.
constexpr u32 kMaxSteps = 512;
/// The most Poke Balls of an intro.
constexpr u32 kMaxBalls = 24;

/// The life of a Poke Ball: from its step "spawn" to its step "remove" in the
/// list.
struct Life {
  u16 group;
  u16 first;
  u16 last;
};

Life balls[kMaxBalls];
bool is_removed[kMaxSteps];
s32 moments[2 * kMaxSteps];

/// A step that only marks a part of the list: it does nothing in the game.
bool IsMark(Kind kind) {
  switch (kind) {
    case Kind::kSectionPokemon:
    case Kind::kSectionCamera:
    case Kind::kSectionEffect:
    case Kind::kSectionModel:
    case Kind::kSectionSound:
    case Kind::kSectionDisplay:
    case Kind::kSectionBackdrop:
    case Kind::kSectionDebris:
    case Kind::kSectionSpecial:
    case Kind::kSectionTrainer:
    case Kind::kSectionOverlay:
    case Kind::kSectionContest:
    case Kind::kSectionTest:
    case Kind::kSectionLegacy:
    case Kind::kPlaceholder:
    case Kind::kNote:
      return true;
    default:
      return false;
  }
}

/// A step that the start of a battle needs: the messages and their waits, the
/// trainer, the Pokemon and their health bars, the fades and the plain sounds.
/// The Poke Balls are apart (see IsModelStep).
bool IsNeeded(Kind kind) {
  switch (kind) {
    case Kind::kMessageShow:
    case Kind::kMessageDismiss:
    case Kind::kWaitForAnimation:
    case Kind::kTrainerTeleport:
    case Kind::kTrainerTurn:
    case Kind::kTrainerTurnToPokemon:
    case Kind::kTrainerShow:
    case Kind::kTrainerPlayPose:
    case Kind::kTrainerPoseSpeed:
    case Kind::kTrainerShowBallGauge:
    case Kind::kTrainerTint:
    case Kind::kPokemonShow:
    case Kind::kHealthBarShowAll:
    case Kind::kScreenFadeIn:
    case Kind::kScreenFadeOut:
    case Kind::kCameraRestore:
    case Kind::kSoundPlay:
    case Kind::kSoundVolume:
    case Kind::kSoundPitch:
    case Kind::kSoundPlayCry:
    case Kind::kSoundPlayCryQuad:
    case Kind::kModelLightDirection:
    case Kind::kModelBallLightDirection:
      return true;
    default:
      return IsMark(kind);
  }
}

/// A step that acts on a model.
bool IsModelStep(Kind kind) {
  switch (kind) {
    case Kind::kModelSpawnBall:
    case Kind::kModelTeleport:
    case Kind::kModelShift:
    case Kind::kModelGlideToPokemon:
    case Kind::kModelGlideToPokemonRotated:
    case Kind::kModelGlideToFieldPoint:
    case Kind::kModelOrbitPokemon:
    case Kind::kModelTurn:
    case Kind::kModelTurnToPokemon:
    case Kind::kModelResize:
    case Kind::kModelShow:
    case Kind::kModelStickToModel:
    case Kind::kModelFollowPokemon:
    case Kind::kModelAutoSpin:
    case Kind::kModelTint:
    case Kind::kModelPlayMotion:
    case Kind::kModelSwitchMotion:
    case Kind::kModelPlayTextureAnimation:
    case Kind::kModelPlayVisibilityAnimation:
    case Kind::kModelPlayShaderAnimation:
    case Kind::kModelMotionSpeed:
    case Kind::kModelStopShake:
    case Kind::kModelShake:
    case Kind::kModelReplaceTexture:
    case Kind::kModelGlideToPokemonQuad:
    case Kind::kModelRemove:
    case Kind::kModelResetSize:
    case Kind::kModelArc:
      return true;
    default:
      return false;
  }
}

/// Finds the lives of the Poke Balls. Returns their number. A ball lives until
/// its step "remove", or until another model takes its group.
u32 FindBalls(MoveChoreography& choreography, u32 count) {
  u32 found = 0;
  for (u32 i = 0; i < count && found < kMaxBalls; i++) {
    const ChoreographyStep step = choreography.StepAt(i);
    if (step.kind() != Kind::kModelSpawnBall) continue;
    Life life = {step.group(), static_cast<u16>(i),
                 static_cast<u16>(count - 1)};
    for (u32 after = i + 1; after < count; after++) {
      const ChoreographyStep other = choreography.StepAt(after);
      if (other.group() != life.group) continue;
      if (other.kind() == Kind::kModelRemove) {
        life.last = static_cast<u16>(after);
        break;
      }
      if (other.kind() == Kind::kModelSpawn) {
        life.last = static_cast<u16>(after - 1);
        break;
      }
    }
    balls[found++] = life;
  }
  return found;
}

/// Removes the steps that the start of a battle does not need: the VS screen,
/// its models and effects, and the movements of the camera.
void RemoveDecorations(MoveChoreography& choreography) {
  const u32 count = std::min<u32>(choreography.step_count(), kMaxSteps);
  const u32 ball_count = FindBalls(choreography, count);
  for (u32 i = 0; i < count; i++) {
    const ChoreographyStep step = choreography.StepAt(i);
    const Kind kind = step.kind();
    bool keep = IsNeeded(kind);
    for (u32 ball = 0; ball < ball_count && !keep; ball++) {
      keep = IsModelStep(kind) && step.group() == balls[ball].group &&
             i >= balls[ball].first && i <= balls[ball].last;
    }
    is_removed[i] = !keep;
  }
  // From the end: the places of the steps before stay.
  for (u32 i = count; i > 0; i--) {
    if (is_removed[i - 1]) choreography.Remove(choreography.StepAt(i - 1));
  }
}

/// Gives the new place of a moment: `moments` has the old ones in order, and
/// each gap longer than kMaxGap frames becomes kMaxGap frames.
s32 NewFrame(s32 frame, u32 count) {
  s32 old_before = 0;
  s32 new_before = 0;
  for (u32 i = 0; i < count && moments[i] <= frame; i++) {
    new_before += std::min(moments[i] - old_before,
                           ShortTrainerIntro::kMaxGap);
    old_before = moments[i];
  }
  return new_before +
         std::min(frame - old_before, ShortTrainerIntro::kMaxGap);
}

/// Removes the empty time between the moments of the steps. The order of the
/// steps stays. The marks have no moment: they go with the other steps.
void RemoveEmptyTime(MoveChoreography& choreography) {
  const u32 count = std::min<u32>(choreography.step_count(), kMaxSteps);
  u32 moment_count = 0;
  for (u32 i = 0; i < count; i++) {
    const ChoreographyStep step = choreography.StepAt(i);
    if (IsMark(step.kind())) continue;
    moments[moment_count++] = step.start_frame();
    moments[moment_count++] = step.end_frame();
  }
  if (moment_count == 0) return;
  std::sort(moments, moments + moment_count);
  moment_count = static_cast<u32>(
      std::unique(moments, moments + moment_count) - moments);
  const s32 length = NewFrame(moments[moment_count - 1], moment_count);
  for (u32 i = 0; i < count; i++) {
    ChoreographyStep step = choreography.StepAt(i);
    const s32 start = std::min(NewFrame(step.start_frame(), moment_count),
                               length);
    const s32 end = std::min(NewFrame(step.end_frame(), moment_count), length);
    step.SetStartFrame(start);
    step.SetEndFrame(end);
  }
  choreography.SetDuration(length);
}

} // namespace

bool ShortTrainerIntro::Owns(u32 file_id) {
#ifdef GAME_ORAS
  if (!Battle::GetInstance().short_trainer_intro) return false;
  return (file_id >= kModelFiles[0] && file_id <= kModelFiles[1]) ||
         (file_id >= kPictureFiles[0] && file_id <= kPictureFiles[1]);
#else
  (void)file_id;
  return false;
#endif
}

void ShortTrainerIntro::Apply(MoveChoreography& choreography) {
  RemoveDecorations(choreography);
  RemoveEmptyTime(choreography);
}

} // namespace battle
