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
#include <3ds.h>
#include <string.h>
#include <new>
#include "renderer/patch/model_viewer.h"
#include "renderer/patch/texture_editor.h"
#include "battle/patch/choreography/effect_style.h"
#include "core/hook.h"
#include "core/native/process_manager.h"
#include "overworld/address.h"
#include "overworld/native/model_manager.h"
#include "system/native/graphics.h"
#include "overworld/patch/wild/whos_that_pokemon.h"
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
#ifdef GAME_ORAS
core::Hook<uptr(uptr, uptr, uptr, uptr, uptr, uptr)> trainer_to_scene_hook;
#endif

/// The models of a battle that the lists of the game do not give: the parts of
/// the trainers. They are kept when the game adds them to the scene, and
/// forgotten when it removes them (ModelViewer tells ModelFilter).
constexpr u32 kKeptModelCount = 32;
H3dModel* kept_models[kKeptModelCount];
u32 kept_model_count = 0;
/// True while the game adds the parts of a trainer to the scene.
bool is_adding_trainer = false;

/// The models of the overworld scene: the map has more of them than the list of
/// ModelViewer holds. A filter that changes is put on all of them.
constexpr u32 kSceneModelCount = 256;
H3dModel* scene_models[kSceneModelCount];
u32 scene_model_count = 0;

void AddSceneModel(H3dModel* model) {
  for (u32 i = 0; i < scene_model_count; ++i) {
    if (scene_models[i] == model) return;
  }
  if (scene_model_count < kSceneModelCount) {
    scene_models[scene_model_count++] = model;
  }
}

void RemoveSceneModel(const H3dModel* model) {
  for (u32 i = 0; i < scene_model_count; ++i) {
    if (scene_models[i] == model) {
      scene_models[i] = scene_models[--scene_model_count];
      return;
    }
  }
}

/// The models of the characters of the overworld: the player and the people. The game keeps the
/// pointer to the model of a character in the objects of the character, one or two levels deep.
H3dModel* character_models[kSceneModelCount];
u32 character_model_count = 0;
/// The number of scene models at the last search.
u32 searched_scene_count = 0xFFFFFFFFu;
u32 scene_bloom[32];

u32 BloomBit(uptr pointer) { return (pointer >> 4) & 1023u; }

bool IsSceneModel(uptr word) {
  const u32 bit = BloomBit(word);
  if ((scene_bloom[bit >> 5] & (1u << (bit & 31))) == 0) return false;
  for (u32 i = 0; i < scene_model_count; ++i) {
    if (reinterpret_cast<uptr>(scene_models[i]) == word) return true;
  }
  return false;
}

void AddCharacterModel(uptr word) {
  for (u32 i = 0; i < character_model_count; ++i) {
    if (reinterpret_cast<uptr>(character_models[i]) == word) return;
  }
  if (character_model_count < kSceneModelCount) {
    character_models[character_model_count++] = reinterpret_cast<H3dModel*>(word);
  }
}

/// Looks for the scene models in the words of an object, and in the objects that it points to.
void SearchObject(const void* object, u32 size) {
  if (object == nullptr) return;
  const uptr* words = static_cast<const uptr*>(object);
  const u32 count = size / sizeof(uptr);
  for (u32 i = 0; i < count; ++i) {
    const uptr word = words[i];
    if ((word & 3) != 0 || !sys::Graphics::IsDataAddress(word)) continue;
    if (IsSceneModel(word)) {
      AddCharacterModel(word);
      continue;
    }
    if (!sys::Graphics::IsDataAddress(word + 0x100)) continue;
    const uptr* deep = reinterpret_cast<const uptr*>(word);
    for (u32 j = 0; j < 64; ++j) {
      if ((deep[j] & 3) == 0 && IsSceneModel(deep[j])) AddCharacterModel(deep[j]);
    }
  }
}

bool IsCharacterModel(const H3dModel* model) {
  for (u32 i = 0; i < character_model_count; ++i) {
    if (character_models[i] == model) return true;
  }
  return false;
}

/// Searches the characters again when the models of the scene change. The characters are added
/// a little after their models, so the search waits 10 frames.
void RefreshCharacterModels() {
  static u32 waited = 0;
  if (searched_scene_count == scene_model_count) {
    waited = 0;
    return;
  }
  if (++waited < 10) return;
  waited = 0;
  searched_scene_count = scene_model_count;
  character_model_count = 0;
  memset(scene_bloom, 0, sizeof(scene_bloom));
  for (u32 i = 0; i < scene_model_count; ++i) {
    const u32 bit = BloomBit(reinterpret_cast<uptr>(scene_models[i]));
    scene_bloom[bit >> 5] |= 1u << (bit & 31);
  }
  overworld::ModelManager* manager = overworld::ModelManager::GetInstanceOrNull();
  if (manager == nullptr) return;
  for (u32 i = 0; i < overworld::ModelManager::kMaxModels; ++i) {
    overworld::Model& character = manager->GetModel(i);
    if (!character.IsUsed()) continue;
    SearchObject(character.GetDrawModelOrNull(), sizeof(overworld::DrawModel));
    SearchObject(&character, overworld::Model::kSize);
  }
}

/// True for the filters whose colors move with the time.
bool IsAnimated(TextureFilter filter) {
  switch (filter) {
    case TextureFilter::kHologram:
    case TextureFilter::kRainbow:
    case TextureFilter::kFoil:
    case TextureFilter::kAura:
    case TextureFilter::kLava:
    case TextureFilter::kGalaxy:
    case TextureFilter::kDisco:
    case TextureFilter::kShadow:
    case TextureFilter::kElectric:
    case TextureFilter::kGhostly:
    case TextureFilter::kMatrix: return true;
    default: return false;
  }
}

bool IsKept(const H3dModel* model) {
  for (u32 i = 0; i < kept_model_count; ++i) {
    if (kept_models[i] == model) return true;
  }
  return false;
}

void Keep(H3dModel* model) {
  if (IsKept(model) || kept_model_count >= kKeptModelCount) return;
  kept_models[kept_model_count++] = model;
}

void Forget(const H3dModel* model) {
  for (u32 i = 0; i < kept_model_count; ++i) {
    if (kept_models[i] == model) {
      kept_models[i] = kept_models[--kept_model_count];
      return;
    }
  }
}

/// The model of the grass at the side of a platform of a battle, or nullptr.
/// Only known for ORAS: the platform keeps it after its own members.
H3dModel* GrassOf(const battle::BaseModel* platform) {
#ifdef GAME_ORAS
  constexpr uptr kPlatformGrass = 0x1EC;
  if (platform == nullptr) return nullptr;
  const uptr grass = READ32(reinterpret_cast<uptr>(platform) + kPlatformGrass);
  return grass == 0 ? nullptr
                    : reinterpret_cast<const battle::BaseModel*>(grass)
                          ->h3d_model;
#else
  (void)platform;
  return nullptr;
#endif
}

#ifdef GAME_ORAS
uptr OnTrainerToScene(uptr a, uptr b, uptr c, uptr d, uptr e, uptr f) {
  is_adding_trainer = true;
  const uptr result = trainer_to_scene_hook(a, b, c, d, e, f);
  is_adding_trainer = false;
  return result;
}
#endif


/// The colors of a filter, and how strong its sparks are. Several move with the
/// time.
struct FilterLook {
  Color color[H3dModel::kFilterColorCount];
  s32 count = 0;
  f32 spark = 0.0f; ///< The strength of the sparks, or a power of the edges.
};

/// A color of the rainbow: `hue` goes through all of them from 0 to 1. `white`
/// is the part of white that it holds.
Color Rainbow(f32 hue, f32 white) {
  const f32 turn = (hue - static_cast<s32>(hue)) * 6.0f;
  auto part = [white](f32 value) {
    value = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
    return white + (1.0f - white) * value;
  };
  auto away = [turn](f32 from) {
    return turn > from ? turn - from : from - turn;
  };
  return Color{part(away(3.0f) - 1.0f), part(2.0f - away(2.0f)),
               part(2.0f - away(4.0f)), 1.0f};
}

/// Goes from 0 to 1 and back to 0 in `period` seconds.
f32 Wave(f32 seconds, f32 period) {
  const f32 turn = seconds / period;
  const f32 part = turn - static_cast<s32>(turn);
  return part < 0.5f ? part * 2.0f : 2.0f - part * 2.0f;
}

/// The colors of a filter. `material` is the material that they are for: only
/// the disco filter gives each one its own.
FilterLook LookOf(TextureFilter filter, s32 material = 0) {
  constexpr u64 kTicksPerSecond = 268111856;
  // The time starts again every ten minutes, to keep its precision.
  const f32 seconds = static_cast<f32>(svcGetSystemTick()
                                       % (kTicksPerSecond * 600))
                      / kTicksPerSecond;
  FilterLook look;
  auto add = [&look](const Color& color) { look.color[look.count++] = color; };
  switch (filter) {
    case TextureFilter::kGrb:
    case TextureFilter::kBgr:
    case TextureFilter::kRbg:
    case TextureFilter::kGbr:
    case TextureFilter::kBrg:
    case TextureFilter::kInvertedGrb:
    case TextureFilter::kInvertedBgr:
      add(Color{1.0f, 0.0f, 0.0f, 1.0f});
      add(Color{1.0f, 1.0f, 0.0f, 1.0f});
      break;
    case TextureFilter::kAllWhite: add(Color{1.0f, 1.0f, 1.0f, 1.0f}); break;
    case TextureFilter::kGrayscale:
      // The half, then the weights that the eye gives to the colors.
      add(Color{0.50f, 0.50f, 0.50f, 1.0f});
      add(Color{0.65f, 0.79f, 0.557f, 1.0f});
      break;
    case TextureFilter::kSepia: add(Color{0.44f, 0.26f, 0.08f, 1.0f}); break;
    case TextureFilter::kGhost: add(Color{1.0f, 1.0f, 1.0f, 0.43f}); break;
    // The blue of the targets of Super Training.
    case TextureFilter::kBalloon: add(Color{0.15f, 0.45f, 0.90f, 1.0f}); break;
    case TextureFilter::kHologram: {
      // It breathes, and drops for a moment now and then.
      const bool drop = static_cast<u32>(seconds * 32.0f) % 97 < 3;
      add(Color{0.25f, 0.70f, 1.0f,
                drop ? 0.10f : 0.28f + 0.12f * Wave(seconds, 2.0f)});
      break;
    }
    case TextureFilter::kChrome: add(Color{0.78f, 0.84f, 0.92f, 1.0f}); break;
    case TextureFilter::kGold: add(Color{1.0f, 0.72f, 0.22f, 1.0f}); break;
    case TextureFilter::kNeon: add(Color{0.20f, 1.0f, 0.85f, 1.0f}); break;
    case TextureFilter::kRainbow:
      add(Rainbow(seconds / 6.0f, 0.10f));
      break;
    case TextureFilter::kFoil:
      add(Rainbow(seconds / 5.0f, 0.25f));
      add(Rainbow(seconds / 5.0f + 0.4f, 0.35f));
      break;
    case TextureFilter::kAura: {
      const f32 power = 0.55f + 0.45f * Wave(seconds, 0.8f);
      add(Color{power, 0.80f * power, 0.15f * power, 1.0f});
      break;
    }
    case TextureFilter::kLava: {
      const f32 power = 0.65f + 0.35f * Wave(seconds, 1.6f);
      add(Color{power, 0.35f * power, 0.04f, 1.0f});
      break;
    }
    case TextureFilter::kThermal:
      add(Color{0.05f, 0.10f, 0.75f, 1.0f});
      add(Color{1.0f, 0.10f, 0.15f, 1.0f});
      add(Color{1.0f, 0.95f, 0.10f, 1.0f});
      break;
    case TextureFilter::kGalaxy: {
      const f32 pink = Wave(seconds, 4.0f);
      add(Color{0.32f, 0.12f, 0.60f, 1.0f});
      add(Color{0.20f + 0.80f * pink, 0.55f - 0.25f * pink, 1.0f, 1.0f});
      // Short sparks.
      look.spark = static_cast<u32>(seconds * 12.0f) % 7 == 0 ? 2.0f : 0.5f;
      break;
    }
    case TextureFilter::kDisco: {
      // The colors jump on each beat, and each material has its own.
      const f32 hue = static_cast<s32>(seconds * 2.5f) * 0.17f
                      + material * 0.23f;
      add(Rainbow(hue, 0.15f));
      add(Rainbow(hue + 0.5f, 0.05f));
      break;
    }
    case TextureFilter::kShadow: {
      const f32 wave = Wave(seconds, 1.4f);
      add(Color{0.30f, 0.16f, 0.42f, 1.0f});
      add(Color{0.45f + 0.35f * wave, 0.05f, 0.75f + 0.25f * wave, 1.0f});
      look.spark = 1.2f + 1.6f * wave;
      break;
    }
    case TextureFilter::kElectric: {
      // Short flashes, one after the other with no regular rhythm.
      const u32 step = static_cast<u32>(seconds * 18.0f);
      const f32 power = step * 7 % 13 < 3 ? 1.0f : 0.12f;
      add(Color{power, power * 0.92f, power * 0.20f, 1.0f});
      break;
    }
    case TextureFilter::kFrozen:
      add(Color{0.62f, 0.84f, 1.0f, 0.65f});
      add(Color{0.90f, 0.97f, 1.0f, 1.0f});
      break;
    case TextureFilter::kStatue:
      add(Color{0.18f, 0.18f, 0.18f, 1.0f});
      add(Color{0.62f, 0.58f, 0.52f, 1.0f});
      break;
    case TextureFilter::kGhostly:
      add(Color{0.55f, 0.90f, 0.95f, Wave(seconds, 4.0f)});
      break;
    case TextureFilter::kMatrix: {
      const bool dim = static_cast<u32>(seconds * 14.0f) % 11 == 0;
      const f32 power = dim ? 0.35f : 0.75f + 0.25f * Wave(seconds, 1.1f);
      add(Color{0.10f * power, power, 0.25f * power, 1.0f});
      break;
    }
    case TextureFilter::kManga:
      add(Color{0.42f, 0.42f, 0.42f, 1.0f});
      break;
    default: break;
  }
  return look;
}

// The settings that a filter changes in a model, kept to put them back when
// the filter changes.
#ifdef GAME_ORAS
constexpr uptr kModelColors = 0x68; ///< A list of 6 colors for each material.
constexpr uptr kModelMaterials = 0x6C; ///< One block for each material.
constexpr uptr kModelDrawKinds = 0x78; ///< One byte for each material.
#else
constexpr uptr kModelColors = 0x70;
constexpr uptr kModelMaterials = 0x74;
constexpr uptr kModelDrawKinds = 0x80;
#endif
constexpr u32 kBlockSize = 0x174; ///< The size of the block of a material.
/// The part of the block that holds the stages, the blending and the tests.
constexpr u32 kSavedSize = 0x148;
constexpr u32 kColorCount = 6;
/// A bit of the block of the first material that says that a copy was made: a
/// model that the game has just made does not have it.
constexpr u32 kCopiedFlag = 0x80000000;
constexpr u32 kCopiedWord = 0xD8;

struct SavedMaterial {
  u8 block[kSavedSize];
  u32 colors[kColorCount];
  u8 draw_kind;
};

struct SavedModel {
  const H3dModel* model;
  TextureFilter applied;
  s32 count;
  SavedMaterial* materials;
};

SavedModel saved_models[256];
u32 next_saved_model = 0;

template <typename T>
T& Field(const void* base, uptr offset) {
  return *reinterpret_cast<T*>(reinterpret_cast<uptr>(base) + offset);
}

u8* BlockOf(const H3dModel* model, s32 material) {
  return Field<u8*>(model, kModelMaterials) + material * kBlockSize;
}

u32* ColorsOf(const H3dModel* model, s32 material) {
  return Field<u32**>(model, kModelColors)[material];
}

void Copy(SavedModel& saved, H3dModel* model) {
  for (s32 i = 0; i < saved.count; ++i) {
    SavedMaterial& material = saved.materials[i];
    memcpy(material.block, BlockOf(model, i), kSavedSize);
    memcpy(material.colors, ColorsOf(model, i), sizeof(material.colors));
    material.draw_kind = Field<u8*>(model, kModelDrawKinds)[i];
  }
  Field<u32>(BlockOf(model, 0), kCopiedWord) |= kCopiedFlag;
}

/// The words of a block that say which settings were changed: they stay, so
/// that the game also reads the values that come back.
bool IsChangeFlags(u32 offset) {
  if (offset < 6 * 36) return offset % 36 % 8 == 0 && offset % 36 <= 24;
  return offset == kCopiedWord || offset == 0xE4 || offset == 0xF4;
}

void PutBack(const SavedModel& saved, H3dModel* model) {
  for (s32 i = 0; i < saved.count; ++i) {
    const SavedMaterial& material = saved.materials[i];
    u8* block = BlockOf(model, i);
    for (u32 at = 0; at < kSavedSize; at += 4) {
      u32 value = Field<const u32>(material.block, at);
      const u32 now = Field<u32>(block, at);
      if (IsChangeFlags(at)) value |= now;
      // The blend word holds its own flags in two of its bits: the blend mode
      // and its factors.
      if (at == 0xF0) value |= now & 3;
      Field<u32>(block, at) = value;
    }
    for (u32 no = 0; no < kColorCount; ++no) {
      const u32 bytes = material.colors[no];
      const Color color{(bytes & 0xFF) / 255.0f, (bytes >> 8 & 0xFF) / 255.0f,
                        (bytes >> 16 & 0xFF) / 255.0f,
                        (bytes >> 24) / 255.0f};
      set_color_hook(model, i, no, color);
    }
    // Copying the blend word is not enough to make a model opaque again: the
    // game turns its blending off, with the factors that go with it.
    const u32 mode = Field<const u32>(material.block, 0xF0) >> 3 & 7;
    if (mode == BLEND_OFF
        && (saved.applied == TextureFilter::kHologram
            || saved.applied == TextureFilter::kGhost
            || saved.applied == TextureFilter::kGhostly)) {
      model->SetBlendMode(i, BLEND_OFF);
    }
    Field<u8*>(model, kModelDrawKinds)[i] = material.draw_kind;
    // The switches of the vertex program: the gloss, the edges and the light
    // are off in a model of the game. Only the Pokémon shader has them.
    if (*(const u32*)model != address::kH3dPokemonShaderModelVtable) continue;
    for (s32 flag = 3; flag <= 6; ++flag) {
      if (flag == 5) continue;
      core::GameFunction<void(H3dModel*, s32, s32, s32)>::Call(
          address::kH3dPokemonShaderModelSetShaderSwitch, model, i, flag, 0);
    }
  }
}

/// Called before a filter is applied to a model: it keeps the settings of the
/// game the first time, and puts them back when the filter is another one.
void PrepareModel(H3dModel* model, TextureFilter filter) {
  // The caller knows that the model is one to filter: a Pokémon, or a model of
  // a battle (the trainers and the environment are plain models).
  const s32 count = model->GetMaterialCount();
  if (count <= 0) return;
  const bool is_copied = Field<u32>(BlockOf(model, 0), kCopiedWord)
                         & kCopiedFlag;
  SavedModel* saved = nullptr;
  for (SavedModel& one : saved_models) {
    if (one.model == model) saved = &one;
  }
  if (is_copied) {
    if (saved != nullptr && saved->count == count && saved->applied != filter) {
      PutBack(*saved, model);
      saved->applied = filter;
    }
    return;
  }
  // A model that the game has just made. Nothing to keep without a filter.
  if (filter == TextureFilter::kNormal) return;
  if (saved == nullptr) {
    saved = &saved_models[next_saved_model];
    next_saved_model = (next_saved_model + 1) % 256;
  }
  delete[] saved->materials;
  saved->materials = new (std::nothrow) SavedMaterial[count];
  saved->model = nullptr;
  if (saved->materials == nullptr) return;
  saved->model = model;
  saved->count = count;
  saved->applied = filter;
  Copy(*saved, model);
}
} // namespace

void ModelFilter::Initialize() {
  add_h3d_model_hook.Install(address::kSceneRegister0, AddH3dModel);
  on_particle_create_hook.Install(address::kParticleCreate, OnParticleCreate);
  attach_buffer_hook.Install(address::kResourceAttachBufferAndSetup,
                             OnResourceAttachBufferAndSetup);
  set_color_hook.Install(address::kH3dModelSetColorConstant,
                         OnSetColorConstant);
#ifdef GAME_ORAS
  trainer_to_scene_hook.Install(battle::address::kTrainerPartsToScene,
                                OnTrainerToScene);
#endif
}

void ModelFilter::OnSetColorConstant(H3dModel* h3d_model, s32 material, s32 no,
                                     const Color& color) {
  const s32 n = H3dModel::kFilterConstant - no;
  TextureFilter filter = TextureFilter::kNormal;
  if (n >= 0 && n < H3dModel::kFilterColorCount
      && FilterOf(h3d_model, filter) && filter != TextureFilter::kNormal) {
    const FilterLook look = LookOf(filter, material);
    if (n < look.count) {
      // The color of the file would come back: keep the one of the filter.
      set_color_hook(h3d_model, material, no, look.color[n]);
      return;
    }
  }
  set_color_hook(h3d_model, material, no, color);
}

void ModelFilter::OnModelRemoved(const H3dModel* model) {
  Forget(model);
  RemoveSceneModel(model);
  for (u32 i = 0; i < character_model_count; ++i) {
    if (character_models[i] == model) {
      character_models[i] = character_models[--character_model_count];
      break;
    }
  }
}

void ModelFilter::Update() {
  if (IsInOverworld()) {
    UpdateOverworld();
    return;
  }
  scene_model_count = 0;
  character_model_count = 0;
  searched_scene_count = 0xFFFFFFFFu;
  if (!IsInBattle()) {
    kept_model_count = 0;
    return;
  }
  auto& graphics = battle::Graphics::GetInstance();
  for (u32 i = 0; i < 6; i++) {
    auto* battle_model = graphics.pokemon_model[i];
    if (battle_model == nullptr) continue;
    H3dModel* model = battle_model->h3d_model;
    if (model == nullptr
        || *(const u32*)model != address::kH3dPokemonShaderModelVtable) {
      continue;
    }
    UpdateH3dModel(model);
  }
  // The trainers, the platforms and the environment: they use the same filter
  // functions, but only the simple colors.
  auto update_one = [](const battle::BaseModel* battle_model) {
    if (battle_model != nullptr && battle_model->h3d_model != nullptr) {
      UpdateH3dModel(battle_model->h3d_model);
    }
  };
  for (u32 i = 0; i < 4; i++) update_one(graphics.trainer_model[i]);
  for (u32 i = 0; i < 6; i++) {
    update_one(graphics.platform_model[i]);
    if (H3dModel* grass = GrassOf(graphics.platform_model[i])) {
      UpdateH3dModel(grass);
    }
  }
  for (u32 i = 0; i < kept_model_count; ++i) UpdateH3dModel(kept_models[i]);
  for (u32 i = 0; i < 4; i++) update_one(graphics.big_platform_model[i]);
  update_one(graphics.prop_model);
  update_one(graphics.unknow);
  if (graphics.environment != nullptr) {
    H3dModel* models[4] = {graphics.environment->unknow_0,
                           graphics.environment->unknow_1,
                           graphics.environment->landscape,
                           graphics.environment->ground};
    for (H3dModel* model : models) {
      if (model != nullptr) UpdateH3dModel(model);
    }
  }
}

bool ModelFilter::FilterOf(const H3dModel* model, TextureFilter& filter) {
  const u32 vtable = *(const u32*)model;
  const bool is_pokemon_shader = vtable == address::kH3dPokemonShaderModelVtable;
  const ModelFilter& ctx = GetInstance();
  if (!IsInBattle()) {
    if (IsInOverworld() && !is_pokemon_shader) {
      filter = IsCharacterModel(model) ? ctx.character_filter : ctx.map_filter;
      return true;
    }
    // The Pokémon of the menus (the party, the PC, the Pokédex...).
    if (!is_pokemon_shader) return false;
    filter = ctx.filter;
    return true;
  }
  if (IsBattlePokemonModel(model)) {
    if (!is_pokemon_shader) return false;
    filter = ctx.filter;
    return true;
  }
  TextureFilter other;
  if (IsBattleTrainerModel(model) || IsKept(model)) {
    other = ctx.trainer_filter;
  } else if (IsBattlePlatformModel(model) || IsBattleEnvironmentModel(model)) {
    other = ctx.environment_filter;
  } else {
    return false;
  }
  // The trainers and the environment are plain models of the game: the filters
  // that need the shader of the Pokémon models only change their colors.
  filter = other;
  return true;
}

void ModelFilter::UpdateOverworld() {
  // The colors that move are put again every third frame: the map has many
  // models.
  static u32 frame = 0;
  const bool is_turn = ++frame % 3 == 0;
  RefreshCharacterModels();
  for (u32 i = 0; i < scene_model_count; ++i) {
    H3dModel* model = scene_models[i];
    TextureFilter filter;
    if (!FilterOf(model, filter)) continue;
    const SavedModel* saved = nullptr;
    for (const SavedModel& one : saved_models) {
      if (one.model == model) saved = &one;
    }
    if (saved == nullptr ? filter == TextureFilter::kNormal
                         : saved->applied == filter
                               && !(is_turn && IsAnimated(filter))) {
      continue;
    }
    UpdateH3dModel(model);
  }
}

bool ModelFilter::IsInOverworld() {
  return core::ProcessManager::GetInstance().IsCurrentProcess(
      overworld::address::kVtable);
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
    if (GrassOf(battle_model) == h3d_model) return true;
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
  if (grp.environment == nullptr) return false;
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
  // party, the PC, the Pokedex...), then the trainers and the environment of a
  // battle.
  TextureFilter filter;
  if (FilterOf(h3d_model, filter)) {
    if (filter >= TextureFilter::kCount) return;
    PrepareModel(h3d_model, filter);
    const FilterLook look = LookOf(filter);
    const Color& color = look.color[0];
    // A plain model has no shader for the shine and the edges: these filters
    // only give it their colors.
    if (*(const u32*)h3d_model != address::kH3dPokemonShaderModelVtable
        && filter >= TextureFilter::kBalloon) {
      const bool is_second = filter == TextureFilter::kThermal
                             || filter == TextureFilter::kStatue;
      const Color& tint = is_second ? look.color[1] : color;
      h3d_model->ApplyTint(tint);
      if (tint.a < 0.99f) h3d_model->ApplyGhost(tint);
      return;
    }
    switch (filter) {
      case TextureFilter::kGrb:
        h3d_model->ApplyChannels(1, 0, 2, false, color, look.color[1]);
        break;
      case TextureFilter::kBgr:
        h3d_model->ApplyChannels(2, 1, 0, false, color, look.color[1]);
        break;
      case TextureFilter::kRbg:
        h3d_model->ApplyChannels(0, 2, 1, false, color, look.color[1]);
        break;
      case TextureFilter::kGbr:
        h3d_model->ApplyChannels(1, 2, 0, false, color, look.color[1]);
        break;
      case TextureFilter::kBrg:
        h3d_model->ApplyChannels(2, 0, 1, false, color, look.color[1]);
        break;
      case TextureFilter::kInverted: h3d_model->ApplyInvert(); break;
      case TextureFilter::kInvertedGrb:
        h3d_model->ApplyChannels(1, 0, 2, true, color, look.color[1]);
        break;
      case TextureFilter::kInvertedBgr:
        h3d_model->ApplyChannels(2, 1, 0, true, color, look.color[1]);
        break;
      case TextureFilter::kDarker: h3d_model->ApplyDarken(); break;
      case TextureFilter::kBrighter: h3d_model->ApplyOverexposed(); break;
      case TextureFilter::kAllBlack: h3d_model->ApplyPitchBlack(); break;
      case TextureFilter::kAllWhite: h3d_model->ApplyAllWhite(color); break;
      case TextureFilter::kGrayscale:
        h3d_model->ApplyGrayscale(color, look.color[1]);
        break;
      case TextureFilter::kSepia: h3d_model->ApplySepia(color); break;
      case TextureFilter::kLightOnly: h3d_model->ApplyLightOnly(); break;
      case TextureFilter::kSpecularOnly: h3d_model->ApplySpecularOnly(); break;
      case TextureFilter::kRimLight: h3d_model->ApplyRimLight(); break;
      case TextureFilter::kGhost: h3d_model->ApplyGhost(color); break;
      case TextureFilter::kBalloon: h3d_model->ApplyBalloon(color); break;
      case TextureFilter::kHologram: h3d_model->ApplyHologram(color); break;
      case TextureFilter::kChrome:
      case TextureFilter::kGold: h3d_model->ApplyMetal(color); break;
      case TextureFilter::kNeon: h3d_model->ApplyNeon(color); break;
      case TextureFilter::kRainbow: h3d_model->ApplyRainbow(color); break;
      case TextureFilter::kFoil:
        h3d_model->ApplyFoil(color, look.color[1]);
        break;
      case TextureFilter::kAura: h3d_model->ApplyAura(color); break;
      case TextureFilter::kLava: h3d_model->ApplyLava(color); break;
      case TextureFilter::kThermal:
        h3d_model->ApplyThermal(color, look.color[1], look.color[2]);
        break;
      case TextureFilter::kDisco:
        h3d_model->ApplyDisco(color, look.color[1]);
        break;
      case TextureFilter::kShadow:
        h3d_model->ApplyShadow(color, look.color[1], look.spark);
        break;
      case TextureFilter::kElectric: h3d_model->ApplyAura(color); break;
      case TextureFilter::kFrozen:
        h3d_model->ApplyFrozen(color, look.color[1]);
        break;
      case TextureFilter::kStatue:
        h3d_model->ApplyStatue(color, look.color[1]);
        break;
      case TextureFilter::kGhostly: h3d_model->ApplyGhostly(color); break;
      case TextureFilter::kMatrix: h3d_model->ApplyMatrix(color); break;
      case TextureFilter::kManga: h3d_model->ApplyManga(color); break;
      case TextureFilter::kGalaxy:
        h3d_model->ApplyGalaxy(color, look.color[1], look.spark);
        break;
      default: break;
    }
  }
}

bool ModelFilter::AddH3dModel(uptr scene, H3dModel* model, u32 idx) {
  if (is_adding_trainer && model != nullptr && IsInBattle()) Keep(model);
#ifdef GAME_ORAS
  // The list needs the hook that tells when the game removes a model (ORAS).
  if (model != nullptr && IsInOverworld()) AddSceneModel(model);
#endif
  ModelViewer::OnModelAdded(model);
  TextureEditor::OnModelAdded(model);
  UpdateH3dModel(model);
  return add_h3d_model_hook(scene, model, idx);
}

bool Scene::Register0(void* scene, H3dShaderModel* model, s32 x) {
  return add_h3d_model_hook((uptr)scene, (H3dModel*)model, (u32)x);
}

} // namespace renderer
