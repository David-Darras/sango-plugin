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
 * @file model_filter.h
 * @brief Applies color filters to the 3D Pokémon models.
 */

#pragma once

#include <type_traits>

#include "common.h"
#include "core/color.h"
#include "renderer/constant/texture_filter.h"
#include "renderer/native/particle.h"

namespace renderer {
struct H3dModel;

/// The settings of renderer::ModelFilter.
struct ModelFilterSettings {
  TextureFilter filter = TextureFilter::kNormal; ///< The Pokémon.
  /// The trainers of a battle.
  TextureFilter trainer_filter = TextureFilter::kNormal;
  /// The platforms and the environment of a battle.
  TextureFilter environment_filter = TextureFilter::kNormal;
  /// The overworld: the map and the buildings.
  TextureFilter map_filter = TextureFilter::kNormal;
  /// The overworld: the player and the characters.
  TextureFilter character_filter = TextureFilter::kNormal;
};
static_assert(std::is_standard_layout<ModelFilterSettings>::value,
              "ModelFilterSettings must have standard layout");

/// Applies a color filter to the 3D Pokémon models: in battle, and in the
/// menus of the game (the party, the PC, the Pokédex...).
struct ModelFilter : public ModelFilterSettings {
  MAKE_SINGLETON(ModelFilter)

  static void Initialize();
  /// Called at each frame: puts the filter on the Pokémon of a battle. The game
  /// adds them to the scene only once, so a new filter, or a filter that moves,
  /// would not show without it.
  static void Update();
  static void UpdateOverworld();
  /// Called when the game removes a model from the scene.
  static void OnModelRemoved(const H3dModel* model);
  /// Gives the filter of a model, and returns false when the model has none:
  /// it is not one that the filters change.
  static bool FilterOf(const H3dModel* model, TextureFilter& filter);
  static bool IsInBattle();
  static bool IsInOverworld();
  static bool IsBattlePokemonModel(const H3dModel* h3d_model);
  static bool IsBattleTrainerModel(const H3dModel* h3d_model);
  static bool IsBattlePlatformModel(const H3dModel* h3d_model);
  static bool IsBattleEnvironmentModel(const H3dModel* h3d_model);
  static void OnParticleCreate(Particle* self, uptr heap_alloc,
                               uptr device_alloc, uptr resource, uptr desc);
  static void OnResourceAttachBufferAndSetup(uptr self, uptr allocator,
                                             uptr p_buff, uptr desc,
                                             u32 flag_a, u32 flag_b);
  static void UpdateH3dModel(H3dModel* h3d_model);
  /// Hook: a color constant of a material of a model changes.
  static void OnSetColorConstant(H3dModel* h3d_model, s32 material, s32 no,
                                 const Color& color);
  static bool AddH3dModel(uptr scene, H3dModel* model, u32 idx);
};
} // namespace renderer
