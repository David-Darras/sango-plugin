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
 * @file studio_status.cc
 * @brief The rules of the status condition that Sango Studio adds.
 *
 * The declarations and the layout of the file are in
 * battle/patch/studio_status.h.
 */

#include "battle/patch/studio_status.h"

#include <cstring>

#include "battle/constant/priority_tier.h"
#include "battle/native/broadcaster.h"
#include "battle/native/controller.h"
#include "battle/native/listener.h"
#include "battle/native/pokemon.h"
#include "battle/native/reaction_table.h"
#include "battle/patch/studio_rules.h"
#include "core/problems.h"
#include "system/native/file.h"

namespace battle {
namespace {

constexpr const c16* kPath = u"sdmc:/sango-studio/status/custom_rules.bin";
constexpr const c8* kReloadPath = "status/custom_rules.bin";
constexpr u32 kHeaderSize = 8;
constexpr u8 kVersion = 1;
constexpr u32 kMaxFileSize = 4 * 1024;
/// The id that the listener has as a source: no ability uses it.
constexpr u32 kSourceId = 0xFFFD;

u8 file_buffer[kMaxFileSize];
u32 rule_count = 0;
studio::Rule rules[StudioStatus::kMaxRules];
ReactionTable table[StudioStatus::kMaxRules];

/// The listener that each Pokémon of the battle has (by battle id), or null.
constexpr u32 kOwnerCount = 32;
const Listener* registered[kOwnerCount];

/// The reaction of the rule number kRule.
template <u32 kRule>
void RunRule(Listener*, Controller* controller, UID owner, s32* local_state) {
  if (kRule >= rule_count) return;
  studio::Execute(rules, kRule, controller, owner, local_state);
}

const Reaction kReactions[StudioStatus::kMaxRules] = {
    RunRule<0>, RunRule<1>, RunRule<2>, RunRule<3>,
    RunRule<4>, RunRule<5>, RunRule<6>, RunRule<7>,
};

void Load() {
  const u32 size = sys::File::ReadAll(kPath, file_buffer, kMaxFileSize);
  if (size == 0) {
    rule_count = 0;
    return;
  }
  if (size < kHeaderSize || std::memcmp(file_buffer, "SSTR", 4) != 0 ||
      file_buffer[4] != kVersion ||
      file_buffer[6] > StudioStatus::kMaxRules) {
    core::Problems::Add(u"status rules: the file is not valid");
    return;
  }
  // Read into a copy: a wrong file must not break the rules that work.
  static studio::Rule fresh[StudioStatus::kMaxRules];
  const u32 count = file_buffer[6];
  studio::Reader reader(file_buffer + kHeaderSize, size - kHeaderSize);
  if (!studio::ReadRules(&reader, count, fresh)) {
    core::Problems::Add(u"status rules: the file is cut or has a wrong value");
    return;
  }
  for (u32 i = 0; i < count; i++) {
    rules[i] = fresh[i];
    table[i].moment = static_cast<MomentKind>(rules[i].moment);
    table[i].reaction = kReactions[i];
  }
  rule_count = count;
}

} // namespace

void StudioStatus::LoadAll() {
#ifdef GAME_ORAS
  Load();
#endif
}

bool StudioStatus::Owns(const c8* path) {
  return std::strcmp(path, kReloadPath) == 0;
}

void StudioStatus::Apply(const c8* path) {
#ifdef GAME_ORAS
  if (Owns(path)) Load();
#endif
}

void StudioStatus::StartBattle() {
  for (u32 i = 0; i < kOwnerCount; i++) registered[i] = nullptr;
}

void StudioStatus::RegisterFor(Pokemon* pokemon) {
#ifdef GAME_ORAS
  if (rule_count == 0 || pokemon == nullptr) return;
  const u32 uid = pokemon->uid;
  if (uid >= kOwnerCount) return;
  // The game can ask for the listener of a Pokémon more than one time (when it
  // enters the battle again): a second listener would run each rule twice.
  const Listener* old = registered[uid];
  if (old != nullptr && old->is_active && !old->pending_removal &&
      old->source == ListenerSource::kAbility && old->source_id == kSourceId &&
      old->owner_id == uid) {
    return;
  }
  registered[uid] = Broadcaster::Register(
      ListenerSource::kAbility, kSourceId, PriorityTier::kActiveMoveDefault,
      1000, UID{pokemon->uid}, table, rule_count);
#else
  (void)pokemon;
#endif
}

} // namespace battle
