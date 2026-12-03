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
 * @file status_reaction.cc
 * @brief Changes how the status conditions act in a battle.
 *
 * The declarations are in battle/patch/status_reaction.h.
 */

#include "battle/patch/status_reaction.h"

#include "battle/address.h"
#include "core/game_function.h"
#include "core/hook.h"
#include "core/line_reader.h"
#include "battle/native/controller.h"
#include "battle/native/mutation.h"
#include "battle/native/pokemon.h"
#include <cstring>

#include "core/memory.h"
#include "renderer/patch/type_icon.h"
#include "ui/log.h"

namespace battle {

namespace {
#ifdef GAME_ORAS
constexpr const c16* kPath = u"sdmc:/sango-studio/status/reaction.csv";
constexpr const c16* kCustomPath = u"sdmc:/sango-studio/status/custom.csv";

// The settings. Each one has the number of the game as default.
enum Setting : u32 {
  kParalysisCannotMove,
  kParalysisSpeed,
  kSleepMinTurns,
  kSleepMaxTurns,
  kFreezeThaw,
  kBurnPhysicalDamage,
  kBurnHpLoss,
  kPoisonHpLoss,
  kBadPoisonHpLoss,
  kConfusionHitItself,
  kConfusionMinTurns,
  kConfusionMaxTurns,
  kInfatuationCannotMove,
  kSettingCount
};

struct Entry {
  const c8* key;
  u32 game;
  u32 max;
};

const Entry kEntries[kSettingCount] = {
    {"paralysis.cannot_move_percent", 25, 100},
    {"paralysis.speed_percent", 25, 255},
    {"sleep.min_turns", 2, 255},
    {"sleep.max_turns", 4, 255},
    {"freeze.thaw_percent", 20, 100},
    {"burn.physical_damage_percent", 50, 255},
    {"burn.hp_loss_denominator", 8, 255},
    {"poison.hp_loss_denominator", 8, 255},
    {"bad_poison.hp_loss_denominator", 16, 255},
    {"confusion.hit_itself_percent", 50, 100},
    {"confusion.min_turns", 2, 255},
    {"confusion.max_turns", 5, 255},
    {"infatuation.cannot_move_percent", 50, 100},
};

u32 values[kSettingCount];

// The status conditions of a Pokémon in a battle (see StatusCondition).
constexpr u32 kBurn = 4;
constexpr u32 kPoison = 5;
// In a Pokémon of a battle: the status conditions, and the turns of the bad
// poison.
constexpr u32 kStatusOffset = 0x1C;
constexpr u32 kBadPoisonTurnsOffset = 0xB9;
// A status condition is a number: the 3 low bits tell how it lasts, and the
// bad poison is a permanent condition that has 15 in the next 6 bits.
constexpr u32 kKindMask = 7;
constexpr u32 kPermanent = 1;
constexpr u32 kCountMask = 0x1F8;
constexpr u32 kBadPoisonMark = 0x78;
// The stat of a Pokémon of a battle that is the maximum HP.
constexpr u32 kMaxHp = 14;

core::Hook<u32(uptr, u32)> calc_status_damage_hook;

u32 DamageOf(uptr pokemon, u32 denominator) {
  const u32 max_hp = core::GameFunction<u32(uptr, u32)>::Call(
      address::kGetBattleStat, pokemon, kMaxHp);
  const u32 damage = max_hp / denominator;
  return damage == 0 ? 1 : damage;
}

// The damage at the end of a turn for a status condition. The game gives 0 when
// the Pokémon has not the condition.
u32 CalcStatusDamageHook(uptr pokemon, u32 status) {
  const u32 original = calc_status_damage_hook(pokemon, status);
  if (original == 0) return 0;
  if (status == kBurn) return DamageOf(pokemon, values[kBurnHpLoss]);
  if (status != kPoison) return original;
  const u32 poison = READ32(pokemon + kStatusOffset + 4 * kPoison);
  const bool is_bad = (poison & kKindMask) == kPermanent &&
                      (poison & kCountMask) == kBadPoisonMark;
  if (!is_bad) return DamageOf(pokemon, values[kPoisonHpLoss]);
  return DamageOf(pokemon, values[kBadPoisonHpLoss]) *
         READ8(pokemon + kBadPoisonTurnsOffset);
}

// The status condition that the user adds: the number of its place in the
// status conditions of a Pokémon (0 when there is none), read from the file at
// the start of a battle.
u32 custom_slot = 0;
// In the gauge: the Pokémon that it shows.
constexpr u32 kGaugePokemonOffset = 12;
constexpr u32 kStatusCount = 38;
// The first place that is not a status condition of the game or a condition
// with an own place in the code of the game (paralysis to infatuation).
constexpr u32 kFirstFreeSlot = 8;

core::Hook<void(uptr, u32)> gauge_set_sick_hook;

// The gauge shows the icon of a major status condition. A Pokémon that has the
// added condition and no other one shows the seventh icon.
void GaugeSetSickHook(uptr gauge, u32 sick) {
  if (sick == 0 && custom_slot != 0) {
    const uptr pokemon = READ32(gauge + kGaugePokemonOffset);
    if (pokemon != 0 &&
        (READ32(pokemon + kStatusOffset + 4 * custom_slot) & kKindMask) != 0) {
      renderer::TypeIcon::RequestCustomStatusIcon(true);
      // The icon of the paralysis is the one that the game asks for.
      gauge_set_sick_hook(gauge, 1);
      renderer::TypeIcon::RequestCustomStatusIcon(false);
      return;
    }
  }
  gauge_set_sick_hook(gauge, sick);
}

// What the added condition does besides its rules (see custom.csv).
bool stops_healing = false;
bool cancels_boosts = false;

/// True when the Pokémon (the native structure) has the added condition.
bool HasCustom(uptr pokemon) {
  return custom_slot != 0 && pokemon != 0 &&
         (READ32(pokemon + kStatusOffset + 4 * custom_slot) & kKindMask) != 0;
}

// The controller applies each change of the battle with this function.
core::Hook<void(Controller*, Mutation*)> apply_mutation_hook;

// A Pokémon that has the added condition gets no HP back: the amount is 0 and
// the game shows no message.
void ApplyMutationHook(Controller* controller, Mutation* mutation) {
  if (stops_healing && custom_slot != 0) {
    UID target = UID::None();
    bool is_heal = true;
    if (mutation->kind == MutationKind::kRecoverHp) {
      target = static_cast<RecoverHpMutation*>(mutation)->target_id;
    } else if (mutation->kind == MutationKind::kLifestealHeal) {
      target = static_cast<LifestealHealMutation*>(mutation)->healed_id;
    } else {
      is_heal = false;
    }
    if (is_heal && !target.IsNone()) {
      Pokemon* pokemon = controller->GetPokemon(target);
      if (HasCustom(reinterpret_cast<uptr>(pokemon))) {
        if (mutation->kind == MutationKind::kRecoverHp) {
          auto* recover = static_cast<RecoverHpMutation*>(mutation);
          recover->heal_amount = 0;
          recover->message.id = MutationMessageId::kNone;
        } else {
          auto* lifesteal = static_cast<LifestealHealMutation*>(mutation);
          lifesteal->heal_amount = 0;
          lifesteal->message.id = MutationMessageId::kNone;
        }
      }
    }
  }
  apply_mutation_hook(controller, mutation);
}

// The values of a Pokémon: Attack to Speed with the stat stages (the values 8
// to 12). The stages that raise a stat do not count when the Pokémon has the
// added condition.
constexpr u32 kFirstStatValue = 8;
constexpr u32 kLastStatValue = 12;
// The function that gives the value of a stat without the stages.
constexpr uptr kGetBaseValue = GAME_ADDRESS(0, 0x0076D8BC);
core::Hook<u32(uptr, u32)> get_value_hook;

u32 GetValueHook(uptr pokemon, u32 value_id) {
  const u32 value = get_value_hook(pokemon, value_id);
  if (!cancels_boosts || value_id < kFirstStatValue ||
      value_id > kLastStatValue || !HasCustom(pokemon)) {
    return value;
  }
  const u32 base =
      core::GameFunction<u32(uptr, u32)>::Call(kGetBaseValue, pokemon, value_id);
  return value > base ? base : value;
}

void ReadCustomFile() {
  custom_slot = 0;
  stops_healing = false;
  cancels_boosts = false;
  core::LineReader reader;
  if (!reader.Open(kCustomPath)) return;
  c8 line[64];
  while (reader.Next(line, sizeof(line))) {
    if (line[0] == '#' || line[0] == 0) continue;
    // "stops_healing,1" and "cancels_boosts,1": the other lines are "slot,n".
    bool* flag = nullptr;
    const c8* flag_key = nullptr;
    if (std::strncmp(line, "stops_healing,", 14) == 0) {
      flag = &stops_healing;
      flag_key = "stops_healing,";
    } else if (std::strncmp(line, "cancels_boosts,", 15) == 0) {
      flag = &cancels_boosts;
      flag_key = "cancels_boosts,";
    }
    if (flag != nullptr) {
      *flag = line[std::strlen(flag_key)] == '1';
      continue;
    }
    const c8 key[] = "slot,";
    u32 n = 0;
    while (key[n] != 0 && line[n] == key[n]) n++;
    s32 value;
    const c8* number = line + n;
    if (key[n] != 0 || !core::ParseInt(number, value, false) ||
        value < static_cast<s32>(kFirstFreeSlot) ||
        static_cast<u32>(value) >= kStatusCount) {
      ui::Log::Print(u"status custom: line %u is not valid",
                     reader.GetLineNumber());
      continue;
    }
    custom_slot = static_cast<u32>(value);
  }
}

void ReadFile() {
  for (u32 i = 0; i < kSettingCount; i++) values[i] = kEntries[i].game;
  core::LineReader reader;
  if (!reader.Open(kPath)) return;
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    u32 key_size = 0;
    while (line[key_size] != 0 && line[key_size] != ',') key_size++;
    bool is_known = false;
    for (u32 i = 0; i < kSettingCount && !is_known; i++) {
      const c8* key = kEntries[i].key;
      u32 n = 0;
      while (key[n] != 0 && n < key_size && key[n] == line[n]) n++;
      if (key[n] != 0 || n != key_size) continue;
      const c8* p = line + key_size;
      s32 value;
      if (*p == ',') p++;
      is_known = true;
      if (!core::ParseInt(p, value, false) || value < 0 ||
          static_cast<u32>(value) > kEntries[i].max) {
        ui::Log::Print(u"status reaction: line %u has a wrong number",
                       reader.GetLineNumber());
        continue;
      }
      values[i] = static_cast<u32>(value);
    }
    if (!is_known) {
      ui::Log::Print(u"status reaction: line %u is not valid",
                     reader.GetLineNumber());
    }
  }
  // A maximum that is smaller than the minimum: the game would swap them, and
  // the patch of the turns cannot. The minimum goes down.
  if (values[kSleepMinTurns] > values[kSleepMaxTurns]) {
    values[kSleepMinTurns] = values[kSleepMaxTurns];
  }
  if (values[kConfusionMinTurns] > values[kConfusionMaxTurns]) {
    values[kConfusionMinTurns] = values[kConfusionMaxTurns];
  }
  // A number of turns is at least 1, and the denominators are not 0.
  const Setting at_least_one[] = {kSleepMinTurns, kSleepMaxTurns,
                                  kConfusionMinTurns, kConfusionMaxTurns,
                                  kBurnHpLoss, kPoisonHpLoss, kBadPoisonHpLoss};
  for (Setting s : at_least_one) {
    if (values[s] == 0) values[s] = 1;
  }
}

// "cmp r0, #n"
u32 CompareR0(u32 n) { return 0xE3500000u | n; }
// "mov rd, #n"
u32 MoveImmediate(u32 reg, u32 n) { return 0xE3A00000u | (reg << 12) | n; }
// "add rd, rn, #n"
u32 AddImmediate(u32 rd, u32 rn, u32 n) {
  return 0xE2800000u | (rn << 16) | (rd << 12) | n;
}
constexpr u32 kMulR1R4R1 = 0xE0010194; // mul r1, r4, r1

// True when an earlier battle changed the code: then the code is written again
// also for the numbers of the game, because the file can have changed.
bool was_patched = false;
bool has_patched_now = false;

bool IsChanged(Setting s) {
  return was_patched || values[s] != kEntries[s].game;
}

// A patch writes one instruction when the number is not the one of the game.
void PatchWord(uptr address, u32 word, bool is_changed) {
  if (!is_changed) return;
  core::Write<u32>(address, word);
  has_patched_now = true;
}
#endif
} // namespace

void StatusReaction::Initialize() {
#ifdef GAME_ORAS
  for (u32 i = 0; i < kSettingCount; i++) values[i] = kEntries[i].game;
  calc_status_damage_hook.Install(address::kCalcStatusDamage,
                                  CalcStatusDamageHook, address::kVtable);
  gauge_set_sick_hook.Install(address::kGaugeSetSick, GaugeSetSickHook,
                              address::kVtable);
  apply_mutation_hook.Install(address::kControllerApplyMutation,
                              ApplyMutationHook, address::kVtable);
  get_value_hook.Install(address::kGetBattleStat, GetValueHook,
                         address::kVtable);
#endif
}

void StatusReaction::PatchLoad() {
#ifdef GAME_ORAS
  ReadFile();
  ReadCustomFile();
  has_patched_now = false;
  PatchWord(address::kParalysisCannotMoveCompare,
            CompareR0(values[kParalysisCannotMove]),
            IsChanged(kParalysisCannotMove));
  if (IsChanged(kParalysisSpeed)) {
    // The game multiplies the Speed by 25 with two additions: a multiplication
    // by the number of the file takes their place.
    PatchWord(address::kParalysisSpeedMultiply,
              MoveImmediate(1, values[kParalysisSpeed]), true);
    PatchWord(address::kParalysisSpeedMultiply + 4, kMulR1R4R1, true);
  }
  PatchWord(address::kFreezeThawCompare, CompareR0(values[kFreezeThaw]),
            IsChanged(kFreezeThaw));
  PatchWord(address::kBurnPhysicalDamage,
            MoveImmediate(0, values[kBurnPhysicalDamage]),
            IsChanged(kBurnPhysicalDamage));
  PatchWord(address::kConfusionHitItselfCompare,
            CompareR0(values[kConfusionHitItself]),
            IsChanged(kConfusionHitItself));
  PatchWord(address::kInfatuationCompare,
            CompareR0(values[kInfatuationCannotMove]),
            IsChanged(kInfatuationCannotMove));
  // The number of turns is the minimum plus a random number of 0 to
  // (maximum - minimum).
  if (IsChanged(kSleepMinTurns) || IsChanged(kSleepMaxTurns)) {
    const u32 range = values[kSleepMaxTurns] - values[kSleepMinTurns] + 1;
    PatchWord(address::kSleepTurnsRange, MoveImmediate(1, range), true);
    PatchWord(address::kSleepTurnsMinimum,
              AddImmediate(0, 0, values[kSleepMinTurns]), true);
    PatchWord(address::kYawnSleepTurnsRange, MoveImmediate(1, range), true);
    PatchWord(address::kYawnSleepTurnsMinimum,
              AddImmediate(5, 0, values[kSleepMinTurns]), true);
  }
  if (IsChanged(kConfusionMinTurns) || IsChanged(kConfusionMaxTurns)) {
    const u32 range =
        values[kConfusionMaxTurns] - values[kConfusionMinTurns] + 1;
    PatchWord(address::kConfusionTurnsRange, MoveImmediate(1, range), true);
    PatchWord(address::kConfusionTurnsMinimum,
              AddImmediate(0, 0, values[kConfusionMinTurns]), true);
  }
  if (has_patched_now) was_patched = true;
#endif
}

} // namespace battle
