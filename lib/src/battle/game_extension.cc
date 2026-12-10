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
 * @file game_extension.cc
 * @brief Adds new moves and new abilities to the game.
 *
 * The declarations are in battle/patch/game_extension.h.
 */

#include "battle/patch/game_extension.h"
#include "battle/patch/dynamax.h"
#include "randomizer/randomizer.h"
#include "core/data_folder.h"
#include "battle/patch/item_extension.h"
#include "battle/patch/type_chart.h"
#include "battle/patch/trainer_class.h"
#include "battle/patch/studio_trainers.h"
#include "battle/patch/studio_status.h"
#include "battle/patch/trainer_model_extension.h"
#include "battle/patch/move_choreography.h"
#include "pokemon/patch/custom_shop.h"
#include "pokemon/patch/studio_formulas.h"

#include "core/constant/archive_id.h"
#include "core/hook.h"
#include "core/patch/text_editor.h"
#include "battle/native/broadcaster.h"
#include "battle/native/listener.h"
#include "battle/native/pokemon.h"
#include "battle/constant/priority_tier.h"
#include "pokemon/native/move_data.h"
#include "battle/address.h"
#include "pokemon/address.h"
#include "system/address.h"
#include "core/problems.h"
#include "ui/log.h"

namespace battle {

namespace {
core::Hook<void(MoveId, String*)> get_move_name_hook;
core::Hook<void(String*, AbilityId)> get_ability_name_hook;
core::Hook<void(String*, AbilityId)> get_ability_description_hook;
core::Hook<void(uptr, u32, u32)> set_ability_name_hook;
core::Hook<void(uptr, u32, u32)> set_move_name_hook;
core::Hook<void(Message*, u32, String*)> message_get_string_hook;
core::Hook<uptr(Pokemon*)> get_battle_ability_handler_hook;
core::Hook<uptr(Pokemon*, MoveId, u32)> get_battle_move_handler_hook;
core::Hook<void(uptr, u32, bool)> battle_load_animation_hook;
core::Hook<void(uptr, u32, u32, u32)> battle_load_effect_hook;
core::Hook<u32(uptr, MoveId)> load_move_data_hook;
} // namespace

// The text files of the game that hold move and ability names. The
// MessageGetStringHook below replaces the text of the new entries.
namespace {
// The game uses two text files for move names and two for item names.
constexpr u32 kMoveNameFile1 = 14;
constexpr u32 kMoveNameFile2 = 15;
constexpr u32 kMoveDescriptionFile = 16;
constexpr u32 kAbilityDescriptionFile = 36;
constexpr u32 kAbilityNameFile = 37;
constexpr u32 kTypeNameFile = 18;
// The text file of the names of the natures, and the one of the trainer memo of the summary screen. Sango
// Studio gives new names to the natures, and names to the new natures (25 to 31). The story texts use the
// same file numbers: the number of lines tells the files apart.
constexpr u32 kNatureNameFile = GAME_ADDRESS(47, 51);
constexpr u32 kTrainerMemoFile = GAME_ADDRESS(27, 28);
constexpr u32 kNatureNameLines = 26;
constexpr u32 kTrainerMemoLines = 90;
constexpr u32 kGameTypeCount = 18;
constexpr u32 kItemNameFile1 = 113;
constexpr u32 kItemNameFile2 = 116;
constexpr u32 kItemPluralFile = 115;
constexpr u32 kItemDescriptionFile = 117;
constexpr u32 kBagFile = 164;
constexpr u32 kTrainerClassFile = 21;

// The move that lends its data to a new move before patch_data runs.
constexpr u32 kTemplateMove = static_cast<u32>(MoveId::kPound);

// The texts of the battle are built in memory, and the file number is 0 (the
// same as the texts of the scripts). The texts "<Pokemon> used <move>!" have
// three texts for each move (the Pokemon of the player, a wild Pokemon, a
// Pokemon of the opponent): the text number is the move number times 3, plus
// 0, 1 or 2.
constexpr u32 kBattleAttackFile = 0;
constexpr u32 kAttackTextCount = 3;

// Replaces the first `from` in the text by `to`. The text can hold codes equal
// to 0 (the parameters of a tag): the length of the text is its `size`.
void ReplaceText(String* text, const c16* from, const c16* to) {
  const c16* source = text->GetBuffer();
  const u32 length_in = text->size;
  u32 from_length = 0;
  while (from[from_length] != 0) from_length++;
  u32 to_length = 0;
  while (to[to_length] != 0) to_length++;
  if (from_length == 0 || from_length > length_in) return;

  for (u32 start = 0; start + from_length <= length_in; start++) {
    u32 matched = 0;
    while (matched < from_length && source[start + matched] == from[matched]) {
      matched++;
    }
    if (matched != from_length) continue;

    const u32 length_out = length_in - from_length + to_length;
    if (length_out + 1 > text->capacity) return;
    c16 result[128];
    if (length_out + 1 > SIZE(result)) return;
    u32 length = 0;
    for (u32 i = 0; i < start; i++) result[length++] = source[i];
    for (u32 i = 0; i < to_length; i++) result[length++] = to[i];
    for (u32 i = start + from_length; i < length_in; i++) {
      result[length++] = source[i];
    }
    result[length] = 0;
    for (u32 i = 0; i <= length; i++) text->buffer[i] = result[i];
    text->size = static_cast<u16>(length);
    return;
  }
}
} // namespace

// Registration.
bool GameExtension::AddMove(const MoveSpec& spec) {
  auto& self = GetInstance();
  const u32 id = static_cast<u32>(spec.id);
  if (self.moves_.IsFull()) {
    core::Problems::Add(u"move %u: more than %u new moves", id, kMaxMoves);
    return false;
  }
  if (FindMove(spec.id) != nullptr) {
    core::Problems::Add(u"move %u: the id is used two times", id);
    return false;
  }
  if (id < static_cast<u32>(MoveId::kCount)) {
    core::Problems::Add(u"move %u: a move of the game has this id", id);
  }
  self.moves_.Add(spec);
  return true;
}

bool GameExtension::AddAbility(const AbilitySpec& spec) {
  auto& self = GetInstance();
  const u32 id = static_cast<u32>(spec.id);
  if (self.abilities_.IsFull()) {
    core::Problems::Add(u"ability %u: more than %u new abilities", id,
                        kMaxAbilities);
    return false;
  }
  if (FindAbility(spec.id) != nullptr) {
    core::Problems::Add(u"ability %u: the id is used two times", id);
    return false;
  }
  if (id < static_cast<u32>(AbilityId::kCount)) {
    core::Problems::Add(u"ability %u: an ability of the game has this id", id);
  }
  self.abilities_.Add(spec);
  return true;
}

bool GameExtension::UpdateAbility(const AbilitySpec& spec) {
  auto& self = GetInstance();
  AbilitySpec* current = self.abilities_.Find(
      [&spec](const AbilitySpec& entry) { return entry.id == spec.id; });
  if (current == nullptr) return false;
  *current = spec;
  return true;
}

bool GameExtension::ReplaceGameAbility(const AbilitySpec& spec) {
  if (UpdateAbility(spec)) return true;
  auto& self = GetInstance();
  if (self.abilities_.IsFull()) {
    core::Problems::Add(u"ability %u: more than %u new abilities",
                        static_cast<u32>(spec.id), kMaxAbilities);
    return false;
  }
  self.abilities_.Add(spec);
  return true;
}

bool GameExtension::ReplaceGameMove(MoveId move,
                                    const ReactionTable* reactions,
                                    u32 count) {
  auto& self = GetInstance();
  GameMoveReactions* entry = self.game_moves_.Find(
      [move](const GameMoveReactions& e) { return e.move == move; });
  if (entry != nullptr) {
    entry->reactions = reactions;
    entry->count = count;
    return true;
  }
  if (count == 0) return true;
  if (self.game_moves_.IsFull()) {
    core::Problems::Add(u"move %u: more than %u moves of the game with rules",
                        static_cast<u32>(move), kMaxGameMoves);
    return false;
  }
  self.game_moves_.Add(GameMoveReactions{move, reactions, count});
  return true;
}

bool GameExtension::UpdateMove(const MoveSpec& spec) {
  auto& self = GetInstance();
  MoveSpec* current = self.moves_.Find(
      [&spec](const MoveSpec& entry) { return entry.id == spec.id; });
  if (current == nullptr) return false;
  *current = spec;
  return true;
}

u32 GameExtension::GetLastMoveId() {
  u32 last = 0;
  for (const MoveSpec& spec : GetInstance().moves_) {
    if (static_cast<u32>(spec.id) > last) last = static_cast<u32>(spec.id);
  }
  return last;
}

u32 GameExtension::GetLastAbilityId() {
  u32 last = 0;
  for (const AbilitySpec& spec : GetInstance().abilities_) {
    if (static_cast<u32>(spec.id) > last) last = static_cast<u32>(spec.id);
  }
  return last;
}

bool GameExtension::UpdateType(const TypeSpec& spec) {
  auto& self = GetInstance();
  const u32 id = static_cast<u32>(spec.id);
  if (id >= kMaxTypes || !self.is_type_used_[id]) return false;
  self.types_[id] = spec;
  return true;
}

bool GameExtension::AddType(const TypeSpec& spec) {
  auto& self = GetInstance();
  const u32 id = static_cast<u32>(spec.id);
  if (id == kGameTypeCount || id >= kMaxTypes) {
    core::Problems::Add(u"type %u: use 0 to 17 or 19 to 31", id);
    return false;
  }
  if (self.is_type_used_[id]) {
    core::Problems::Add(u"type %u: the id is used two times", id);
    return false;
  }
  self.types_[id] = spec;
  self.is_type_used_[id] = true;
  return true;
}

bool GameExtension::GetTypeIconPath(const TypeSpec& spec, c16* path,
                                    u32 capacity) {
  static const c16 kFolder[] = SANGO_DATA_PATH(u"types/");
  static const c16 kExtension[] = u".bclim";
  if (spec.icon_path != nullptr) {
    u32 at = 0;
    for (const c16* c = spec.icon_path; *c != 0; c++) {
      if (at + 1 >= capacity) return false;
      path[at++] = *c;
    }
    path[at] = 0;
    return true;
  }
  if (spec.name == nullptr) return false;
  u32 length = 0;
  for (const c16* c = kFolder; *c != 0; c++) {
    if (length + 1 >= capacity) return false;
    path[length++] = *c;
  }
  for (const c16* c = spec.name; *c != 0; c++) {
    if (length + 1 >= capacity) return false;
    path[length++] = *c;
  }
  for (const c16* c = kExtension; *c != 0; c++) {
    if (length + 1 >= capacity) return false;
    path[length++] = *c;
  }
  path[length] = 0;
  return true;
}

const TypeSpec* GameExtension::FindType(u32 id) {
  auto& self = GetInstance();
  return id < kMaxTypes && self.is_type_used_[id] ? &self.types_[id] : nullptr;
}

u32 GameExtension::GetTypeListSize() {
  auto& self = GetInstance();
  u32 size = kGameTypeCount + 1;
  for (u32 i = kGameTypeCount + 1; i < kMaxTypes; i++) {
    if (self.is_type_used_[i]) size = i + 1;
  }
  return size;
}

void GameExtension::SetTypeChart(const TypeMultiplier* table, u32 type_count) {
  TypeChart::SetTable(table, type_count);
}

const MoveSpec* GameExtension::FindMove(MoveId id) {
  auto& self = GetInstance();
  return self.moves_.Find([id](const MoveSpec& spec) { return spec.id == id; });
}

const AbilitySpec* GameExtension::FindAbility(AbilityId id) {
  auto& self = GetInstance();
  return self.abilities_.Find(
      [id](const AbilitySpec& spec) { return spec.id == id; });
}

// Hooks.
void GameExtension::Initialize() {
  get_move_name_hook.Install(pokemon::address::kGetMoveName, GetMoveNameHook);
  get_ability_name_hook.Install(pokemon::address::kGetAbilityName,
                                GetAbilityNameHook);
  get_ability_description_hook.Install(pokemon::address::kGetAbilityDescription,
                                       GetAbilityDescriptionHook);
  set_ability_name_hook.Install(pokemon::address::kSetAbilityName,
                                SetAbilityNameHook);
  set_move_name_hook.Install(pokemon::address::kSetMoveName, SetMoveNameHook);
  message_get_string_hook.Install(sys::address::kMessageGetString,
                                  MessageGetStringHook);
  // The battle code is loaded only during a battle: PatchBattleLoad()
  // enables these hooks when a battle starts.
  get_battle_ability_handler_hook.Install(address::kRegisterAbilityListener,
                                          GetBattleAbilityHandlerHook,
                                          address::kVtable);
  get_battle_move_handler_hook.Install(address::kRegisterMoveListener,
                                       GetBattleMoveHandlerHook,
                                       address::kVtable);
  battle_load_animation_hook.Install(address::kLoadAnimation,
                                     BattleLoadAnimationHook, address::kVtable);
  battle_load_effect_hook.Install(address::kLoadEffect, BattleLoadEffectHook,
                                  address::kVtable);
  load_move_data_hook.Install(pokemon::address::kLoadMoveData, LoadMoveData);
}

void GameExtension::BattleLoadEffectHook(uptr self, u32 archive_id,
                                         u32 file_id, u32 type) {
  if (MoveChoreographies::AreEffectsOnDemand() &&
      archive_id == static_cast<u32>(core::ArchiveId::kMoveEffectParticle)) {
    return;
  }
  battle_load_effect_hook(self, archive_id, file_id, type);
}

void GameExtension::BattleLoadAnimationHook(uptr self, u32 id, bool is_move) {
  TrainerModelExtension::OnPlaySequence(self, id, is_move);
  MoveChoreographies::LoadEffectsOnDemand(false);
  // The scratch file is the one of the plugin, unless a new move of the studio
  // asks for another one below.
  MoveChoreographies::ForgetStudioFile();
  // A new move has an id after the last animation of the game: the game
  // would not take it for a move.
  const bool is_new_move =
      is_move && FindMove(static_cast<MoveId>(id)) != nullptr;
  if (kMoveChoreographyCount != 0) is_move = id < kMoveChoreographyCount;
  if (is_move || is_new_move) {
    is_move = true;
    const MoveId move = static_cast<MoveId>(id);
    // A choreography of the code of the plugin comes first, then the variant of
    // the species of the attacker, then the file of the move.
    if (!MoveChoreographies::Resolve(move, &id, &is_move)) {
      const MoveSpec* spec = FindMove(move);
      if (spec == nullptr || spec->patch_animation == nullptr) {
        MoveChoreographies::UseSpeciesVariant(self, move, &id, &is_move);
      }
    }
  }
  if (is_move) {
    const MoveSpec* spec = FindMove(static_cast<MoveId>(id));
    if (spec != nullptr && spec->patch_animation != nullptr) {
      spec->patch_animation(id, is_move);
    } else if (spec != nullptr) {
      // A new move without an animation: the game has no animation for its
      // number, so it plays the animation of a simple move. A move that has a
      // choreography file of Sango Studio plays that file.
      const u32 file = MoveChoreographies::StudioFile(static_cast<MoveId>(id));
      // The log shows the number of the file, or 0 when it is not on the SD
      // card (Tackle).
      ui::Log::Print(u"New move %d: Studio choreography file %d", (s32)id,
                     (s32)file);
      if (file != 0) {
        // The game takes a number after its moves as the number of a file of
        // the archive of the animations: it would play the file 900, a Mega
        // Evolution. A number after the files of the archive is not played
        // either. The game plays the scratch file, like the choreographies
        // that the plugin makes, and reads the file of the studio instead.
        MoveChoreographies::UseStudioFile(file, &id, &is_move);
      } else {
        id = static_cast<u32>(MoveId::kTackle);
      }
    }
  }
  battle_load_animation_hook(self, id, is_move);
}

// The game reads the data of a move into a work buffer: the data pointer is
// at self + 8 and the move id at self + 4. For a new move, the game loads the
// template move, then patch_data edits the copy and the id is set back.
u32 GameExtension::LoadMoveData(uptr self, MoveId move_id) {
  const MoveSpec* spec = FindMove(move_id);

  const MoveId id =
      spec != nullptr ? static_cast<MoveId>(kTemplateMove) : move_id;
  u32 result = load_move_data_hook(self, id);

  if (spec != nullptr) {
    if (spec->patch_data != nullptr) {
      auto& move = *(pokemon::MoveData*)(READ32(self + 8));
      spec->patch_data(move);
    }
    WRITE16(self + 4, static_cast<u16>(move_id));
  }
  randomizer::Randomizer::PatchMove(
      move_id, *(pokemon::MoveData*)(READ32(self + 8)));
  const auto& on_move_data = GetInstance().on_move_data;
  if (!on_move_data.IsEmpty()) {
    on_move_data.Emit(move_id, (pokemon::MoveData*)(READ32(self + 8)));
  }
  return result;
}

bool GameExtension::PatchMoveName(MoveId move, String* output) {
  const MoveSpec* spec = FindMove(move);
  if (spec == nullptr) return false;
  output->Set(spec->name);
  return true;
}

bool GameExtension::PatchMoveDescription(MoveId move, String* output) {
  const MoveSpec* spec = FindMove(move);
  if (spec == nullptr) return false;
  output->Set(spec->description);
  return true;
}

bool GameExtension::PatchAbilityName(AbilityId ability, String* output) {
  const AbilitySpec* spec = FindAbility(ability);
  // An ability of the game with new reactions keeps its name.
  if (spec == nullptr || spec->name == nullptr || spec->name[0] == 0) {
    return false;
  }
  output->Set(spec->name);
  return true;
}

// The name of a type: a new type has no text in the file of the game.
bool GameExtension::PatchTypeName(u32 type, String* output) {
  const TypeSpec* spec = FindType(type);
  if (spec == nullptr || spec->name == nullptr) return false;
  output->Set(spec->name);
  return true;
}

bool GameExtension::PatchAbilityDescription(AbilityId ability, String* output) {
  const AbilitySpec* spec = FindAbility(ability);
  if (spec == nullptr || spec->description == nullptr ||
      spec->description[0] == 0) {
    return false;
  }
  output->Set(spec->description);
  return true;
}

// The game registers one listener for the ability of each Pokemon in battle.
// For a new ability, the listener gets the reactions of the AbilitySpec.
uptr GameExtension::GetBattleAbilityHandlerHook(Pokemon* pkm) {
  // The rules of the status condition that Sango Studio adds.
  StudioStatus::RegisterFor(pkm);
  // The reactions of Dynamax for the Pokémon of the player.
  Dynamax::RegisterFor(pkm);
  // The effects of the start of the battle that a trainer of Sango Studio
  // asks for: the first Pokémon that enters gets one more listener.
  if (StudioTrainers::WantsStartListener()) {
    StudioTrainers::StartListenerMade();
    u32 count = 0;
    const ReactionTable* table = StudioTrainers::StartReactions(&count);
    Broadcaster::RegisterReactions(ListenerSource::kAbility, 0xFFFE,
                                   PriorityTier::kActiveMoveDefault, 1000,
                                   UID{pkm->uid}, table, count);
  }
  // An ability of the game without reactions runs the code of the game.
  const AbilitySpec* spec = FindAbility(pkm->ability);
  if (spec != nullptr &&
      (spec->reaction_count != 0 || pkm->ability >= AbilityId::kCount)) {
    return Broadcaster::RegisterReactions(
        ListenerSource::kAbility, static_cast<u32>(pkm->ability),
        PriorityTier::kActiveMoveDefault, 1000, UID{pkm->uid},
        spec->reactions, spec->reaction_count);
  }
  return get_battle_ability_handler_hook(pkm);
}

// The game registers one listener for the move that a Pokemon uses. For a new
// move, the listener gets the reactions of the MoveSpec.
uptr GameExtension::GetBattleMoveHandlerHook(Pokemon* pkm, MoveId move,
                                             u32 x) {
  const MoveSpec* spec = FindMove(move);
  if (spec != nullptr) {
    return Broadcaster::RegisterReactions(
        ListenerSource::kActiveMove, static_cast<u32>(move),
        PriorityTier::kActiveMoveDefault, x, UID{pkm->uid},
        spec->reactions, spec->reaction_count);
  }
  // A move of the game with the reactions of Sango Studio: they replace the
  // code of the game.
  const GameMoveReactions* game = GetInstance().game_moves_.Find(
      [move](const GameMoveReactions& e) { return e.move == move; });
  if (game != nullptr && game->count != 0) {
    return Broadcaster::RegisterReactions(
        ListenerSource::kActiveMove, static_cast<u32>(move),
        PriorityTier::kActiveMoveDefault, x, UID{pkm->uid}, game->reactions,
        game->count);
  }
  return get_battle_move_handler_hook(pkm, move, x);
}

namespace {
INLINE bool IsTextFile(const Message* msg, u32 file, u32 lines) {
  return msg->file_id == file && msg->data_header != nullptr &&
         msg->data_header->num_strings == lines;
}

// True when the caller is the code of the summary screen that asks for the sentence of the nature: the number
// of the line is then the number of the nature. The test reads the four instructions before the call, the
// same in the two games. The address of this code changes with the place of its module.
bool IsNatureMemoCall(const void* return_address) {
  static const u32 kCode[] = {0xE5943010, 0xE1A01000, 0xE1A02006, 0xE1A00003};
  const u32* code = static_cast<const u32*>(return_address) - (SIZE(kCode) + 1);
  for (u32 i = 0; i < SIZE(kCode); i++) {
    if (code[i] != kCode[i]) return false;
  }
  return true;
}

INLINE bool IsTypeFile(const Message* msg) {
  if (msg->file_id == kTypeNameFile) return true;
  if (msg->data_header != nullptr &&
      msg->data_header->num_strings == kGameTypeCount) {
    return true;
  }
  return false;
}
} // namespace

void GameExtension::MessageGetStringHook(Message* self, u32 str_id,
                                         String* output) {
  // Trainer memo in Pokemon summary: "Jolly nature." -> replaces with custom nature name. The first lines of
  // the file are the sentences of the 25 natures of the game. Other sentences come after them: a new nature
  // has its sentence from the plugin.
  if (IsTextFile(self, kTrainerMemoFile, kTrainerMemoLines)) {
    const bool is_game = str_id < pokemon::StudioFormulas::kGameNatures;
    const bool is_new = !is_game && IsNatureMemoCall(__builtin_return_address(0));
    if ((is_game || is_new) &&
        pokemon::StudioFormulas::PatchNatureTrainerMemo(str_id, output)) {
      core::TextEditor::OnString(self, str_id, output);
      return;
    }
    if (is_new) {
      output->Set(u"");
      return;
    }
  }
  // A nature has the name of natures.csv of Sango Studio, when the file has one.
  if (IsTextFile(self, kNatureNameFile, kNatureNameLines) &&
      pokemon::StudioFormulas::PatchNatureName(str_id, output)) {
    core::TextEditor::OnString(self, str_id, output);
    return;
  }
  // The text file of the types has 18 texts: a new type has its name here,
  // and the game does not read its text.
  if (IsTypeFile(self) && str_id >= kGameTypeCount &&
      PatchTypeName(str_id, output)) {
    core::TextEditor::OnString(self, str_id, output);
    return;
  }
  // A new move has no text "<Pokemon> used <move>!" in the file of the game:
  // the plugin takes the text of a simple move and changes the name.
  if (self->file_id == kBattleAttackFile) {
    const MoveSpec* spec =
        FindMove(static_cast<MoveId>(str_id / kAttackTextCount));
    if (spec != nullptr) {
      message_get_string_hook(
          self, kTemplateMove * kAttackTextCount + str_id % kAttackTextCount,
          output);
      c16 template_name[48] = {};
      String name;
      name.buffer = template_name;
      name.capacity = SIZE(template_name);
      name.size = 0;
      GetMoveName().GetString(kTemplateMove, &name);
      ReplaceText(output, template_name, spec->name);
      core::TextEditor::OnString(self, str_id, output);
      return;
    }
  }
  message_get_string_hook(self, str_id, output);
  switch (ItemExtension::ResolveTextFile(self->file_id)) {
    case kMoveNameFile1:
    case kMoveNameFile2:
      PatchMoveName(static_cast<MoveId>(str_id), output);
      break;
    case kMoveDescriptionFile:
      PatchMoveDescription(static_cast<MoveId>(str_id), output);
      break;
    case kAbilityDescriptionFile:
      PatchAbilityDescription(static_cast<AbilityId>(str_id), output);
      break;
    case kAbilityNameFile:
      PatchAbilityName(static_cast<AbilityId>(str_id), output);
      break;
    case kTypeNameFile:
      PatchTypeName(str_id, output);
      break;
    case kTrainerClassFile:
      TrainerClasses::PatchTitle(str_id, output);
      break;
    case kItemNameFile1:
    case kItemNameFile2:
    case kItemPluralFile:
      if (!ItemExtension::PatchName(static_cast<ItemId>(str_id), output)) {
        pokemon::CustomShop::PatchItemName(static_cast<ItemId>(str_id), output);
      }
      break;
    case kItemDescriptionFile:
      ItemExtension::PatchDescription(static_cast<ItemId>(str_id), output);
      break;
    case kBagFile:
      ItemExtension::PatchUseMessage(kBagFile, str_id, output);
      break;
    default:
      break;
  }
  // The last step: the text editor sees the text with the patches above, and
  // replaces it when the player changed it.
  core::TextEditor::OnString(self, str_id, output);
}

void GameExtension::SetAbilityNameHook(uptr self, u32 archive, u32 ability) {
  set_ability_name_hook(self, archive, ability);
  String* output = (String*)READ32(READ32(self + 8) + 12 * archive);
  PatchAbilityName(static_cast<AbilityId>(ability), output);
}

void GameExtension::SetMoveNameHook(uptr self, u32 archive, u32 move) {
  set_move_name_hook(self, archive, move);
  String* output = (String*)READ32(READ32(self + 8) + 12 * archive);
  PatchMoveName(static_cast<MoveId>(move), output);
}

void GameExtension::GetAbilityNameHook(String* output, AbilityId ability) {
  if (PatchAbilityName(ability, output) || ability >= AbilityId::kCount) return;
  GetAbilityName().GetString(static_cast<u8>(ability), output);
}

void GameExtension::GetMoveNameHook(MoveId move, String* output) {
  if (PatchMoveName(move, output) || move >= MoveId::kCount) return;
  GetMoveName().GetString(static_cast<u16>(move), output);
}

void GameExtension::GetAbilityDescriptionHook(String* output,
                                              AbilityId ability) {
  if (PatchAbilityDescription(ability, output) || ability >= AbilityId::kCount)
    return;
  GetAbilityDescription().GetString(static_cast<u8>(ability), output);
}
} // namespace battle
