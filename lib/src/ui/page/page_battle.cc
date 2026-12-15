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
 * @file page_battle.cc
 * @brief The menu pages of the Battle family.
 */

#include <math.h>

#include <cstring>

#include "battle/native/graphics.h"
#include "battle/native/manager.h"
#include "battle/native/team.h"
#include "battle/patch/battle.h"
#include "battle/patch/move_choreography.h"
#include "battle/patch/setup.h"
#include "battle/patch/shiny_entry.h"
#include "battle/patch/trainer_model_extension.h"
#include "battle/patch/type_chart.h"
#include "core/name_file.h"
#include "battle/patch/xy_background.h"
#include "core/native/process_manager.h"
#include "overworld/address.h"
#include "overworld/data/static_encounter.inc"
#include "overworld/native/static_encounter.h"
#include "overworld/patch/camera.h"
#include "ui/free_camera_application.h"
#include "ui/main_application.h"
#include "ui/type_chart_application.h"
#include "ui/page/page_common.h"
#include "ui/page/pages.h"
#include "ui/page/camera_sections.h"
#include "battle/address.h"

namespace ui {
#include "battle/data/config.inc"
#ifdef GAME_ORAS
#include "battle/data/trainer.inc"
#endif

// The choices of battle::AnimationLength.
static const c8* ANIMATION_LENGTHS[] = {"Game", "Long", "Short"};

// The battle options.

#ifdef GAME_ORAS
// The choices of TrainerModelExtension::player_model.
static const c8* kPlayerModelNames[] = {
    "Game Model", "Serena", "Calem", "Malva", "Holocaster", "May", "Brendan",
    "Wally", "Wally Awake", "Steven", "Maxie", "Archie", "Zinnia", "Shauna",
    "Tierno", "Trevor", "Sycamore", "Lysandre", "Flare Admin Male",
    "Flare Admin Female", "Aliana", "Xerosic", "Flare Grunt Male",
    "Flare Grunt Female", "Celosia", "Bryony", "Mable", "AZ",
    "Lysandre Final"};
static_assert(SIZE(kPlayerModelNames) ==
                  battle::TrainerModelExtension::kPlayerModelCount,
              "one name for each choice of the player model");
#endif

#ifdef GAME_ORAS
// The names of the classes, for the picture of the player. The page reads the
// file when it opens and gives the memory back when it closes.
static core::NameFile picture_classes;

static void LoadPlayerPicturePage(MainApplication& app, void*) {
  auto& extension = battle::TrainerModelExtension::GetInstance();
  app.AddSection("Player Picture")
     .Add("Use A Picture", extension.use_player_picture)
     .WithDescription("On: the player shows the 2D picture of a class, like "
                      "a trainer with a 2D picture, and no 3D model. The "
                      "introduction needs the files of "
                      "sango-studio/trainer/xy_sequence. Applies at the next "
                      "battle.");
  if (!picture_classes.IsLoaded()) picture_classes.Load("trainerclass");
  if (picture_classes.IsLoaded()) {
    app.Add("Class", extension.player_picture_class)
       .WithArray(picture_classes.GetNames(), picture_classes.GetCount())
       .WithDescription("The class that gives the picture. The classes of "
                        "Pokemon X and Y have their pictures too.");
  } else {
    app.Add("The names are missing: copy the folder sango-studio/plugin/names.");
  }
}

// The pieces of the backgrounds of X and Y, for the page of the encounters.
static core::NameFile xy_background_names[battle::XyBackground::kKindCount];

static void OnBattlePageClosed(menu_callback_t page) {
  if (page == LoadPlayerPicturePage) picture_classes.Unload();
  if (page == LoadStaticEncounterPage) {
    for (auto& names : xy_background_names) names.Unload();
  }
}
#endif

void LoadBattleSettingsPage(MainApplication& app, void* args) {
#ifdef GAME_ORAS
  MainApplication::SetPageClosedCallback(OnBattlePageClosed);
#endif
  auto& ctx = battle::Battle::GetInstance();

  app.OnChange([](void*) {
       battle::ShinyEntry::Refresh();
       // The short intro changes choreography files: they are built again.
       battle::MoveChoreographies::Invalidate();
     })
     .AddSection("Multipliers")
     .Add("Experience", ctx.exp_multiplier)
     .WithFactor(0.5f)
     .WithBounds(0, 20)
     .WithDescription("Multiplies the experience after each battle. 1: the "
                      "normal experience. 0: no experience.")
     .Add("Catch Rate", ctx.catch_multiplier)
     .WithFactor(0.5f)
     .WithBounds(0, 20)
     .WithDescription("Multiplies the catch rate of the Poke Balls. The "
                      "change applies at the next battle.")
     .Add("Money", ctx.money_multiplier)
     .WithFactor(0.5f)
     .WithBounds(0, 20)
     .WithDescription("Multiplies the money after each battle. The change "
                      "applies at the next battle.")
     .AddSection("Challenge Rules")
     .Add("Same Catch Rate For Every Ball", ctx.same_ratio_for_all_pokeball)
     .WithDescription("All the Poke Balls have the same catch rate, the "
                      "Master Ball too.")
     .Add("Team Faints Together", ctx.sync_team_hp)
     .WithDescription("A hard rule: when one Pokemon of your team faints in "
                      "battle, your whole team faints.")
     .AddSection("Display")
     .Add("Type Helper", ctx.show_type_helper)
     .WithDescription("Shows the effectiveness of each move against the "
                      "opponent.")
     .Add("HP Bar Gradient", ctx.hp_gradient)
     .WithDescription("Colors the HP bar with a gradient, from magenta when the HP is low to cyan when it is full.")
     .Add("No Shader", ctx.no_shader)
     .WithDescription("Turns off the shaders of the battle.")
     .AddSection("Animations")
#ifdef GAME_ORAS
     .Add("Short Trainer Intro", ctx.short_trainer_intro)
     .WithDescription("A trainer battle starts without the VS screen, the "
                      "camera movements and the empty time. The messages and "
                      "the Poke Balls stay. Applies at the next battle.")
#endif
     .Add("Mega Evolution Animation", ctx.mega_evolve_animation)
     .WithArray(ANIMATION_LENGTHS, SIZE(ANIMATION_LENGTHS))
     .Add("Encounter Animation Length", ctx.encounter_animation)
     .WithArray(ANIMATION_LENGTHS, SIZE(ANIMATION_LENGTHS))
     .Add("Fixed Camera", ctx.fixed_camera)
     .WithDescription("No split view and no camera animation in battle.")
     .Add("Show Enemy POV", ctx.show_enemy_pov)
     .Add("No Trainer Animation", ctx.no_trainer_animation)
     .Add("No Poke Ball Animation", ctx.no_pokeball_animation)
     .Add("Show Fade In", ctx.show_fade_in)
     .Add("No Shiny Animation", ctx.no_shiny_animation)
#ifdef GAME_ORAS
     .Add("Show Shiny Effect", battle::ShinyEntry::GetInstance().is_enabled)
     .WithDescription("Big stars and a flash of all the colors when a shiny "
                      "Pokemon comes out of its Poke Ball. Applies at the "
                      "next battle.")
#endif
#ifdef GAME_ORAS
     .AddSection("Trainer Models")
     .Add("XY Trainer Models",
          battle::TrainerModelExtension::GetInstance().is_enabled)
     .WithDescription("On: the trainers that have a model of Pokemon X and Y "
                      "(see trainers.txt) show it in the battle. Applies at "
                      "the next battle.")
     .Add("Player 3D Model In Battle",
          battle::TrainerModelExtension::GetInstance().player_model)
     .WithArray(kPlayerModelNames, SIZE(kPlayerModelNames))
     .WithDescription("The model of your trainer in a battle: it throws the "
                      "Poke Ball. The models of X and Y need the files of "
                      "sango-studio/trainer/xy_model. Applies at the next "
                      "battle.")
     .Add("Player Picture", LoadPlayerPicturePage)
     .WithDescription("A 2D picture of a class in place of the 3D model of "
                      "the player.")
#endif
     // The options that are already on in the game: the player rarely
     // changes them, so they come last.
     .AddSection("Game Rules")
#ifdef GAME_ORAS
     .Add("Always Escape Wild", ctx.always_escape_wild)
     .WithDescription("Run always works in a wild battle: no chance to fail, "
                      "and no trapping ability or move. Applies at the next "
                      "battle.")
     .Add("Escape From Trainers", ctx.escape_from_trainers)
     .WithDescription("Run works in a trainer battle. Applies at the next "
                      "battle.")
#endif
     .Add("No Items", ctx.no_items)
     .WithDescription("The player cannot use the items of the Bag in "
                      "battle.")
     .Add("No Mega Evolution Limit", ctx.no_mega_restriction)
     .WithDescription("You and the trainers can Mega Evolve several "
                      "Pokemon. The rule of the game is one for each side "
                      "in a battle.")
     .Add("Several Megas In A Turn", ctx.several_megas_per_turn)
     .WithDescription("With No Mega Evolution Limit: in a Double or a "
                      "Triple Battle, the Pokemon of a side can all Mega "
                      "Evolve in the same turn.")
     .Add("Real Pokemon Sizes", ctx.fix_pokemon_size)
     .WithDescription("Shows the Pokemon with their real sizes. A Pokemon "
                      "that flies comes down to the ground. In the menus, a "
                      "small Pokemon is smaller in its frame.");
}

void LoadBattleSetupPage(MainApplication& app, void* args) {
  auto& ctx = battle::Setup::GetInstance();

  app.AddSection("Wild Battles")
     .Add("Override Wild Battles", ctx.is_enabled)
     .WithDescription("On: the wild battles use the Pokemon, the battlefield "
                      "and the rules of this page.")
     .Add("Inverse Teams", ctx.inverse_teams)
     .WithDescription("The player battles with the team of the opponent, "
                      "and the opponent with the team of the player.")
     .AddSpecies("Species", ctx.species)
     .Add("Form", ctx.form)
     .AddSection("Trainer Battles")
     .Add("Replace The Trainer", ctx.trainer_id)
#ifdef GAME_ORAS
     .WithArray(TRAINER_NAMES, SIZE(TRAINER_NAMES))
#endif
     .WithDescription("All the trainer battles use this trainer and its "
                      "team. None: the trainer of the game.")
     .AddSection("Battlefield")
     .Add("Format", ctx.format)
     .WithArray(FORMATS, SIZE(FORMATS))
     .Add("Background", ctx.background)
     .WithArray(BACKGROUNDS, SIZE(BACKGROUNDS))
     .Add("Ground", ctx.ground)
     .WithArray(GROUNDS, SIZE(GROUNDS))
     .Add("Platform", ctx.platform)
     .WithArray(PLATFORMS, SIZE(PLATFORMS))
     .Add("Encounter Animation", ctx.encounter_animation)
     .WithArray(ENCOUNTER_ANIMATIONS, SIZE(ENCOUNTER_ANIMATIONS))
     .Add("Use Skybox", ctx.use_skybox)
     .Add("Background Music", ctx.background_music)
     .AddSection("Rules")
     .Add("Long Animation", &ctx.flags, 16, 1)
     .Add("Is Deoxys Event", &ctx.flags, 19, 1)
     .Add("Is Sky Battle", ctx.is_sky_battle)
     .Add("Is Inverse Battle", ctx.is_inverse_battle)
     .WithDescription("The type chart is inverted: super effective moves "
                      "become not very effective.")
     .Add("Is Capture Forced", ctx.is_capture_forced)
     .Add("No Money", ctx.no_money)
     .Add("Money Rate", ctx.money_rate)
     .WithFactor(0.1f)
     .WithDescription("Multiplies the money that the player wins.");
}

namespace {
struct TypeChartEdit {
  TypeId attacking = TypeId::kNormal;
  TypeId defending = TypeId::kNormal;
  u8 multiplier = 2; ///< The index in kMultipliers.
  // The types when the page loaded: the multiplier is for these types.
  TypeId loaded_attacking = TypeId::kNormal;
  TypeId loaded_defending = TypeId::kNormal;
};

TypeChartEdit& GetTypeChartEdit() {
  static TypeChartEdit edit;
  return edit;
}

const battle::TypeMultiplier kMultipliers[] = {
    battle::TypeMultiplier::k0, battle::TypeMultiplier::k05,
    battle::TypeMultiplier::k1, battle::TypeMultiplier::k2,
};

void ApplyTypeChart(void*) {
  auto& edit = GetTypeChartEdit();
  // A change of a type selects a different pair: the page then loads the
  // multiplier of this pair.
  if (edit.attacking != edit.loaded_attacking ||
      edit.defending != edit.loaded_defending) {
    return;
  }
  battle::TypeChart::Set(edit.attacking, edit.defending,
                         kMultipliers[edit.multiplier]);
  battle::TypeChart::SaveFile();
}
} // namespace

void LoadTypeChartPage(MainApplication& app, void* args) {
  static const c8* MULTIPLIERS[] = {"x0", "x0.5", "x1", "x2"};

  auto& edit = GetTypeChartEdit();
  edit.loaded_attacking = edit.attacking;
  edit.loaded_defending = edit.defending;
  const auto current = battle::TypeChart::Get(edit.attacking, edit.defending);
  for (u32 i = 0; i < SIZE(kMultipliers); i++) {
    if (kMultipliers[i] == current) edit.multiplier = i;
  }

  // 18 is no type: the page can pick the new types (19 and more) after it.
  u32 type_count = 0;
  ui::GetTypeNames(&type_count);
  const u32 last_type = type_count - 1;
  app.AddSection("Table");
#ifdef SANGO_INGAME_EDITORS
  app.Add("Open The Table", [](void*) { TypeChartApplication::Open(); })
     .WithDescription("The whole type chart on the bottom screen: a row for "
                      "each attacking type and a column for each defending "
                      "type. Touch a cell to change it: x0, x1/2, x1, x2.");
#endif
  app.AddSection("One Cell")
     .OnChange(ApplyTypeChart)
     .AddType("Attacking Type", edit.attacking)
     .WithBounds(0, last_type)
     .WithRefresh()
     .AddType("Defending Type", edit.defending)
     .WithBounds(0, last_type)
     .WithRefresh()
     .AddSeparator()
     .Add("Multiplier", edit.multiplier)
     .WithArray(MULTIPLIERS, SIZE(MULTIPLIERS))
     .WithDescription("The damage of a move of the attacking type against a "
                      "Pokemon of the defending type. It applies at once.");
}

#ifdef GAME_ORAS
static u32 static_encounter_id = 0;

static void StartStaticEncounter(void*) {
  if (!core::ProcessManager::IsOverworldActive()) return;
  battle::XyBackground::Apply();
  core::GameFunction<void(core::GameManager*, u32, u32, s32)>::Call(
      overworld::address::kCallStaticEncounter,
      &core::GameManager::GetInstance(), static_encounter_id, 0, -1);
}

void LoadStaticEncounterPage(MainApplication& app, void* args) {
  static const c8* SHINY[] = {"Random", "Shiny", "Not Shiny"};
  static const c8* GENDERS[] = {"Random", "Male", "Female"};
  static const c8* ABILITIES[] = {"Random", "First", "Second", "Hidden"};
  static const c8* KINDS[] = {"Normal",          "Visible Pokemon",
                              "Legendary",       "Legendary (Again)",
                              "Rescue",          "Legendary (No Loss)"};

  auto& encounter = overworld::StaticEncounter::GetInstance(
      static_cast<overworld::StaticEncounterId>(static_encounter_id));
  // The 16 bits after the held item: shiny, gender, ability and kind.
  void* bits = (void*)((uptr)&encounter + 4);

  app.AddSection("Encounter")
     .Add("Encounter", static_encounter_id)
     .WithArray(STATIC_ENCOUNTER_NAMES, SIZE(STATIC_ENCOUNTER_NAMES))
     .WithRefresh()
     .Add("Start The Battle", StartStaticEncounter)
     .WithDescription("Starts the battle of this encounter now. Use it in "
                      "the overworld.")
     .AddSection("Pokemon")
     .AddSpecies("Species", encounter.species)
     .Add("Form", encounter.form)
     .Add("Level", encounter.level)
     .WithBounds(1, 100)
     .AddItem("Held Item", encounter.item)
     .Add("Shiny", bits, 16, 2)
     .WithArray(SHINY, SIZE(SHINY))
     .Add("Gender", bits, 18, 2)
     .WithArray(GENDERS, SIZE(GENDERS))
     .Add("Ability", bits, 20, 3)
     .WithArray(ABILITIES, SIZE(ABILITIES))
     .Add("Kind", bits, 23, 3)
     .WithArray(KINDS, SIZE(KINDS))
     .WithDescription("Legendary: a special message and one battle only. "
                      "Again: the Pokemon stays after the battle.")
     .AddSection("Battlefield")
     .Add("Background", encounter.background)
     .WithArray(BACKGROUNDS, SIZE(BACKGROUNDS))
     .Add("Ground", encounter.ground)
     .WithArray(GROUNDS, SIZE(GROUNDS))
     .Add("Encounter Animation", encounter.animation)
     .WithArray(ENCOUNTER_ANIMATIONS, SIZE(ENCOUNTER_ANIMATIONS));

  // The pieces of the background of the battle that this page starts: each
  // list has the game default, the pieces of ORAS and the pieces of X and Y.
  auto& xy_background = battle::XyBackground::GetInstance();
  static const c8* kKindTitles[] = {"Ground", "Far Ground", "Background",
                                    "Plate"};
  app.AddSection("Pieces Of The Background");
  for (u32 kind = 0; kind < battle::XyBackground::kKindCount; kind++) {
    core::NameFile& names = xy_background_names[kind];
    if (!names.IsLoaded()) names.Load(battle::XyBackground::GetKindName(kind));
    if (names.IsLoaded()) {
      app.Add(kKindTitles[kind], xy_background.choices[kind])
         .WithArray(names.GetNames(), names.GetCount())
         .WithDescription("Game Default: the game chooses. ORAS: a piece of "
                          "ORAS. XY: a piece of Pokemon X and Y (it needs the "
                          "pack of the backgrounds of X and Y). Applies to the "
                          "battle that this page starts.");
    } else {
      app.Add("The names are missing: install the pack of the backgrounds of X and Y.");
      break;
    }
  }
}
#endif

// The current battle.

static battle::Pokemon* pkm_server = nullptr;
static battle::Pokemon* pkm_client = nullptr;
static u8 team_idx = 0;
static u8 pokemon_idx = 0;

// The battle uses two copies of each Pokemon: the server copy (the rules)
// and the client copy (the screen). The page changes the server copy, then
// this function copies it into the client copy.
static void SavePokemon(void*) {
  if (pkm_server == nullptr || pkm_client == nullptr) return;
  for (u32 i = 0; i < 4; i++) {
    memcpy(&pkm_server->moves[i].core, &pkm_server->moves[i].view,
           sizeof(pkm_server->moves[i].view));
  }
  memcpy(pkm_client, pkm_server, sizeof(battle::Pokemon));
}

// The suggestions of the entries of the Pokemon of the page.
static u32 SuggestAbilities(u16* ids, u32 capacity) {
  if (pkm_server == nullptr) return 0;
  return GetSpeciesAbilities(pkm_server->species, pkm_server->form, ids,
                             capacity);
}

static u32 SuggestMoves(u16* ids, u32 capacity) {
  if (pkm_server == nullptr) return 0;
  return GetSpeciesMoves(pkm_server->species, pkm_server->form, ids,
                         capacity);
}

void LoadBattlePokemonDataPage(MainApplication& app, void* args) {
  if (app.CheckProcess(battle::address::kVtable)) return;
  if (pkm_server == nullptr) {
    app.Add("There is no Pokemon in this slot.");
    return;
  }

  auto& pkm = *pkm_server;

  app.OnChange(SavePokemon)
     .AddSection("Pokemon")
     .AddSpecies("Species", pkm.species)
     .Add("Form", pkm.form)
     .Add("Level", pkm.level)
     .WithBounds(1, 100)
     .Add("Gender", pkm.gender)
     .WithArray(kGenderNames, SIZE(kGenderNames))
     .AddAbility("Ability", pkm.ability)
     .WithSuggestions(SuggestAbilities)
     .AddItem("Held Item", pkm.item)
     .Add("Friendship", pkm.friendship)
     .Add("Experience", pkm.experience)
     .Add("Weight", pkm.weight)
     .WithDescription("The weight in tenths of a kilogram: 60 is 6.0 kg.")
     .AddSection("HP and Stats")
     .Add("HP", pkm.hp)
     .Add("Max HP", pkm.max_hp)
     .Add("Attack", pkm.attack)
     .Add("Defense", pkm.defense)
     .Add("Sp. Atk", pkm.special_attack)
     .Add("Sp. Def", pkm.special_defense)
     .Add("Speed", pkm.speed)
     .AddSection("Stat Stages")
     .Add("Attack Stage", pkm.stat_attack)
     .WithArray(kStatStageNames, SIZE(kStatStageNames))
     .Add("Defense Stage", pkm.stat_defense)
     .WithArray(kStatStageNames, SIZE(kStatStageNames))
     .Add("Sp. Atk Stage", pkm.stat_special_attack)
     .WithArray(kStatStageNames, SIZE(kStatStageNames))
     .Add("Sp. Def Stage", pkm.stat_special_defense)
     .WithArray(kStatStageNames, SIZE(kStatStageNames))
     .Add("Speed Stage", pkm.stat_speed)
     .WithArray(kStatStageNames, SIZE(kStatStageNames))
     .Add("Accuracy Stage", pkm.stat_accuracy)
     .WithArray(kStatStageNames, SIZE(kStatStageNames))
     .Add("Evasion Stage", pkm.stat_evasion)
     .WithArray(kStatStageNames, SIZE(kStatStageNames))
     .AddSection("Moves")
     .AddMove("Move 1", pkm.moves[0].view.id)
     .WithSuggestions(SuggestMoves)
     .Add("PP 1", pkm.moves[0].view.pp)
     .AddMove("Move 2", pkm.moves[1].view.id)
     .WithSuggestions(SuggestMoves)
     .Add("PP 2", pkm.moves[1].view.pp)
     .AddMove("Move 3", pkm.moves[2].view.id)
     .WithSuggestions(SuggestMoves)
     .Add("PP 3", pkm.moves[2].view.pp)
     .AddMove("Move 4", pkm.moves[3].view.id)
     .WithSuggestions(SuggestMoves)
     .Add("PP 4", pkm.moves[3].view.pp)
     .AddSection("Types")
     .AddType("Type 1", pkm.type_1)
     .AddType("Type 2", pkm.type_2)
     .AddType("Type 3", pkm.type_3)
     .WithDescription("The third type comes from a move, for example "
                      "Forest's Curse.")
     .AddSection("Effort Values")
     .Add("EV HP", pkm.ev_hp)
     .Add("EV Attack", pkm.ev_attack)
     .Add("EV Defense", pkm.ev_defense)
     .Add("EV Sp. Atk", pkm.ev_special_attack)
     .Add("EV Sp. Def", pkm.ev_special_defense)
     .Add("EV Speed", pkm.ev_speed)
     .Add("EV Total", pkm.ev_sum);
}

// The game applies the position, the rotation and the size of a model only
// when its flag `update` is on, then it turns the flag off. Each change of the
// page turns it on again: the model moves at once.
static void UpdateBattleModel(void*) {
  if (!core::ProcessManager::IsBattleActive()) return;
  battle::Manager::GetInstance().GetGraphics().GetPokemonModel(pokemon_idx)
      .update = true;
}

void LoadBattlePokemonModelPage(MainApplication& app, void* args) {
  if (app.CheckProcess(battle::address::kVtable)) return;

  auto& model =
      battle::Manager::GetInstance().GetGraphics().GetPokemonModel(
          pokemon_idx);

  model.update = true;
  app.OnChange(UpdateBattleModel);

  constexpr f32 kScaleFactor = 0.05f;
  constexpr f32 kRotationFactor = 4.0f * M_PI / 180.0f;
  constexpr f32 kPositionFactor = 4.0f;

  app.AddSection("Position")
     .Add("Position X", model.position.x)
     .WithFactor(kPositionFactor)
     .Add("Position Y", model.position.y)
     .WithFactor(kPositionFactor)
     .Add("Position Z", model.position.z)
     .WithFactor(kPositionFactor)
     .AddSection("Rotation")
     .Add("Rotation X", model.rotation.x)
     .WithFactor(kRotationFactor)
     .WithDescription("In radians. One step is 4 degrees.")
     .Add("Rotation Y", model.rotation.y)
     .WithFactor(kRotationFactor)
     .WithDescription("In radians. One step is 4 degrees.")
     .Add("Rotation Z", model.rotation.z)
     .WithFactor(kRotationFactor)
     .WithDescription("In radians. One step is 4 degrees.")
     .AddSection("Scale")
     .Add("Scale X", model.scale.x)
     .WithFactor(kScaleFactor)
     .Add("Scale Y", model.scale.y)
     .WithFactor(kScaleFactor)
     .Add("Scale Z", model.scale.z)
     .WithFactor(kScaleFactor);
}

void LoadBattleCameraPage(MainApplication& app, void* args) {
  if (app.CheckProcess(battle::address::kVtable)) return;

  auto& ctx = overworld::Camera::GetInstance();
  AddCameraState(app, ctx.battle_state);
  app.Add("Target Pokemon Slot", ctx.battle_target_pokemon_slot)
     .WithBounds(0, 5);
  // The section of the mode that the camera uses now.
  AddCameraStateSection(app, ctx.battle_state);
}

void LoadBattleLivePage(MainApplication& app, void* args) {
  if (app.CheckProcess(battle::address::kVtable)) return;

  // The teams of the battle: the player, the opponent, then the partner and
  // the second opponent of a Multi Battle.
  static const c8* SIDES[] = {"Player", "Opponent", "Partner", "Opponent 2"};

  // The species of each slot of the team, for the icons.
  static u16 species[6];
  for (u32 i = 0; i < 6; i++) {
    const battle::Pokemon* pokemon =
        battle::Manager::GetPokemon(true, team_idx, i);
    species[i] = pokemon != nullptr ? static_cast<u16>(pokemon->species) : 0;
  }

  pkm_server = battle::Manager::GetPokemon(true, team_idx, pokemon_idx);
  pkm_client = battle::Manager::GetPokemon(false, team_idx, pokemon_idx);

  app.AddSection("Pokemon");
  // The id of the Pokemon in the battle comes first.
  if (pkm_server != nullptr) {
    app.Add("Battle ID", pkm_server->uid)
       .WithReadOnly()
       .WithDescription("The id of this Pokemon in the battle.");
  }
  app.Add("Team", team_idx)
     .WithArray(SIDES, SIZE(SIDES))
     .WithRefresh()
     .Add("Slot", pokemon_idx)
     .WithArray(GetNumberedNames("Slot %u", 6), 6)
     .WithIcons(IconKind::kPokemon, species)
     .WithRefresh();
  if (pkm_server != nullptr) {
    app.AddSpecies("Selected", pkm_server->species)
       .WithReadOnly()
       .Add("Pokemon Data", LoadBattlePokemonDataPage)
       .WithDescription("Species, stats, stat stages and moves. The changes "
                        "apply at once.")
       .Add("Pokemon Model", LoadBattlePokemonModelPage)
       .WithDescription("The position, the rotation and the size of the "
                        "model.");
  } else {
    app.Add("There is no Pokemon in this slot.");
  }
  app.AddSection("View")
     .Add("Camera", LoadBattleCameraPage);
}

// The top page of the battle pages.

#ifdef GAME_ORAS
namespace {
u32 trainer_battle_id = 1;
u32 trainer_battle_rule = 0;
const c8* kTrainerBattleRules[] = {"Single", "Double"};

// The parameter of field::EventBattleCall::CallTrainer: 16 bytes. The rule at
// 0 (0: single, 1: double), the partner at 2, the trainers at 4 and 6, the
// flags at 8, then the background and the effect (0: the game chooses).
void StartTrainerBattle(void*) {
  if (!core::ProcessManager::IsOverworldActive()) return;
  u8 param[16] = {};
  param[0] = static_cast<u8>(trainer_battle_rule);
  *reinterpret_cast<u16*>(param + 4) = static_cast<u16>(trainer_battle_id);
  core::GameFunction<void*(core::GameManager*, const void*)>::Call(
      overworld::address::kStartTrainerBattle,
      &core::GameManager::GetInstance(), param);
  MainApplication::GetInstance().ForceClose();
}
} // namespace

void LoadTrainerBattlePage(MainApplication& app, void* args) {
  if (app.CheckProcess(overworld::address::kVtable)) return;

  app.AddSection("Trainer")
     .Add("Trainer", trainer_battle_id)
     .WithArray(TRAINER_NAMES, SIZE(TRAINER_NAMES))
     .WithDescription("The trainer to battle, with its team in the data of "
                      "the game.")
     .Add("Format", trainer_battle_rule)
     .WithArray(kTrainerBattleRules, SIZE(kTrainerBattleRules))
     .AddSection("Start")
     .Add("Start The Battle", StartTrainerBattle)
     .WithDescription("Closes the menu and starts the battle now. Use it in "
                      "the overworld.");
}
#endif

void LoadBattlePage(MainApplication& app, void* args) {
  app.AsPie()
     .AddSection("Options")
     .Add("Settings", LoadBattleSettingsPage)
     .WithDescription("The multipliers, the rules, the display and the "
                      "animations of all the battles.")

     .AddSection("Start a Battle")
     .Add("Wild Battle Setup", LoadBattleSetupPage)
     .WithDescription("The Pokemon, the battlefield and the rules of the "
                      "next wild battles.")
#ifdef GAME_ORAS
     .Add("Trainer Battle", LoadTrainerBattlePage)
     .WithDescription("Starts a battle against any trainer of the game.")
     .Add("Static Encounters", LoadStaticEncounterPage)
     .WithDescription("The legendary Pokemon and the other fixed "
                      "encounters. You can start their battles.")
#endif
     .AddSection("Current Battle")
     .Add("Live Battle", LoadBattleLivePage)
     .WithDescription("The Pokemon, the models and the camera of the "
                      "current battle.");
}
} // namespace ui
