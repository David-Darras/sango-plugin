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
 * @file address.h
 * @brief The addresses of the battle domain. Most of them are in the battle CRO.
 */

#pragma once

#include "core/game.h"
#include "core/types.h"

namespace battle {
namespace address {

constexpr uptr kConfigSetupWild = GAME_ADDRESS(0x001CCC9C, 0x001D6CD8);
constexpr uptr kConfigSetupTrainer = GAME_ADDRESS(0x001CCDD0, 0x001D6E0C);

constexpr uptr kVtable = GAME_ADDRESS(0x00783DD0, 0x007D85D0);
/// The model of the trainer class: a number of TrainerModelId, or -1 for no
/// 3D model. It is in the main code, not in the battle CRO.
constexpr uptr kGetTrainerClassModel = GAME_ADDRESS(0, 0x004E7BD4);
/// The kind of entrance of the model of the trainer class: -1 for no model.
constexpr uptr kGetTrainerClassModelEntrance = GAME_ADDRESS(0, 0x004E7C14);
constexpr uptr kMainProcess = GAME_ADDRESS(0, 0x08C69214);
constexpr uptr kLevelUp = GAME_ADDRESS(0x0070DEB0, 0x0075D73C);
constexpr uptr kStartMegaEvolutionAnimation = GAME_ADDRESS(0x006E465C, 0x0072EF18);
constexpr uptr kStartEntryAnimation = GAME_ADDRESS(0x007255BC, 0x00775354);
constexpr uptr kPlayAnimation = GAME_ADDRESS(0x007027AC, 0x007510A8);
constexpr uptr kUpdateView = GAME_ADDRESS(0x006EE0AC, 0x0073B60C);
/// Tells if the camera is inside the box of a Pokemon model. ORAS only.
constexpr uptr kPokemonModelHitsCamera = GAME_ADDRESS(0, 0x0071FCD0);
/// Tells if a Pokemon model is far enough in front of the camera. ORAS only.
constexpr uptr kPokemonModelInFrontOfCamera = GAME_ADDRESS(0, 0x00720B6C);
constexpr uptr kUpdateGauge = GAME_ADDRESS(0x006D4578, 0x0071E174);
constexpr uptr kTypeChart = GAME_ADDRESS(0x0077A2A8, 0x007CE428);
// The effect of a type against a type: the number of the result (0 no effect,
// 6 not very effective, 7 normal, 8 super effective), and the flag of the
// inverse battle (a byte that is not 0 when the battle is inverse).
constexpr uptr kTypeMatchup = GAME_ADDRESS(0, 0x007585BC);
constexpr uptr kInverseBattleFlag = GAME_ADDRESS(0, 0x08152AD9);
/// The function that shows the icon of a type in a pane of a battle layout
/// (this, the layout, the pane, the type). ORAS only.
constexpr uptr kShowTypeIcon = GAME_ADDRESS(0, 0x0074B2DC);

/// The numbers of the status conditions in the code of the battle (see
/// battle/patch/extension/status_reaction.h). ORAS only. The damage at the end of a turn
/// (the Pokémon, the condition), the stat of a Pokémon (the Pokémon, the
/// number of the stat), then the instructions that hold a number of the game.
constexpr uptr kCalcStatusDamage = GAME_ADDRESS(0, 0x007C5104);
/// The function of the gauge that shows the icon of the status condition. First
/// number: the gauge; second: the status condition (0 to 6).
constexpr uptr kGaugeSetSick = GAME_ADDRESS(0, 0x00756DE8);
constexpr uptr kGetBattleStat = GAME_ADDRESS(0, 0x0076D934);
constexpr uptr kParalysisCannotMoveCompare = GAME_ADDRESS(0, 0x0071AD1C);
constexpr uptr kParalysisSpeedMultiply = GAME_ADDRESS(0, 0x007604D8);
constexpr uptr kFreezeThawCompare = GAME_ADDRESS(0, 0x0071AA58);
constexpr uptr kBurnPhysicalDamage = GAME_ADDRESS(0, 0x00763380);
constexpr uptr kConfusionHitItselfCompare = GAME_ADDRESS(0, 0x007146F4);
constexpr uptr kInfatuationCompare = GAME_ADDRESS(0, 0x0071766C);
constexpr uptr kSleepTurnsRange = GAME_ADDRESS(0, 0x007587F4);
constexpr uptr kSleepTurnsMinimum = GAME_ADDRESS(0, 0x00758800);
constexpr uptr kYawnSleepTurnsRange = GAME_ADDRESS(0, 0x0079BB4C);
constexpr uptr kYawnSleepTurnsMinimum = GAME_ADDRESS(0, 0x0079BB58);
constexpr uptr kConfusionTurnsRange = GAME_ADDRESS(0, 0x007433C4);
constexpr uptr kConfusionTurnsMinimum = GAME_ADDRESS(0, 0x007433D0);
constexpr uptr kGetEffectiveness = GAME_ADDRESS(0x00719DB8, 0x00769D1C);
constexpr uptr kGetPokemonTypes = GAME_ADDRESS(0x00719E4C, 0x00769DB0);

constexpr uptr kSituationBegin = GAME_ADDRESS(0x0071503C, 0x007648D0);
constexpr uptr kSituationEnd = GAME_ADDRESS(0x00714D38, 0x007645CC);
constexpr uptr kSituationGet = GAME_ADDRESS(0x00714DD4, 0x00764668);
constexpr uptr kSituationSet = GAME_ADDRESS(0x007149D8, 0x0076426C);

constexpr uptr kControllerCreateMutation = GAME_ADDRESS(0x00713434, 0x00762CC0);
constexpr uptr kControllerApplyMutation = GAME_ADDRESS(0x00711000, 0x0076088C);
constexpr uptr kControllerSetMessage = GAME_ADDRESS(0x006F661C, 0x00744210);
constexpr uptr kControllerFillMessageSlot = GAME_ADDRESS(0x006F65E4, 0x007441D8);
constexpr uptr kControllerGetPokemon = GAME_ADDRESS(0x006FD7E8, 0x0074BC4C);
constexpr uptr kControllerExecuteMove = GAME_ADDRESS(0x006C4028, 0x0070EC48);
constexpr uptr kControllerSetWeather = GAME_ADDRESS(0x006F4004, 0x00741CC0);
// The position on the field of a Pokémon that is in front, and the list of
// the Pokémon of an area around a position (the foes of Intimidate). Found in
// the code of Intimidate of ORAS; X and Y have no address yet.
constexpr uptr kControllerGetFrontPosition = GAME_ADDRESS(0, 0x00743AB4);
constexpr uptr kControllerListArea = GAME_ADDRESS(0, 0x00742B5C);
// The weather of the field (none when Air Lock or Cloud Nine is in battle).
// Found in the code of Swift Swim of ORAS.
constexpr uptr kControllerGetFieldWeather = GAME_ADDRESS(0, 0x00742D94);
constexpr uptr kBroadcasterRegister = GAME_ADDRESS(0x006F6308, 0x00743EFC);
constexpr uptr kBroadcasterFindListener = GAME_ADDRESS(0x006F6708, 0x007442FC);
constexpr uptr kBroadcasterUnregister = GAME_ADDRESS(0x006F6514, 0x00744108);
constexpr uptr kAddTerrain = GAME_ADDRESS(0x006CE120, 0x00718B10);

constexpr uptr kRegisterAbilityListener = GAME_ADDRESS(0x00710DB0, 0x0076063C);
constexpr uptr kRegisterMoveListener = GAME_ADDRESS(0x0071328C, 0x00762B18);

// The three functions that register the reactions of a held item. The first
// registers the item of a Pokémon (a Pokémon, no result). The second does the
// same after a check of the battle server. The third registers an item for a
// short time (a Pokémon and an item). ORAS only.
constexpr uptr kRegisterItemListener = GAME_ADDRESS(0, 0x007A8124);
constexpr uptr kRegisterItemListenerChecked = GAME_ADDRESS(0, 0x007A1D54);
constexpr uptr kRegisterTemporaryItemListener = GAME_ADDRESS(0, 0x007A821C);
/// The two places of the battle code that compare the item of a Pokémon with
/// the number of items of the game (776). The battle removes an item that is
/// above this number. ORAS only.
/// The code of the Run command (ORAS only). The first is the branch that
/// sends a trainer battle to the message "no running from a trainer": the
/// target of the branch decides. The second compares the result of the test
/// of the trapping abilities and moves with "no trap" (5). The third is the
/// test of the player's chance in the code that makes the Pokémon run away:
/// the game skips the chance when the battle is not a wild one.
constexpr uptr kRunTrainerBranch = GAME_ADDRESS(0, 0x006F90D8);
constexpr uptr kRunTrapCompare = GAME_ADDRESS(0, 0x006F9148);
constexpr uptr kRunChanceCompare = GAME_ADDRESS(0, 0x00763C94);
constexpr uptr kItemLimitCheck1 = GAME_ADDRESS(0, 0x0076F7C4);
constexpr uptr kItemLimitCheck2 = GAME_ADDRESS(0, 0x007962D4);
/// The check of the second function (a Pokémon number, and the number 5).
/// It returns 1 when the check refuses the registration. ORAS only.
constexpr uptr kItemListenerCheck = GAME_ADDRESS(0, 0x0077526C);

constexpr uptr kLoadAnimation = GAME_ADDRESS(0x006FF9EC, 0x0074E908);
/// The step of the battle scene that shows the trainer of a side and its first
/// Pokémon (the scene, true for the player, true for the fade). Returns true
/// when the step is finished. ORAS only.
constexpr uptr kStartSideEntry = GAME_ADDRESS(0, 0x00750BB8);
/// Adds the 3D model of a trainer to the battle scene. ORAS only.
constexpr uptr kAddTrainerModelToScene = GAME_ADDRESS(0, 0x0074E05C);
/// Adds the parts of a trainer to the scene, one by one with the scene
/// functions. ORAS only.
constexpr uptr kTrainerPartsToScene = GAME_ADDRESS(0, 0x00456080);
/// Loads a sequence of the battle scene and starts it (the scene, the file),
/// and the function that returns true when the sequence is finished (the scene,
/// true to keep the resources). ORAS only.
constexpr uptr kStartSequence = GAME_ADDRESS(0, 0x007510A8);
constexpr uptr kIsSequenceFinished = GAME_ADDRESS(0, 0x00750954);
/// The function of a trainer model that starts one of its motions (the model,
/// the number of the motion). It is in the main code. ORAS only.
constexpr uptr kChangeTrainerMotion = GAME_ADDRESS(0, 0x004559B4);
constexpr uptr kLoadEffect = GAME_ADDRESS(0, 0x0076728C);
/// Makes an effect that the battle shows (the list of effects, a description
/// of the file, true to draw it in front of the Pokémon). Returns the effect.
/// ORAS only.
constexpr uptr kCreateEffect = GAME_ADDRESS(0, 0x007501F0);

/// The update of the move choice of a battle of one against one (a virtual
/// function of the screen), and the function that shows or hides a pane of a
/// layout (the layout, its number, the pane, true to show). ORAS only.
constexpr uptr kMoveSelectUpdate = GAME_ADDRESS(0, 0x0078CDB0);
constexpr uptr kSetPaneVisibility = GAME_ADDRESS(0, 0x006F46B0);

constexpr uptr kGetHpGaugePane = GAME_ADDRESS(0x0048D760, 0x004BCD08);
constexpr uptr kPokemonModelTable = GAME_ADDRESS(0, 0x083F84C0);

constexpr uptr kMenuEntryHpPp = GAME_ADDRESS(0x00777084, 0x007CB09C);
constexpr uptr kMenuEntryBall = GAME_ADDRESS(0x0077709C, 0x007CB0B4);
constexpr uptr kMenuEntryStatus = GAME_ADDRESS(0x007770B4, 0x007CB0CC);
constexpr uptr kMenuEntryBattle = GAME_ADDRESS(0x007770CC, 0x007CB0E4);

constexpr uptr kMasterBallCheck = GAME_ADDRESS(0x006D8334, 0x007227A4);
constexpr uptr kMasterBallBranch = GAME_ADDRESS(0x006D8348, 0x007227B8);

constexpr uptr kBallCatchRate = GAME_ADDRESS(0x006D8EF4, 0x007232E4);

/// Opponent: the write that says "a Mega Evolution is chosen this turn".
constexpr uptr kMegaChosenThisTurn = GAME_ADDRESS(0x006B63D4, 0x007007C0);
/// Opponent: the write that says "this trainer used its Mega Evolution".
constexpr uptr kMegaUsedByOpponent = GAME_ADDRESS(0x006B378C, 0x006FDA74);
/// Player, Mega Evolution button: the call that asks "was a Mega Evolution
/// used in this battle?".
constexpr uptr kMegaButtonUsedCall = GAME_ADDRESS(0x0074D248, 0x0079FA98);
/// Player, Mega Evolution button: the branch taken when another Pokemon chose
/// a Mega Evolution this turn.
constexpr uptr kMegaButtonTurnBranch = GAME_ADDRESS(0x0074D268, 0x0079FAB8);

} // namespace address
} // namespace battle
