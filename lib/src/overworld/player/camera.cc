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
 * @file camera.cc
 * @brief The camera modes of the plugin: free camera, first-person view...
 *
 * The declarations are in overworld/patch/player/camera.h.
 */

#include "overworld/patch/player/camera.h"
#include "battle/native/graphics.h"

#include <cmath>
#include "battle/native/manager.h"
#include "battle/patch/dynamax.h"
#include "core/hook.h"
#include "core/native/process_manager.h"
#include "overworld/constant/facing.h"
#include "overworld/native/model_manager.h"
#include "overworld/native/renderer.h"
#include "system/native/controller.h"
#include "battle/address.h"
#include "overworld/address.h"
#include "renderer/address.h"

namespace overworld {

namespace {
core::Hook<u32(StereoCamera*, bool)> update_matrices_hook;
core::Hook<Mtx34*(Mtx34*, Vec3*, Vec3*, Vec3*)> update_look_at_hook;
core::Hook<u32(uptr, Vec3*, f32*, Facing*, u8*)> get_player_movement_hook;
core::Hook<void(StereoCamera*, const Vec3*)> set_position_hook;
core::Hook<void(StereoCamera*, const Vec3*)> set_target_hook;
} // namespace

void Camera::Initialize() {
  update_matrices_hook.Install(renderer::address::kStereoCameraUpdateMatrices,
                               UpdateMatricesHook);
  update_look_at_hook.Install(renderer::address::kStereoCameraUpdateLookAt,
                              UpdateLookAtHook);
  get_player_movement_hook.Install(address::kGetPlayerMovement,
                                   GetPlayerMovement, address::kVtable);
  set_position_hook.Install(renderer::address::kCameraSetPosition,
                            SetPositionHook);
  set_target_hook.Install(renderer::address::kCameraSetTarget, SetTargetHook);
}

bool Camera::IsOverworldCamera(StereoCamera* camera) {
  if (camera == nullptr ||
      !core::ProcessManager::GetInstance().IsCurrentProcess(address::kVtable)) {
    return false;
  }
  auto* renderer = Renderer::GetInstance();
  return renderer != nullptr && renderer->GetStereoCamera() == camera;
}

Vec3 Camera::GetFreeTarget() const {
  return {pos.x + std::cos(rot.y) * std::cos(rot.x),
          pos.y + std::sin(rot.x),
          pos.z + std::sin(rot.y) * std::cos(rot.x)};
}

void Camera::SetPositionHook(StereoCamera* camera, const Vec3* position) {
  auto& ctx = GetInstance();
  // The first frame of the free camera sets `pos`: the camera of the game
  // must stay as it is until then.
  if (ctx.overworld_state == CameraState::kFree &&
      ctx.overworld_old_state == CameraState::kFree &&
      IsOverworldCamera(camera)) {
    ctx.game_position = *position;
    ctx.game_camera = camera;
    ctx.has_game_camera = true;
    set_position_hook(camera, &ctx.pos);
    return;
  }
  set_position_hook(camera, position);
}

void Camera::SetTargetHook(StereoCamera* camera, const Vec3* target) {
  auto& ctx = GetInstance();
  if (ctx.overworld_state == CameraState::kFree &&
      ctx.overworld_old_state == CameraState::kFree &&
      IsOverworldCamera(camera)) {
    ctx.game_target = *target;
    ctx.game_camera = camera;
    ctx.has_game_camera = true;
    const Vec3 free_target = ctx.GetFreeTarget();
    set_target_hook(camera, &free_target);
    return;
  }
  set_target_hook(camera, target);
}

u32 Camera::GetPlayerMovement(uptr self, Vec3* dir_vec, f32* speed,
                              Facing* dir, u8* x) {
  u32 result = get_player_movement_hook(self, dir_vec, speed, dir, x);

  auto& ctx = GetInstance();
  if (ctx.overworld_state != CameraState::kFpv) return result;

  auto& player = ModelManager::GetInstance().GetPlayer();
  auto& controller = sys::Controller::GetInstance();

  if (controller.IsKeyPressed(Key::kL)) {
    if (player.facing_direction.x == 1.0f && player.facing_direction.z == 0.0f) {
      player.facing_direction.x = 0.0f;
      player.facing_direction.z = 1.0f;
    } else if (player.facing_direction.x == -1.0f && player.facing_direction.z == 0.0f) {
      player.facing_direction.x = 0.0f;
      player.facing_direction.z = -1.0f;
    } else if (player.facing_direction.x == 0.0f && player.facing_direction.z == 1.0f) {
      player.facing_direction.x = -1.0f;
      player.facing_direction.z = 0.0f;
    } else if (player.facing_direction.x == 0.0f && player.facing_direction.z == -1.0f) {
      player.facing_direction.x = 1.0f;
      player.facing_direction.z = 0.0f;
    }
  }
  if (controller.IsKeyPressed(Key::kR)) {
    if (player.facing_direction.x == 1.0f && player.facing_direction.z == 0.0f) {
      player.facing_direction.x = 0.0f;
      player.facing_direction.z = -1.0f;
    } else if (player.facing_direction.x == -1.0f && player.facing_direction.z == 0.0f) {
      player.facing_direction.x = 0.0f;
      player.facing_direction.z = 1.0f;
    } else if (player.facing_direction.x == 0.0f && player.facing_direction.z == 1.0f) {
      player.facing_direction.x = 1.0f;
      player.facing_direction.z = 0.0f;
    } else if (player.facing_direction.x == 0.0f && player.facing_direction.z == -1.0f) {
      player.facing_direction.x = -1.0f;
      player.facing_direction.z = 0.0f;
    }
  }

  if (*dir == Facing::kUp) {
    if (player.facing_direction.x > 0.0f) {
      *dir = Facing::kRight;
      dir_vec->x = 1.0f;
      dir_vec->z = 0.0f;
    } else if (player.facing_direction.x < 0.0f) {
      *dir = Facing::kLeft;
      dir_vec->x = -1.0f;
      dir_vec->z = 0.0f;
    } else if (player.facing_direction.z > 0.0f) {
      *dir = Facing::kDown;
      dir_vec->x = 0.0f;
      dir_vec->z = -1.0f;
    } else if (player.facing_direction.z < 0.0f) {
      *dir = Facing::kUp;
      dir_vec->x = 0.0f;
      dir_vec->z = 1.0f;
    }
  } else {
    *dir = Facing::kInvalid;
    dir_vec->x = 0.0f;
    dir_vec->z = 0.0f;
  }

  return result;
}

u32 Camera::UpdateMatricesHook(StereoCamera* stereo_camera,
                              bool update) {
  auto& ctx = GetInstance();
  auto& process_manager = core::ProcessManager::GetInstance();

  if (process_manager.IsCurrentProcess(address::kVtable)) {
    auto* renderer = Renderer::GetInstance();
    if (renderer != nullptr && renderer->GetStereoCamera() == stereo_camera) {
      ctx.is_updating_camera = true;
      ctx.active_context = CameraContext::kOverworld;
    }
  } else if (process_manager.IsCurrentProcess(battle::address::kVtable)) {
    ctx.is_updating_camera = true;
    ctx.active_context = CameraContext::kBattle;
  }

  return update_matrices_hook(stereo_camera, update);
}

Mtx34* Camera::UpdateLookAtHook(Mtx34* output, Vec3* pos, Vec3* up,
                               Vec3* target) {
  auto& ctx = GetInstance();
  if (!ctx.is_updating_camera) {
    return update_look_at_hook(output, pos, up, target);
  }
  ctx.is_updating_camera = false;

  bool is_battle = (ctx.active_context == CameraContext::kBattle);
  CameraState& state = is_battle ? ctx.battle_state : ctx.overworld_state;
  CameraState& old_state =
      is_battle ? ctx.battle_old_state : ctx.overworld_old_state;

  if (state != old_state) {
    // The free camera stops: the camera of the game gets back what the game
    // wanted. Without this it would stay at the place of the free camera
    // until the game moves its camera.
    if (!is_battle && old_state == CameraState::kFree && ctx.has_game_camera &&
        IsOverworldCamera(ctx.game_camera)) {
      set_position_hook(ctx.game_camera, &ctx.game_position);
      set_target_hook(ctx.game_camera, &ctx.game_target);
    }
    if (!is_battle && old_state == CameraState::kFree) {
      ctx.has_game_camera = false;
    }
    if (state == CameraState::kFree) {
      ctx.pos = *pos;
      f32 dx = target->x - pos->x;
      f32 dy = target->y - pos->y;
      f32 dz = target->z - pos->z;
      f32 dist = std::sqrt(dx * dx + dy * dy + dz * dz);

      ctx.rot.y = std::atan2(dz, dx);
      ctx.rot.x = (dist > 0.0001f) ? std::asin(dy / dist) : 0.0f;
    }
    old_state = state;
  }

  Vec3 target_pos;
  Vec3 facing;
  if (is_battle) {
    auto& model = battle::Manager::GetInstance().GetGraphics().
        GetPokemonModel(ctx.battle_target_pokemon_slot);
    target_pos = model.position;
    facing = {std::sin(model.rotation.y), 0.0f, std::cos(model.rotation.y)};
  } else {
    auto& player = ModelManager::GetInstance().GetPlayer();
    target_pos = player.draw_pos;
    facing = player.facing_direction;
  }

  switch (state) {
    case CameraState::kRotate:
      *target = target_pos;
      *up = {0.0f, 1.0f, 0.0f};
      pos->x = target->x + ctx.radius * std::cos(ctx.theta);
      pos->z = target->z + ctx.radius * std::sin(ctx.theta);
      pos->y = target->y + ctx.height;
      ctx.theta += ctx.theta_speed;
      break;

    case CameraState::kTop:
      *target = target_pos;
      *up = {0.0f, 0.0f, -1.0f};
      pos->x = target->x;
      pos->z = target->z;
      pos->y = target->y + 300.0f;
      break;

    case CameraState::kFree: {
      *pos = ctx.pos;
      *target = ctx.GetFreeTarget();
      *up = {0.0f, 1.0f, 0.0f};
      break;
    }

    case CameraState::kFpv: {
      Vec3 dir = facing;
      f32 len = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
      if (len > 0.0001f) {
        dir.x /= len;
        dir.z /= len;
      }

      pos->x = target_pos.x - (dir.x * ctx.fpv_offset);
      pos->y = target_pos.y + ctx.fpv_height;
      pos->z = target_pos.z - (dir.z * ctx.fpv_offset);

      *target = {
          pos->x + dir.x,
          pos->y,
          pos->z + dir.z
      };
      *up = {0.0f, 1.0f, 0.0f};
      break;
    }

    case CameraState::kTps: {
      Vec3 dir = facing;
      f32 len = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
      if (len > 0.0f) {
        dir.x /= len;
        dir.z /= len;
      }

      pos->x = target_pos.x - (dir.x * ctx.tps_dist) +
               (-dir.z * ctx.tps_offset);
      pos->y = target_pos.y + ctx.tps_height;
      pos->z = target_pos.z - (dir.z * ctx.tps_dist) +
               (dir.x * ctx.tps_offset);

      *target = {
          target_pos.x, target_pos.y + ctx.tps_height,
          target_pos.z
      };
      *up = {0.0f, 1.0f, 0.0f};
      break;
    }

    case CameraState::kIdle:
    default:
      if (is_battle) battle::Dynamax::ModifyCamera(pos, up, target);
      break;
  }

  return update_look_at_hook(output, pos, up, target);
}

} // namespace overworld
