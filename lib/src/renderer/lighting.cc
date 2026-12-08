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
 * @file lighting.cc
 * @brief Changes the lights and the outlines of the 3D models.
 *
 * The declarations are in renderer/patch/lighting.h.
 */

#include "renderer/patch/lighting.h"

#include "battle/patch/dynamax.h"
#include "core/hook.h"
#include "renderer/address.h"

namespace renderer {

namespace {
core::Hook<void(void*, f32, f32, f32)> change_outline_scale_hook;
core::Hook<void(void*, Color*)> change_ambient_light_color_hook;
core::Hook<void(void*, Color*)> change_diffuse_light_color_hook;
/// The last light of the game and the object that the game gave with it: they
/// give the light back at once when a setting stops.
void* ambient_manager = nullptr;
void* diffuse_manager = nullptr;
Color game_ambient = Color(1, 1, 1, 1);
Color game_diffuse = Color(1, 1, 1, 1);

/// Where the outline object of the game keeps its kind of outline.
constexpr u32 kOutlineKindOffset = 0x1D0;
/// The two kinds that use the depth of the picture. The overworld and its
/// event scenes use them. Another width than 1 erases these outlines.
constexpr u8 kInsideOutline = 4;
constexpr u8 kDoubleOutline = 5;
constexpr f32 kGameOutlineWidth = 1.0f;
} // namespace

void Lighting::ResetAmbient() {
  use_ambient_light = false;
  if (ambient_manager != nullptr) {
    ambient_color = game_ambient;
    change_ambient_light_color_hook(ambient_manager, &ambient_color);
  }
}

void Lighting::ResetDiffuse() {
  use_diffuse_light = false;
  if (diffuse_manager != nullptr) {
    diffuse_color = game_diffuse;
    change_diffuse_light_color_hook(diffuse_manager, &diffuse_color);
  }
}

void Lighting::Initialize() {
  change_outline_scale_hook.Install(address::kChangeOutlineScale,
                                    ChangeOutlineScaleHook);
  change_ambient_light_color_hook.Install(address::kChangeAmbientLightColor,
                                          ChangeAmbientLightColorHook);
  change_diffuse_light_color_hook.Install(address::kChangeDiffuseLightColor,
                                          ChangeDiffuseLightColorHook);
}

void Lighting::ChangeOutlineScaleHook(void* outline_manager, f32 screen_width,
                                  f32 screen_height, f32 scale) {
  auto& ctx = GetInstance();
  static bool had_color = false;
  auto set_color = (void (*)(void*, f32, f32, f32, f32))address::kChangeOutlineColor;

  const bool has_color = ctx.use_outline && ctx.use_outline_color;
  if (has_color) {
    set_color(outline_manager, ctx.outline_color.r, ctx.outline_color.g,
              ctx.outline_color.b, ctx.outline_color.a);
  } else if (had_color) {
    // The black of the game again.
    set_color(outline_manager, 0.0f, 0.0f, 0.0f, 1.0f);
  }
  had_color = has_color;

  // A width of 0 draws no outline. The setting 0 keeps the width of the game.
  f32 width = ctx.outline_scale > 0.0f ? ctx.outline_scale : scale;
  const u8 kind = static_cast<const u8*>(outline_manager)[kOutlineKindOffset];
  if (kind == kInsideOutline || kind == kDoubleOutline) {
    // Not `scale`: the game can give back a width that this hook changed.
    width = kGameOutlineWidth;
  }
  if (!ctx.use_outline) width = 0.0f;
  change_outline_scale_hook(outline_manager, screen_width, screen_height,
                            width);
}

void Lighting::ChangeAmbientLightColorHook(void* light_manager, Color* color) {
  battle::Dynamax::OnLightChange();
  auto& ctx = GetInstance();
  ambient_manager = light_manager;
  game_ambient = *color;

  if (!ctx.use_ambient_light) {
    ctx.ambient_color = *color;
  }

  change_ambient_light_color_hook(light_manager, &ctx.ambient_color);
}

void Lighting::ChangeDiffuseLightColorHook(void* light_manager, Color* color) {
  battle::Dynamax::OnLightChange();
  auto& ctx = GetInstance();
  diffuse_manager = light_manager;
  game_diffuse = *color;

  if (!ctx.use_diffuse_light) {
    ctx.diffuse_color = *color;
  }

  change_diffuse_light_color_hook(light_manager, &ctx.diffuse_color);
}

} // namespace renderer
