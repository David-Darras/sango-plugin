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
 * @file dynamax.cc
 * @brief Dynamax: a big Pokémon with more HP for three turns.
 *
 * The declarations are in battle/patch/dynamax.h.
 */

#include "battle/patch/dynamax.h"

#include "battle/address.h"
#include "battle/constant/listener_source.h"
#include "battle/constant/moment_kind.h"
#include "battle/constant/priority_tier.h"
#include "battle/native/broadcaster.h"
#include "battle/native/controller.h"
#include "battle/native/base_model.h"
#include "battle/native/manager.h"
#include "battle/patch/battle.h"
#include "core/game_function.h"
#include "core/hook.h"
#include "core/memory.h"
#include "core/native/process_manager.h"
#include "renderer/native/h3d_model.h"
#include "renderer/patch/lighting.h"
#include "system/native/touch_screen.h"
#include "ui/log.h"

namespace battle {

namespace {
#ifdef GAME_ORAS
/// The numbers of the panes of the three skins of the Dynamax button in the
/// layout (see the Layout module of Sango Studio, `FIRST_NEW_PANE` and
/// `NAMES_PER_BUTTON`): ready, bright and off.
constexpr u32 kPaneReady = 138;
constexpr u32 kPaneBright = 142;
constexpr u32 kPaneOff = 146;
/// The button blinks between ready and bright: the frames of one skin. After
/// a touch it stays bright until a second touch or the start of Dynamax.
constexpr u32 kBlinkFrames = 10;
/// The area of the button on the touch screen, in pixels: the middle of the
/// button is 30 pixels to the right of the middle of the screen, it is 112
/// pixels wide and 67 high, and it stands on the bottom of the screen.
constexpr s32 kAreaLeft = 134;
constexpr s32 kAreaRight = 246;
constexpr s32 kAreaTop = 172;

/// The size of the Pokémon and the HP that Dynamax gives, in 1/1000.
constexpr u32 kGrowth = 10000;
constexpr u32 kHpBoost = 1500;
/// The turns of Dynamax, and the frames that the growth takes.
constexpr s32 kTurns = 3;
constexpr u32 kGrowFrames = 30;
/// The distance of the camera to the middle of the two Pokémon, as a part of the distance between them (in 1/1000), and 60 more.
constexpr u32 kCameraBack = 3200;
/// How far the Pokémon goes back, away from the opponent (a part of the distance between the two, in 1/1000).
constexpr u32 kPushBack = 800;

// Offsets in the view of the battle, and in the model of a Pokémon (a
// BaseModel: its scale is at +52 and its "update" byte at +76).
// The sequence of the move choice: 0 while it waits for the player.
constexpr uptr kSequenceOffset = 0x104;
constexpr uptr kModelTableOffset = 0x100;
constexpr u32 kModelCount = 6;
constexpr uptr kModelScaleOffset = 52;
constexpr uptr kModelOffsetOffset = 4; // position (the same numbers as the camera)
constexpr uptr kModelUpdateOffset = 76;
constexpr uptr kModelSpeciesOffset = 0x170;

/// The red light of Dynamax: dark, a little red.
constexpr f32 kAmbient[3] = {0.65f, 0.15f, 0.15f};
constexpr f32 kDiffuse[3] = {1.00f, 0.30f, 0.28f};
/// The color that the Pokémon is multiplied by (0 to 255): dark red.
constexpr u8 kTint[3] = {255, 95, 95};

core::Hook<void(uptr)> select_update_hook;

bool is_requested = false; ///< The player touched the button: the next turn starts Dynamax.
bool is_used = false;      ///< The player used Dynamax in this battle.
bool is_active = false;    ///< The Pokémon is big now.
bool is_ending = false;    ///< The Pokémon shrinks: Dynamax is over, the animation runs back.
u32 ending_frames = 0;
bool is_hp_normal = true;  ///< The HP are the ones of the game again.
u8 active_uid = 0;         ///< The Pokémon that is big.
s32 turns_left = 0;
bool is_turn_counted = false; ///< This turn already took one turn of Dynamax.
u16 normal_max_hp = 0;
u32 frames = 0;            ///< The frames since the start.
f32 normal_scale[3] = {1.0f, 1.0f, 1.0f};
uptr scaled_model = 0;
u32 button_frames = 0; ///< The frames that the button has been shown.
f32 normal_offset[3] = {0.0f, 0.0f, 0.0f};
f32 push_dir[3] = {0.0f, 0.0f, 0.0f}; ///< The way back of the Pokémon (flat).
f32 push_length = 0.0f;               ///< The length of the push at the end.
renderer::H3dModel* tinted_foe = nullptr; ///< The model of the opponent, with the same color.
renderer::H3dModel* tinted_model = nullptr; ///< The model with the dark red color.
bool has_light = false; ///< Dynamax changed the lights and has not given them back.
bool has_camera = false; ///< The camera of the game that Dynamax keeps (frozen).
uptr last_view = 0;
f32 middle[3] = {0.0f, 0.0f, 0.0f}; ///< The middle of the two Pokémon.
f32 line[3] = {0.0f, 0.0f, 1.0f};   ///< From the Pokémon of the player to the opponent (flat).
f32 gap = 0.0f;                     ///< The distance between the two Pokémon (flat).
Vec3 base_position;
Vec3 base_target;
bool was_down = false;
bool press_inside = false;
s32 last_x = 0;
s32 last_y = 0;
// The lights that were set before Dynamax.
bool had_ambient = false;
bool had_diffuse = false;
Color old_ambient;
Color old_diffuse;

f32 ToFloat(u32 bits) {
  f32 value;
  __builtin_memcpy(&value, &bits, sizeof(value));
  return value;
}

u32 ToBits(f32 value) {
  u32 bits;
  __builtin_memcpy(&bits, &value, sizeof(bits));
  return bits;
}

/// A Pokémon of the team of the player, by its number (the server or the client
/// copy), or null.
Pokemon* FindPokemon(bool is_server, u8 uid) {
  const Team& team = Manager::GetTeam(is_server, 0);
  for (u32 i = 0; i < team.count; i++) {
    if (team.pokemon[i] != nullptr && team.pokemon[i]->uid == uid) {
      return team.pokemon[i];
    }
  }
  return nullptr;
}

/// True when the Pokémon is in the team of the player (the server copy).
bool IsPlayerPokemon(const Pokemon* pokemon) {
  // The game can give the copy of the server or the copy of the client: both
  // are in the team of the player, and a number is the same in both.
  for (u32 side = 0; side < 2; side++) {
    const Team& team = Manager::GetTeam(side == 0, 0);
    for (u32 i = 0; i < team.count; i++) {
      if (team.pokemon[i] == pokemon) return true;
    }
  }
  return false;
}

/// The model of a Pokémon: the first model that has its species.
uptr FindModel(uptr view, const Pokemon& pokemon) {
  for (u32 i = 0; i < kModelCount; i++) {
    const uptr model = READ32(view + kModelTableOffset + 4 * i);
    if (model != 0 &&
        READ16(model + kModelSpeciesOffset) == static_cast<u16>(pokemon.species)) {
      return model;
    }
  }
  return 0;
}

void ScaleHp(Pokemon& pokemon, u32 numerator, u32 denominator) {
  const u32 hp = pokemon.hp;
  pokemon.hp = static_cast<u16>(hp == 0 ? 0 : (hp * numerator + denominator - 1) / denominator);
  pokemon.max_hp = static_cast<u16>((pokemon.max_hp * numerator + denominator - 1) / denominator);
}

/// Gives the light and the camera back. The HP are not touched.
void RestoreView() {
  has_camera = false;
  has_light = false;
  auto& light = renderer::Lighting::GetInstance();
  if (had_ambient) {
    light.SetAmbient(old_ambient.r, old_ambient.g, old_ambient.b, old_ambient.a);
  } else {
    light.ResetAmbient();
  }
  if (had_diffuse) {
    light.SetDiffuse(old_diffuse.r, old_diffuse.g, old_diffuse.b, old_diffuse.a);
  } else {
    light.ResetDiffuse();
  }
}

// The color stages of a model (see the setters of the game at the start of
// a model): the state of a material has 372 bytes (the stages, 36 bytes each,
// then the constants of the stages), the constant colors are in a table of
// pointers (six colors for each material) and in an array of 340 bytes for
// each material.
constexpr uptr kStatesOffset = 0x6C;
constexpr uptr kConstantTableOffset = 0x68;
constexpr uptr kColorsOffset = 0x30;
constexpr u32 kStateSize = 372;
constexpr u32 kColorsSize = 340;
constexpr u32 kConstantColorsOffset = 36;
constexpr u32 kStageSize = 36;
constexpr u32 kStageSlotOffset = 0x118;
constexpr u32 kStages = 6;
constexpr u32 kMaxMaterials = 16;

/// What a model had before the tint: the exact numbers, so that they come back
/// the same (a constant color is shared between the stages of the model).
struct SavedModel {
  u32 count = 0;
  u8 state[kMaxMaterials][kStateSize];
  u32 constants[kMaxMaterials][6];
  u32 colors[kMaxMaterials][6];
};
SavedModel saved_player;
SavedModel saved_foe;

/// Multiplies the colors of the model of a Pokémon by a color (0 to 255),
/// with the last stage of its combiner. The model before is kept in `saved`.
void TintModel(renderer::H3dModel* model, SavedModel* saved, u8 r, u8 g, u8 b) {
  if (model == nullptr || saved->count != 0) return;
  const uptr base = reinterpret_cast<uptr>(model);
  const uptr states = READ32(base + kStatesOffset);
  const uptr table = READ32(base + kConstantTableOffset);
  const uptr colors = READ32(base + kColorsOffset);
  s32 count = model->GetMaterialCount();
  if (count > static_cast<s32>(kMaxMaterials)) count = kMaxMaterials;
  if (states == 0 || table == 0 || colors == 0 || count <= 0) return;
  for (s32 i = 0; i < count; i++) {
    __builtin_memcpy(saved->state[i], reinterpret_cast<const void*>(states + i * kStateSize), kStateSize);
    const uptr slots = READ32(table + 4 * i);
    for (u32 k = 0; k < 6; k++) {
      saved->constants[i][k] = slots != 0 ? READ32(slots + 4 * k) : 0;
      saved->colors[i][k] = READ32(colors + i * kColorsSize + kConstantColorsOffset + 4 * k);
    }
  }
  saved->count = static_cast<u32>(count);
  model->SetConstant(5, 0, r, g, b);
  model->ConfigureStage(5, renderer::MODULATE, renderer::PREVIOUS, renderer::COLOR,
                        renderer::CONSTANT, renderer::COLOR, renderer::SCALE_1);
}

/// Gives the model the numbers that it had before the tint.
void UntintModel(renderer::H3dModel* model, SavedModel* saved) {
  if (model != nullptr && saved->count != 0) {
    const uptr base = reinterpret_cast<uptr>(model);
    const uptr states = READ32(base + kStatesOffset);
    const uptr table = READ32(base + kConstantTableOffset);
    const uptr colors = READ32(base + kColorsOffset);
    if (states != 0 && table != 0 && colors != 0) {
      for (u32 i = 0; i < saved->count; i++) {
        __builtin_memcpy(reinterpret_cast<void*>(states + i * kStateSize), saved->state[i], kStateSize);
        const uptr slots = READ32(table + 4 * i);
        for (u32 k = 0; k < 6; k++) {
          if (slots != 0) WRITE32(slots + 4 * k, saved->constants[i][k]);
          WRITE32(colors + i * kColorsSize + kConstantColorsOffset + 4 * k, saved->colors[i][k]);
        }
        // The game redraws a stage when its first word has the bit 0: the
        // stages and their constants are asked to update.
        for (u32 k = 0; k < kStages; k++) {
          const uptr stage = states + i * kStateSize + k * kStageSize;
          WRITE32(stage, READ32(stage) | 1);
          const u32 slot = READ32(states + i * kStateSize + kStageSlotOffset + 4 * k);
          if (slot < 6) model->SetCombinerConstantSlot(static_cast<s32>(i), static_cast<s32>(k), static_cast<s32>(slot));
        }
      }
    }
  }
  saved->count = 0;
}

/// How far the animation is: 0 when the Pokémon has its size, 1 when it is
/// big. It goes up at the start and down at the end.
f32 Part() {
  u32 step = frames < kGrowFrames ? frames : kGrowFrames;
  if (is_ending) step = ending_frames < kGrowFrames ? kGrowFrames - ending_frames : 0;
  return static_cast<f32>(step) / static_cast<f32>(kGrowFrames);
}

/// Dynamax starts for a Pokémon of the player: the game calls this when the
/// turn begins.
void Start(UID owner) {
  Pokemon* server = FindPokemon(true, owner.value);
  Pokemon* client = FindPokemon(false, owner.value);
  if (server == nullptr || client == nullptr || server->hp == 0) return;
  is_requested = false;
  is_used = true;
  is_active = true;
  is_hp_normal = false;
  is_ending = false;
  active_uid = owner.value;
  turns_left = kTurns;
  is_turn_counted = false;
  frames = 0;
  scaled_model = 0;
  normal_max_hp = server->max_hp;
  // The numbers of both copies change by the same ratio.
  ScaleHp(*server, kHpBoost, 1000);
  ScaleHp(*client, kHpBoost, 1000);
  has_camera = false;
  push_length = 0.0f;
  // The red light: the lights that the user set stay for the end.
  auto& light = renderer::Lighting::GetInstance();
  had_ambient = light.use_ambient_light;
  had_diffuse = light.use_diffuse_light;
  old_ambient = light.ambient_color;
  old_diffuse = light.diffuse_color;
  has_light = true;
  light.SetAmbient(kAmbient[0], kAmbient[1], kAmbient[2]);
  light.SetDiffuse(kDiffuse[0], kDiffuse[1], kDiffuse[2]);
  ui::Log::Print(u"dynamax: start, Pokémon %u, HP %u -> %u/%u", owner.value,
                 normal_max_hp, server->hp, client->hp);
}

/// The HP and the maximum HP of the Pokémon go back to the numbers of the
/// game, in the same proportion. It is done once.
void RestoreHp() {
  if (is_hp_normal) return;
  is_hp_normal = true;
  Pokemon* server = FindPokemon(true, active_uid);
  Pokemon* client = FindPokemon(false, active_uid);
  if (server == nullptr || client == nullptr || normal_max_hp == 0) return;
  // A Pokémon that is alive keeps 1 HP at least.
  Pokemon* both[2] = {server, client};
  const u32 big_max = (normal_max_hp * kHpBoost + 999) / 1000;
  for (Pokemon* pokemon : both) {
    const u32 hp = pokemon->hp;
    u32 back = (hp * normal_max_hp) / big_max;
    if (hp != 0 && back == 0) back = 1;
    pokemon->hp = static_cast<u16>(back);
    pokemon->max_hp = normal_max_hp;
  }
}

void Stop() {
  RestoreHp();
  if (scaled_model != 0) {
    for (u32 k = 0; k < 3; k++) {
      WRITE32(scaled_model + kModelScaleOffset + 4 * k, ToBits(normal_scale[k]));
      WRITE32(scaled_model + kModelOffsetOffset + 4 * k, ToBits(normal_offset[k]));
    }
    WRITE8(scaled_model + kModelUpdateOffset, 1);
  }
  UntintModel(tinted_model, &saved_player);
  UntintModel(tinted_foe, &saved_foe);
  tinted_model = nullptr;
  tinted_foe = nullptr;
  RestoreView();
  is_active = false;
  is_ending = false;
  scaled_model = 0;
  normal_max_hp = 0;
  ui::Log::Print(u"dynamax: end");
}

/// The reaction at the start of a turn: the Pokémon that is in front becomes
/// big when the player touched the button.
void StartReaction(Listener*, Controller* controller, UID owner, s32*) {
  // A new action: the end of the turn counts again. (An item or a swap gives
  // no move choice, so the move choice cannot tell when a turn starts.)
  is_turn_counted = false;
  if (is_requested && !is_active) {
    ui::Log::Print(u"dynamax: reaction, Pokémon %u, front %u", owner.value,
                   static_cast<u32>(controller->GetFrontPosition(owner)));
  }
  if (!is_requested || is_active || !Battle::GetInstance().dynamax) return;
  if (controller->GetFrontPosition(owner) == Controller::kPositionCount) return;
  Start(owner);
}

/// The reaction at the end of a turn: counts the turns.
void TurnEndReaction(Listener*, Controller*, UID owner, s32*) {
  if (!is_active || is_ending || owner.value != active_uid) return;
  // The game calls this moment more than once in a turn: one turn counts once.
  if (is_turn_counted) return;
  is_turn_counted = true;
  turns_left--;
  ui::Log::Print(u"dynamax: turns left %d", turns_left);
  if (turns_left <= 0) {
    // The Pokémon shrinks, and the camera comes back, as they came.
    RestoreHp();
    is_ending = true;
    ending_frames = 0;
    ui::Log::Print(u"dynamax: ending");
  }
}

const ReactionTable kReactions[] = {
    {MomentKind::kBeforeFirstMoveOfTurn, StartReaction},
    {MomentKind::kActionStart, StartReaction},
    {MomentKind::kEndOfTurnChecksBegin, TurnEndReaction},
};

/// True when the player can ask for Dynamax, or take the request back.
bool CanChoose() {
  return Battle::GetInstance().dynamax && !is_used && !is_active;
}

void SelectUpdateHook(uptr self) {
  select_update_hook(self);
  if (!Battle::GetInstance().dynamax) return;
  // One skin of the button is shown. Ready: it blinks between the ready skin
  // and the bright skin. Touched: the bright skin for a moment. Used: the off
  // skin, and no more animation.
  u32 shown = kPaneOff;
  if (is_requested) {
    shown = kPaneBright; // Touched: it stays lit.
  } else if (CanChoose()) {
    button_frames++;
    shown = (button_frames / kBlinkFrames) % 2 == 0 ? kPaneReady : kPaneBright;
  }
  const u32 panes[3] = {kPaneReady, kPaneBright, kPaneOff};
  for (u32 pane : panes) {
    core::GameFunction<void(uptr, uptr, u32, bool)>::Call(
        address::kSetPaneVisibility, self + 4, READ32(self + 0xF4), pane,
        pane == shown);
  }
  // A new turn starts when the move choice waits for the player.
  if (is_active && READ8(self + kSequenceOffset) == 0) is_turn_counted = false;
  // The move choice waits for the player (its sequence is 0).
  if (!CanChoose() || READ8(self + kSequenceOffset) != 0) return;
  auto& touch = sys::TouchScreen::GetInstance();
  const bool is_down = touch.IsDown();
  if (is_down) {
    last_x = touch.GetX();
    last_y = touch.GetY();
    if (!was_down) {
      press_inside = last_x >= kAreaLeft && last_x < kAreaRight && last_y >= kAreaTop;
    }
  }
  const bool is_tap = was_down && !is_down && press_inside && last_x >= kAreaLeft &&
                      last_x < kAreaRight && last_y >= kAreaTop;
  was_down = is_down;
  if (is_tap) {
    press_inside = false;
    is_requested = !is_requested;
    button_frames = 0;
    ui::Log::Print(is_requested ? u"dynamax: asked" : u"dynamax: cancelled");
  }
}
#endif
} // namespace

void Dynamax::Initialize() {
#ifdef GAME_ORAS
  select_update_hook.Install(address::kMoveSelectUpdate, SelectUpdateHook,
                             address::kVtable);
#endif
}

void Dynamax::RegisterFor(Pokemon* pokemon) {
#ifdef GAME_ORAS
  if (!Battle::GetInstance().dynamax || pokemon == nullptr) return;
  const bool is_player = IsPlayerPokemon(pokemon);
  ui::Log::Print(u"dynamax: listener, Pokémon %u, player %u", pokemon->uid,
                 is_player ? 1u : 0u);
  if (!is_player) return;
  Broadcaster::RegisterReactions(ListenerSource::kAbility, 0xFFFD,
                                 PriorityTier::kActiveMoveDefault, 1000,
                                 UID{pokemon->uid}, kReactions,
                                 sizeof(kReactions) / sizeof(kReactions[0]));
#else
  (void)pokemon;
#endif
}

void Dynamax::OnBattleStart() {
#ifdef GAME_ORAS
  // A battle that ended during Dynamax (a run, a capture, a defeat) leaves the
  // light and the camera changed: they come back now.
  tinted_model = nullptr;
  tinted_foe = nullptr;
  saved_player.count = 0;
  saved_foe.count = 0;
  is_ending = false;
  if (is_active || has_camera) RestoreView();
  is_hp_normal = true;
  button_frames = 0;
  is_requested = false;
  is_used = false;
  is_active = false;
  scaled_model = 0;
  normal_max_hp = 0;
  has_camera = false;
  was_down = false;
  press_inside = false;
#endif
}

void Dynamax::Update(uptr view) {
#ifdef GAME_ORAS
  last_view = view;
  if (view == 0 || !is_active) return;
  Pokemon* server = FindPokemon(true, active_uid);
  if (server == nullptr) return;
  if (is_ending) {
    ending_frames++;
    if (ending_frames >= kGrowFrames) {
      Stop();
      return;
    }
  } else {
    frames++;
  }
  // The opponent has no Pokémon left: the battle ends soon, and the HP of the
  // team go back to the save.
  // Both copies of the foes must show 0 HP, and the first frames never stop.
  bool is_foe_out = frames > 10;
  for (u32 side = 0; side < 2; side++) {
    const Team& foes = Manager::GetTeam(side == 0, 1);
    if (foes.count == 0) is_foe_out = false;
    for (u32 i = 0; i < foes.count; i++) {
      if (foes.pokemon[i] == nullptr || foes.pokemon[i]->hp != 0) is_foe_out = false;
    }
  }
  // The opponent is out: the HP go back now (the save must not keep the big
  // numbers), but the Pokémon stays big until the battle is over.
  if (is_foe_out && !is_hp_normal) {
    ui::Log::Print(u"dynamax: the opponent is out, the HP go back");
    RestoreHp();
  }
  if (server->hp == 0) {
    ui::Log::Print(u"dynamax: stop, the Pokémon has no HP");
    Stop();
    return;
  }
#else
  (void)view;
#endif
}

void Dynamax::OnLightChange() {
#ifdef GAME_ORAS
  // The game changes a light outside a battle: Dynamax is over (the player left
  // the battle). The light of the game comes back.
  if (has_light &&
      !core::ProcessManager::GetInstance().IsCurrentProcess(address::kVtable)) {
    is_active = false;
    scaled_model = 0;
    tinted_model = nullptr;
    tinted_foe = nullptr;
    saved_player.count = 0;
    saved_foe.count = 0;
    is_ending = false;
    RestoreView();
  }
#endif
}

uptr Dynamax::GetBigModel() {
#ifdef GAME_ORAS
  return is_active ? scaled_model : 0;
#else
  return 0;
#endif
}

bool Dynamax::IsActive() {
#ifdef GAME_ORAS
  return is_active;
#else
  return false;
#endif
}

void Dynamax::ModifyCamera(Vec3* position, Vec3* up, Vec3* target) {
#ifdef GAME_ORAS
  if (!is_active || scaled_model == 0 || last_view == 0) return;
  const Team& foes = Manager::GetTeam(true, 1);
  if (foes.count == 0 || foes.pokemon[0] == nullptr) return;
  const uptr foe_model = FindModel(last_view, *foes.pokemon[0]);
  if (foe_model == 0 || foe_model == scaled_model) return;
  if (!has_camera) {
    // The camera of the game is kept as it is now, and does not move again.
    // Its target is a point one step in front of it, not a real place.
    base_position = *position;
    base_target = *target;
    has_camera = true;
    // The middle of the two Pokémon, and the line between them (flat).
    f32 a[3];
    f32 b[3];
    for (u32 k = 0; k < 3; k++) {
      a[k] = ToFloat(READ32(scaled_model + 4 + 4 * k));
      b[k] = ToFloat(READ32(foe_model + 4 + 4 * k));
      middle[k] = (a[k] + b[k]) / 2.0f;
    }
    const f32 ux = b[0] - a[0];
    const f32 uz = b[2] - a[2];
    gap = __builtin_sqrtf(ux * ux + uz * uz);
    line[0] = gap > 0.0001f ? ux / gap : 0.0f;
    line[1] = 0.0f;
    line[2] = gap > 0.0001f ? uz / gap : 1.0f;
    // The Pokémon goes back along the line, away from the opponent.
    push_dir[0] = -line[0];
    push_dir[1] = 0.0f;
    push_dir[2] = -line[2];
    push_length = gap * static_cast<f32>(kPushBack) / 1000.0f;
    ui::Log::Print(u"dynamax: camera %d %d %d to %d %d %d", static_cast<s32>(base_position.x),
                   static_cast<s32>(base_position.y), static_cast<s32>(base_position.z),
                   static_cast<s32>(base_target.x), static_cast<s32>(base_target.y),
                   static_cast<s32>(base_target.z));
    ui::Log::Print(u"dynamax: player %d %d %d foe %d %d %d", static_cast<s32>(a[0]),
                   static_cast<s32>(a[1]), static_cast<s32>(a[2]), static_cast<s32>(b[0]),
                   static_cast<s32>(b[1]), static_cast<s32>(b[2]));
  }
  const f32 part = Part();
  // The camera goes to the side of the line between the Pokémon, to the right
  // of the old view, at a distance that shows both.
  const f32 radius = gap * static_cast<f32>(kCameraBack) / 1000.0f + 220.0f;
  const f32 end_x = middle[0] + (-line[2]) * radius;
  const f32 end_z = middle[2] + line[0] * radius;
  position->x = base_position.x + (end_x - base_position.x) * part;
  // Higher than the Pokémon, to see both of them over each other.
  const f32 end_y = middle[1] + gap * 1.4f + 220.0f;
  position->y = base_position.y + (end_y - base_position.y) * part;
  position->z = base_position.z + (end_z - base_position.z) * part;
  // The game gives the target as a point one step in front of the camera: it
  // looks at the middle of the two Pokémon.
  const f32 length = __builtin_sqrtf((base_target.x - base_position.x) * (base_target.x - base_position.x) +
                                     (base_target.y - base_position.y) * (base_target.y - base_position.y) +
                                     (base_target.z - base_position.z) * (base_target.z - base_position.z));
  // It looks at the middle of the arena: the point 0, 0, 0.
  const f32 dx = -position->x;
  const f32 dy = -position->y;
  const f32 dz = -position->z;
  const f32 distance = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
  // The game's up vector can lean: the horizon must stay level.
  *up = Vec3(0.0f, 1.0f, 0.0f);
  if (distance > 0.0001f) {
    const f32 factor = length / distance;
    target->x = position->x + dx * factor;
    target->y = position->y + dy * factor;
    target->z = position->z + dz * factor;
  }
#else
  (void)position;
  (void)up;
  (void)target;
#endif
}

void Dynamax::AfterUpdate(uptr view) {
#ifdef GAME_ORAS
  if (!is_active || view == 0) return;
  Pokemon* server = FindPokemon(true, active_uid);
  if (server == nullptr) return;
  if (scaled_model == 0) {
    scaled_model = FindModel(view, *server);
    if (scaled_model == 0) {
      if (frames == 5) {
        ui::Log::Print(u"dynamax: no model, species %u, models %u %u %u %u",
                       static_cast<u32>(server->species),
                       READ32(view + kModelTableOffset) != 0
                           ? READ16(READ32(view + kModelTableOffset) + kModelSpeciesOffset) : 0u,
                       READ32(view + kModelTableOffset + 4) != 0
                           ? READ16(READ32(view + kModelTableOffset + 4) + kModelSpeciesOffset) : 0u,
                       READ32(view + kModelTableOffset + 8) != 0
                           ? READ16(READ32(view + kModelTableOffset + 8) + kModelSpeciesOffset) : 0u,
                       READ32(view + kModelTableOffset + 12) != 0
                           ? READ16(READ32(view + kModelTableOffset + 12) + kModelSpeciesOffset) : 0u);
      }
      return;
    }
    for (u32 k = 0; k < 3; k++) {
      normal_scale[k] = ToFloat(READ32(scaled_model + kModelScaleOffset + 4 * k));
    }
    for (u32 k = 0; k < 3; k++) {
      normal_offset[k] = ToFloat(READ32(scaled_model + kModelOffsetOffset + 4 * k));
    }
    ui::Log::Print(u"dynamax: model %x at %d %d %d", scaled_model,
                   static_cast<s32>(ToFloat(READ32(scaled_model + 4))),
                   static_cast<s32>(ToFloat(READ32(scaled_model + 8))),
                   static_cast<s32>(ToFloat(READ32(scaled_model + 12))));
  }
  // The game sets the scale of the model while it updates the view: the new
  // scale is written after it, with the byte that makes the model update.
  // The model comes in slowly.
  const f32 part = Part();
  const f32 grow = 1.0f + (static_cast<f32>(kGrowth - 1000) / 1000.0f) * part;
  for (u32 k = 0; k < 3; k++) {
    WRITE32(scaled_model + kModelScaleOffset + 4 * k, ToBits(normal_scale[k] * grow));
  }
  // The color: the model of the 3D part can come later than the model of the
  // battle, so it is tried at each frame until it works.
  if (saved_player.count == 0) {
    renderer::H3dModel* h3d = reinterpret_cast<BaseModel*>(scaled_model)->h3d_model;
    if (h3d != nullptr) {
      tinted_model = h3d;
      TintModel(tinted_model, &saved_player, kTint[0], kTint[1], kTint[2]);
      // No culling: a Pokémon this big shows holes otherwise.
      const s32 count = tinted_model->GetMaterialCount();
      for (s32 i = 0; i < count; i++) {
        core::GameFunction<void(renderer::H3dModel*, s32, s32)>::Call(
            renderer::address::kH3dModelSetCullingMode, tinted_model, i, 0);
      }
    }
  }
  // The game hides a Pokémon when the camera is inside its box, or when it is
  // less than 32 steps in front of the camera of the game (a big Pokémon, or
  // one that goes back, does both). It does it once, when the state changes:
  // the model is shown again at each frame.
  if (tinted_model != nullptr) {
    core::GameFunction<void(renderer::H3dModel*, bool)>::Call(
        renderer::address::kH3dModelSetVisible, tinted_model, true);
  }
  // The opponent gets the dark red color too (its model is found once).
  if (tinted_foe == nullptr) {
    const Team& foes = Manager::GetTeam(true, 1);
    if (foes.count != 0 && foes.pokemon[0] != nullptr) {
      const uptr foe_model = FindModel(view, *foes.pokemon[0]);
      if (foe_model != 0 && foe_model != scaled_model) {
        tinted_foe = reinterpret_cast<BaseModel*>(foe_model)->h3d_model;
        TintModel(tinted_foe, &saved_foe, kTint[0], kTint[1], kTint[2]);
      }
    }
  }
  // The Pokémon goes back, so that the foe stays in sight.
  const f32 back = push_length * part;
  for (u32 k = 0; k < 3; k++) {
    WRITE32(scaled_model + kModelOffsetOffset + 4 * k,
            ToBits(normal_offset[k] + push_dir[k] * back));
  }
  WRITE8(scaled_model + kModelUpdateOffset, 1);
#else
  (void)view;
#endif
}

} // namespace battle
