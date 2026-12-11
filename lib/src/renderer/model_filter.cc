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
 * @file model_filter.cc
 * @brief Applies color filters to the 3D Pokémon models.
 *
 * The declarations are in renderer/patch/model_filter.h.
 */

#include "renderer/patch/model_filter.h"
#include "renderer/patch/model_viewer.h"
#include "renderer/patch/texture_editor.h"
#include "battle/patch/effect_style.h"
#include "core/hook.h"
#include "core/native/process_manager.h"
#include "overworld/patch/whos_that_pokemon.h"
#include "renderer/native/h3d_model.h"
#include "battle/native/graphics.h"
#include "renderer/native/particle.h"
#include "renderer/native/scene.h"
#include "battle/address.h"
#include "core/address.h"
#include "renderer/address.h"

namespace renderer {

namespace {
core::Hook<bool(uptr, H3dModel*, u32)> add_h3d_model_hook;
core::Hook<void(Particle*, uptr, uptr, uptr, uptr)> on_particle_create_hook;
core::Hook<void(uptr, uptr, uptr, uptr, u32, u32)> attach_buffer_hook;
core::Hook<void(H3dModel*, s32, s32, const Color&)> set_color_hook;
} // namespace

void ModelFilter::Initialize() {
  add_h3d_model_hook.Install(address::kSceneRegister0, AddH3dModel);
  on_particle_create_hook.Install(address::kParticleCreate, OnParticleCreate);
  attach_buffer_hook.Install(address::kResourceAttachBufferAndSetup,
                             OnResourceAttachBufferAndSetup);
  set_color_hook.Install(address::kH3dModelSetColorConstant,
                         OnSetColorConstant);
}

void ModelFilter::OnSetColorConstant(H3dModel* h3d_model, s32 material, s32 no,
                                     const Color& color) {
  if (GetInstance().filter == TextureFilter::kBalloon
      && no == H3dModel::kBalloonConstant
      && *(const u32*)h3d_model == address::kH3dPokemonShaderModelVtable) {
    // The color of the file would come back: keep the one of the balloon.
    const Color balloon{38 / 255.0f, 115 / 255.0f, 230 / 255.0f, 1.0f};
    set_color_hook(h3d_model, material, no, balloon);
    return;
  }
  set_color_hook(h3d_model, material, no, color);
}

bool ModelFilter::IsInBattle() {
  return core::ProcessManager::GetInstance().IsCurrentProcess(
      battle::address::kVtable);
}

bool ModelFilter::IsBattlePokemonModel(const H3dModel* h3d_model) {
  auto& grp = battle::Graphics::GetInstance();
  for (u32 i = 0; i < 6; i++) {
    auto* battle_model = grp.pokemon_model[i];
    if (battle_model == nullptr) continue;
    if (battle_model->h3d_model == h3d_model) return true;
  }
  return false;
}

bool ModelFilter::IsBattleTrainerModel(const H3dModel* h3d_model) {
  auto& grp = battle::Graphics::GetInstance();
  for (u32 i = 0; i < 4; i++) {
    auto* battle_model = grp.trainer_model[i];
    if (battle_model == nullptr) continue;
    if (battle_model->h3d_model == h3d_model) return true;
  }
  return false;
}

bool ModelFilter::IsBattlePlatformModel(const H3dModel* h3d_model) {
  auto& grp = battle::Graphics::GetInstance();
  for (u32 i = 0; i < 6; i++) {
    auto* battle_model = grp.platform_model[i];
    if (battle_model == nullptr) continue;
    if (battle_model->h3d_model == h3d_model) return true;
  }
  for (u32 i = 0; i < 4; i++) {
    auto* battle_model = grp.big_platform_model[i];
    if (battle_model == nullptr) continue;
    if (battle_model->h3d_model == h3d_model) return true;
  }
  if (grp.prop_model != nullptr && grp.prop_model->h3d_model == h3d_model)
    return true;
  if (grp.unknow != nullptr && grp.unknow->h3d_model == h3d_model)
    return true;
  return false;
}

bool ModelFilter::IsBattleEnvironmentModel(const H3dModel* h3d_model) {
  auto& grp = battle::Graphics::GetInstance();
  return grp.environment->unknow_0 == h3d_model
         || grp.environment->unknow_1 == h3d_model
         || grp.environment->landscape == h3d_model
         || grp.environment->ground == h3d_model;
}

void ModelFilter::OnParticleCreate(Particle* self, uptr heap_alloc,
                               uptr device_alloc, uptr resource, uptr desc) {
  bool in_battle = IsInBattle();

  on_particle_create_hook(self, heap_alloc, device_alloc, resource, desc);

  if (!in_battle || self == nullptr) return;
}

void ModelFilter::OnResourceAttachBufferAndSetup(uptr self, uptr allocator,
                                           uptr p_buff, uptr desc,
                                           u32 flag_a, u32 flag_b) {
  if (IsInBattle() && p_buff != 0) {
    battle::EffectStyles::Apply(p_buff);
  }
  attach_buffer_hook(self, allocator, p_buff, desc, flag_a, flag_b);
}

void ModelFilter::UpdateH3dModel(H3dModel* h3d_model) {
  if (overworld::WhosThatPokemon::IsSilhouetteActive() &&
      core::ProcessManager::GetInstance().IsCurrentProcess(
          core::address::kSelectStarterVtable)) {
    if (*(const u32*)h3d_model == address::kH3dPokemonShaderModelVtable) {
      h3d_model->ApplyPitchBlack();
    }
    return;
  }
  // The Pokemon of a battle, and the 3D Pokemon of all the other screens (the
  // party, the PC, the Pokedex...): they use the model of the Pokemon shader.
  const bool is_pokemon_model =
      IsInBattle()
          ? IsBattlePokemonModel(h3d_model)
          : *(const u32*)h3d_model == address::kH3dPokemonShaderModelVtable;
  if (is_pokemon_model) {
    auto& ctx = GetInstance();
    if (ctx.filter >= TextureFilter::kCount) return;
    switch (ctx.filter) {
      case TextureFilter::kGrb: h3d_model->ApplyChannels(1, 0, 2, false); break;
      case TextureFilter::kBgr: h3d_model->ApplyChannels(2, 1, 0, false); break;
      case TextureFilter::kRbg: h3d_model->ApplyChannels(0, 2, 1, false); break;
      case TextureFilter::kGbr: h3d_model->ApplyChannels(1, 2, 0, false); break;
      case TextureFilter::kBrg: h3d_model->ApplyChannels(2, 0, 1, false); break;
      case TextureFilter::kInverted: h3d_model->ApplyInvert(); break;
      case TextureFilter::kInvertedGrb:
        h3d_model->ApplyChannels(1, 0, 2, true);
        break;
      case TextureFilter::kInvertedBgr:
        h3d_model->ApplyChannels(2, 1, 0, true);
        break;
      case TextureFilter::kDarker: h3d_model->ApplyDarken(); break;
      case TextureFilter::kBrighter: h3d_model->ApplyOverexposed(); break;
      case TextureFilter::kAllBlack: h3d_model->ApplyPitchBlack(); break;
      case TextureFilter::kAllWhite: h3d_model->ApplyAllWhite(); break;
      case TextureFilter::kGrayscale: h3d_model->ApplyGrayscale(); break;
      case TextureFilter::kSepia: h3d_model->ApplySepia(); break;
      case TextureFilter::kLightOnly: h3d_model->ApplyLightOnly(); break;
      case TextureFilter::kSpecularOnly: h3d_model->ApplySpecularOnly(); break;
      case TextureFilter::kRimLight: h3d_model->ApplyRimLight(); break;
      case TextureFilter::kLiquidMetal: h3d_model->ApplyLiquidMetal(); break;
      case TextureFilter::kGhost: h3d_model->ApplyGhost(); break;
      case TextureFilter::kBalloon: h3d_model->ApplyBalloon(); break;
      default: break;
    }
  }
}

bool ModelFilter::AddH3dModel(uptr scene, H3dModel* model, u32 idx) {
  ModelViewer::OnModelAdded(model);
  TextureEditor::OnModelAdded(model);
  UpdateH3dModel(model);
  return add_h3d_model_hook(scene, model, idx);
}

bool Scene::Register0(void* scene, H3dShaderModel* model, s32 x) {
  return add_h3d_model_hook((uptr)scene, (H3dModel*)model, (u32)x);
}

} // namespace renderer
