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
 * @file idle_effect.cc
 * @brief Shows an effect on a Pokémon while it waits in a battle.
 *
 * The declarations are in battle/patch/idle_effect.h.
 */

#include "battle/patch/idle_effect.h"

#include "battle/address.h"
#include "battle/patch/battle.h"
#include "core/data_folder.h"
#include "core/game_function.h"
#include "core/hook.h"
#include "core/line_reader.h"
#include "core/memory.h"
#include "ui/log.h"

namespace battle {

namespace {
#ifdef GAME_ORAS
// The places in the battle view (ORAS). The models of the Pokémon are in a
// table of six pointers. The effect list and the archive of the effects are
// two other fields.
constexpr u32 kModelTableOffset = 0x100;
constexpr u32 kEffectListOffset = 0x2D4;
constexpr u32 kEffectArchiveOffset = 0xD4;

// The model of a Pokémon: two flags of the object (the model is ready, the
// model is shown), the species and the form.
constexpr u32 kModelReadyOffset = 77;
constexpr u32 kModelShownOffset = 78;
constexpr u32 kModelSpeciesOffset = 0x170;
constexpr u32 kModelFormOffset = 0x172;
// The functions of the model in its table of functions: the place of a point
// of the Pokémon (the model, the number of the point, the place), and the size
// that the effects of this Pokémon get (the model, returns three numbers).
constexpr u32 kModelPointFunction = 0xF4;
constexpr u32 kModelSizeFunction = 0x3C;
// The point in the middle of the Pokémon.
constexpr s32 kMiddlePoint = 15;

// An effect: the place, the flag that tells the view to draw it again, the
// frames that are left (-1 is for ever, 0 removes it), and the function that
// sets its size (the effect, three numbers, true).
constexpr u32 kEffectPlaceOffset = 4;
constexpr u32 kEffectChangedOffset = 76;
constexpr u32 kEffectLifeOffset = 0xBC;
constexpr u32 kEffectSizeFunction = 0x44;

/// What the game needs to make an effect from a file of its archive.
struct EffectDescription {
  uptr archive;
  u32 file;
  u8 use_temporary_memory;
  u8 padding1[3];
  uptr loaded_data;
  u8 is_compressed;
  u8 padding2[3];
};
static_assert(sizeof(EffectDescription) == 20, "layout of the game");

/// The effect of a species.
struct Entry {
  u16 species;
  s16 form; ///< -1 for all the forms.
  u16 effect;
  u16 frames; ///< The effect starts again after this time. 0: never.
  u16 size;   ///< The size of the effect, in percent.
  s16 x;      ///< The place from the middle of the Pokémon, in percent of its height.
  s16 y;
  s16 z;
};

/// The effect that shows now on the Pokémon of a place.
struct Slot {
  uptr model;  ///< The model that the effect follows.
  uptr effect; ///< The effect, or 0.
  u16 file;
  u16 frames;  ///< The time after which the effect starts again, or 0.
  u32 age;     ///< The frames since the effect started.
  const Entry* entry; ///< The line of the list that made the effect.
  uptr seen_model;    ///< The last model that the log told about.
  u32 seen_state;     ///< The last state of that model that the log told about.
};

typedef void (*PointFunction)(uptr model, s32 point, f32* place);
typedef const f32* (*SizeFunction)(uptr model);
typedef void (*SetSizeFunction)(uptr effect, const f32* size, bool adjust);

/// The frames after which the effects come back, if the game never says that
/// the choreography is finished.
constexpr u32 kMaxPause = 1500;

/// The list of the effects: Sango Studio writes it.
constexpr const c16* kListPath = u"sdmc:/sango-studio/species/idle_effects.csv";

Entry entries[IdleEffects::kMaxEntries];
u32 entry_count = 0;
Slot slots[IdleEffects::kSlotCount];
uptr last_view = 0;
bool is_paused = false;
bool is_list_read = false;
u32 pause_frames = 0;

core::Hook<bool(uptr, bool)> is_finished_hook;

bool IsFinishedHook(uptr view, bool keep_resources) {
  const bool result = is_finished_hook(view, keep_resources);
  if (result) is_paused = false;
  return result;
}

/// Goes over the space and the comma between two numbers.
void SkipComma(const c8*& p) {
  while (*p == ' ') p++;
  if (*p == ',') p++;
}

/// Reads the line `species,form,effect`.
bool ReadLine(const c8* line, Entry* entry) {
  const c8* p = line;
  s32 species;
  s32 form;
  s32 effect;
  s32 frames = 0;
  s32 size = 100;
  s32 place[3] = {0, 0, 0};
  if (!core::ParseInt(p, species, false)) return false;
  SkipComma(p);
  if (!core::ParseInt(p, form)) return false;
  SkipComma(p);
  if (!core::ParseInt(p, effect, false)) return false;
  SkipComma(p);
  // The frames are not needed: a line without them never starts again.
  if (!core::ParseInt(p, frames, false)) frames = 0;
  SkipComma(p);
  if (!core::ParseInt(p, size, false) || size <= 0) size = 100;
  for (s32& value : place) {
    SkipComma(p);
    if (!core::ParseInt(p, value)) value = 0;
  }
  if (species <= 0 || species > 0xFFFF || form < -1 || form > 0x7FFF ||
      effect > 0xFFFF || frames > 0xFFFF) {
    return false;
  }
  entry->species = static_cast<u16>(species);
  entry->form = static_cast<s16>(form);
  entry->effect = static_cast<u16>(effect);
  entry->frames = static_cast<u16>(frames);
  entry->size = static_cast<u16>(size > 0xFFFF ? 0xFFFF : size);
  entry->x = static_cast<s16>(place[0]);
  entry->y = static_cast<s16>(place[1]);
  entry->z = static_cast<s16>(place[2]);
  return true;
}

/// Reads the list of the effects. It is read when the first frame of a battle
/// finds the setting on, so a setting that the player changes in a battle
/// works at once.
void ReadList() {
  is_list_read = true;
  entry_count = 0;
  core::LineReader reader;
  if (!reader.Open(kListPath)) {
    ui::Log::Print(u"idle effects: the file of the list is missing");
    return;
  }
  c8 line[96];
  while (entry_count < IdleEffects::kMaxEntries &&
         reader.Next(line, sizeof(line))) {
    if (ReadLine(line, &entries[entry_count])) {
      entry_count++;
    } else {
      ui::Log::Print(u"idle effects: line %u is not valid",
                     reader.GetLineNumber());
    }
  }
  ui::Log::Print(u"idle effects: %u lines read", entry_count);
}

/// The entry of a species and a form: the one of the form first, then the one
/// for all the forms. Returns 0 when there is none.
const Entry* FindEntry(u32 species, u32 form) {
  const Entry* any = nullptr;
  for (u32 i = 0; i < entry_count; i++) {
    if (entries[i].species != species) continue;
    if (entries[i].form == static_cast<s16>(form)) return &entries[i];
    if (entries[i].form == -1 && any == nullptr) any = &entries[i];
  }
  return any;
}

/// Gives the effect the place of the middle of the Pokémon, and the place that
/// the list asks from this point. The height of the Pokémon in the units of the
/// battle is 100 times its size.
void Follow(uptr model, uptr effect, const Entry& entry) {
  f32 place[3] = {0.0f, 0.0f, 0.0f};
  const PointFunction point = reinterpret_cast<PointFunction>(
      READ32(READ32(model) + kModelPointFunction));
  point(model, kMiddlePoint, place);
  const SizeFunction get_size = reinterpret_cast<SizeFunction>(
      READ32(READ32(model) + kModelSizeFunction));
  const f32 unit = get_size(model)[0];
  f32* target = reinterpret_cast<f32*>(effect + kEffectPlaceOffset);
  target[0] = place[0] + entry.x * unit;
  target[1] = place[1] + entry.y * unit;
  target[2] = place[2] + entry.z * unit;
  WRITE8(effect + kEffectChangedOffset, 1);
}

/// Makes the effect of a file for a model.
uptr Make(uptr view, uptr model, const Entry& entry) {
  EffectDescription description = {};
  description.archive = READ32(view + kEffectArchiveOffset);
  description.file = entry.effect;
  description.use_temporary_memory = 0;
  description.loaded_data = 0;
  description.is_compressed = 1;
  if (description.archive == 0) return 0;
  const uptr list = READ32(view + kEffectListOffset);
  if (list == 0) return 0;
  const uptr effect = core::GameFunction<uptr(uptr, const void*, bool)>::Call(
      address::kCreateEffect, list, &description, false);
  if (effect == 0) return 0;
  const SizeFunction get_size = reinterpret_cast<SizeFunction>(
      READ32(READ32(model) + kModelSizeFunction));
  const SetSizeFunction set_size = reinterpret_cast<SetSizeFunction>(
      READ32(READ32(effect) + kEffectSizeFunction));
  const f32* base = get_size(model);
  const f32 factor = entry.size / 100.0f;
  const f32 size[3] = {base[0] * factor, base[1] * factor, base[2] * factor};
  set_size(effect, size, true);
  Follow(model, effect, entry);
  return effect;
}

/// Removes an effect: the list of the game deletes it at its next frame.
void Remove(Slot& slot) {
  if (slot.effect != 0) WRITE32(slot.effect + kEffectLifeOffset, 0);
  slot.effect = 0;
  slot.model = 0;
}
#endif
} // namespace

void IdleEffects::Initialize() {
#ifdef GAME_ORAS
  is_finished_hook.Install(address::kIsSequenceFinished, IsFinishedHook,
                           address::kVtable);
#endif
}

void IdleEffects::OnBattleStart() {
#ifdef GAME_ORAS
  entry_count = 0;
  for (Slot& slot : slots) slot = Slot();
  last_view = 0;
  is_paused = false;
  is_list_read = false;
#endif
}

void IdleEffects::OnChoreographyStart() {
#ifdef GAME_ORAS
  is_paused = true;
  pause_frames = 0;
#endif
}

void IdleEffects::Update(uptr view) {
#ifdef GAME_ORAS
  if (!Battle::GetInstance().idle_effects || view == 0) return;
  if (!is_list_read) ReadList();
  // A new battle has a new view: the effects of the old one are gone.
  if (view != last_view) {
    for (Slot& slot : slots) slot = Slot();
    last_view = view;
  }
  if (is_paused && ++pause_frames > kMaxPause) is_paused = false;
  for (u32 i = 0; i < kSlotCount; i++) {
    Slot& slot = slots[i];
    const uptr model = READ32(view + kModelTableOffset + 4 * i);
    s32 file = -1;
    const Entry* chosen = nullptr;
    if (model != 0 && READ8(model + kModelReadyOffset) != 0 &&
        READ8(model + kModelShownOffset) != 0 && !is_paused) {
      const Entry* entry = FindEntry(READ16(model + kModelSpeciesOffset),
                                     READ16(model + kModelFormOffset));
      if (entry != nullptr) {
        file = entry->effect;
        chosen = entry;
      }
    }
    const u32 state = model == 0 ? 0 : (READ16(model + kModelSpeciesOffset) << 16) |
                                         (READ8(model + kModelReadyOffset) << 8) |
                                         READ8(model + kModelShownOffset);
    if (model != slot.seen_model || state != slot.seen_state) {
      slot.seen_model = model;
      slot.seen_state = state;
      if (model != 0) {
        ui::Log::Print(u"idle effects: place %u species %u form %u ready %u shown %u effect %d",
                       i, READ16(model + kModelSpeciesOffset),
                       READ16(model + kModelFormOffset),
                       READ8(model + kModelReadyOffset),
                       READ8(model + kModelShownOffset), file);
      }
    }
    if (slot.effect != 0) {
      slot.age++;
      // An effect that ends alone leaves a dead object, so it never lives longer
      // than the time of the list (90 frames when the list gives none).
      const bool is_over = slot.age >= (slot.frames != 0 ? slot.frames : 90u);
      if (file < 0 || slot.model != model || slot.file != file || is_over) {
        Remove(slot);
      }
    }
    if (slot.effect == 0 && file >= 0) {
      slot.effect = Make(view, model, *chosen);
      slot.model = model;
      slot.file = static_cast<u16>(file);
      slot.frames = chosen->frames;
      slot.entry = chosen;
      slot.age = 0;
      continue;
    }
    if (slot.effect != 0) Follow(model, slot.effect, *slot.entry);
  }
#else
  (void)view;
#endif
}

} // namespace battle
