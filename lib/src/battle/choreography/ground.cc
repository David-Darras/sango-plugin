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
 * @file ground.cc
 * @brief Brings a Pokémon that flies down to the ground in a battle.
 *
 * The declarations are in battle/patch/choreography/ground.h.
 */

#include "battle/patch/choreography/ground.h"

#include <cstring>

#include "battle/native/base_model.h"
#include "battle/patch/battle.h"
#include "battle/patch/dynamax.h"
#include "battle/patch/choreography/idle_effect.h"
#include "core/memory.h"
#include "renderer/patch/skeleton_editor.h"
#include "ui/log.h"

namespace battle {

namespace {
#ifdef GAME_ORAS
// The models of the Pokémon in the battle view, and the two flags of a model
// (it is ready, it is shown).
constexpr u32 kModelTableOffset = 0x100;
constexpr u32 kModelReadyOffset = 77;
constexpr u32 kModelShownOffset = 78;
// The inner model that the game sets up: its 3D model, and the lowest point of
// its box at rest.
constexpr u32 kInnerModelOffset = 0x1D0;
constexpr u32 kBoxBottomOffset = 0x284;
/// The part of a battle model where its pointer to the inner model is.
constexpr u32 kSearchSize = 0x200;
/// A model whose box starts higher than this does not touch the ground.
constexpr f32 kFlyingBottom = 2.0f;
/// The frames at rest that give the height of the feet.
constexpr u32 kMeasureFrames = 90;
constexpr u32 kRecords = 24;

/// A model that the game set up.
struct Record {
  uptr inner;
  uptr h3d;
};

/// One place of the battle view.
struct Slot {
  uptr model = 0;
  f32 height = 0.0f;  ///< The height of the feet, for a scale of 1.
  u32 frames = 0;     ///< The frames at rest that were measured.
  f32 applied = 0.0f; ///< How far the model is down now.
  f32 written = 0.0f; ///< The offset that was written last.
};

Record records[kRecords];
u32 next_record = 0;
Slot slots[IdleEffects::kSlotCount];

f32 ReadFloat(uptr address) {
  f32 value;
  const u32 bits = READ32(address);
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

/// The record of a battle model: it points to the inner model or to its 3D
/// model.
const Record* FindRecord(uptr model) {
  const uptr h3d = reinterpret_cast<uptr>(
      reinterpret_cast<BaseModel*>(model)->h3d_model);
  for (const Record& record : records) {
    if (record.inner == 0) continue;
    if (record.h3d == h3d) return &record;
  }
  for (u32 offset = 0; offset < kSearchSize; offset += 4) {
    const u32 word = READ32(model + offset);
    for (const Record& record : records) {
      if (record.inner != 0 && word == record.inner) return &record;
    }
  }
  return nullptr;
}

/// The height of the lowest foot above the ground, for a scale of 1. Returns
/// false when it cannot be measured. @a scale gets the scale of the model.
bool Measure(uptr model, f32 applied, f32* height, f32* scale) {
  const renderer::H3dModel* h3d =
      reinterpret_cast<BaseModel*>(model)->h3d_model;
  if (h3d == nullptr) return false;
  const Record* record = FindRecord(model);
  if (record == nullptr) return false;
  const f32 bottom = ReadFloat(record->inner + kBoxBottomOffset);
  if (!(bottom > kFlyingBottom && bottom < 1000.0f)) return false;

  u32 count = 0;
  const u16* parents = nullptr;
  const f32* worlds =
      renderer::SkeletonEditor::GetWorldMatrices(h3d, &count, &parents);
  if (worlds == nullptr || count == 0) return false;
  // The length of the vertical axis of the first bone.
  *scale = __builtin_sqrtf(worlds[1] * worlds[1] + worlds[5] * worlds[5] +
                           worlds[9] * worlds[9]);
  if (!(*scale > 0.01f && *scale < 1000.0f)) return false;

  const f32 ground = reinterpret_cast<BaseModel*>(model)->position.y;
  f32 lowest = 100000.0f;
  for (u32 i = 0; i < count; i++) {
    const c8* name = renderer::SkeletonEditor::GetBoneName(h3d, i);
    if (std::strstr(name, "Foot") == nullptr &&
        std::strstr(name, "Toe") == nullptr) {
      continue;
    }
    const f32 y = worlds[12 * i + 7];
    if (y < lowest) lowest = y;
  }
  // The place of the bones has the move down of this class in it.
  *height = lowest < 100000.0f ? (lowest - ground + applied) / *scale : bottom;
  return true;
}

/// Moves a model down by @a drop. The offset that the game gives stays.
void Move(uptr model, Slot& slot, f32 drop) {
  BaseModel* base = reinterpret_cast<BaseModel*>(model);
  if (drop == 0.0f && slot.applied == 0.0f) return;
  // The game may write a new offset: it does not have the move down.
  f32 offset = base->position_offset.y;
  if (offset == slot.written) offset += slot.applied;
  slot.applied = drop;
  slot.written = offset - drop;
  base->position_offset.y = slot.written;
  base->update = true;
}
#endif
} // namespace

void Ground::OnModelSettings(uptr model) {
#ifdef GAME_ORAS
  const uptr h3d = READ32(model + kInnerModelOffset);
  // The newest record of a model replaces the old one.
  for (Record& record : records) {
    if (record.inner == model || record.h3d == h3d) record = Record();
  }
  records[next_record] = Record{model, h3d};
  next_record = (next_record + 1) % kRecords;
#else
  (void)model;
#endif
}

void Ground::OnBattleStart() {
#ifdef GAME_ORAS
  for (Slot& slot : slots) slot = Slot();
#endif
}

void Ground::Update(uptr view) {
#ifdef GAME_ORAS
  if (view == 0) return;
  const bool is_real_size = Battle::GetInstance().fix_pokemon_size;
  const uptr big_model = Dynamax::GetBigModel();
  for (u32 i = 0; i < IdleEffects::kSlotCount; i++) {
    Slot& slot = slots[i];
    const uptr model = READ32(view + kModelTableOffset + 4 * i);
    if (model != slot.model) {
      slot = Slot();
      slot.model = model;
    }
    if (model == 0 || READ8(model + kModelReadyOffset) == 0 ||
        READ8(model + kModelShownOffset) == 0) {
      continue;
    }
    if (!is_real_size && model != big_model) {
      Move(model, slot, 0.0f);
      continue;
    }
    f32 height = 0.0f;
    f32 scale = 0.0f;
    if (!Measure(model, slot.applied, &height, &scale)) continue;
    // The lowest height of the first frames at rest: the Pokémon that flaps its
    // wings goes up and down.
    if (slot.frames < kMeasureFrames && !IdleEffects::IsChoreographyRunning()) {
      if (slot.frames == 0 || height < slot.height) slot.height = height;
      slot.frames++;
      if (slot.frames == kMeasureFrames) {
        ui::Log::Print(u"ground: place %u, height %d", i,
                       static_cast<s32>(slot.height));
      }
    }
    if (slot.frames == 0) continue;
    Move(model, slot, slot.height > 0.0f ? slot.height * scale : 0.0f);
  }
#else
  (void)view;
#endif
}

} // namespace battle
