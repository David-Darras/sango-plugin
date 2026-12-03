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
#include "core/memory.h"
#include "ui/log.h"

namespace battle {

namespace {
#ifdef GAME_ORAS
constexpr const c16* kPath = u"sdmc:/sango-studio/status/reaction.csv";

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
#endif
}

void StatusReaction::PatchLoad() {
#ifdef GAME_ORAS
  ReadFile();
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
