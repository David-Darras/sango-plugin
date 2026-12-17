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
 * @brief The addresses of the pokemon domain: Pokémon data, items, moves, evolutions.
 */

#pragma once

#include "core/game.h"
#include "core/types.h"

namespace pokemon {
namespace address {

constexpr uptr kAppStatusSetupPokemonInfo = GAME_ADDRESS(0x006C5C60, 0x007144FC);
constexpr uptr kDataAccessorEncrypt = GAME_ADDRESS(0x00168814, 0x00168DCC);
constexpr uptr kDataAccessorDecrypt = GAME_ADDRESS(0x00168884, 0x00168E3C);
constexpr uptr kDataAccessorInitialize = GAME_ADDRESS(0x0013AA9C, 0x0012C2BC);
constexpr uptr kUtilsLoadPokemonExperienceTable = GAME_ADDRESS(0x00167FD4, 0x0016886C);
constexpr uptr kUtilsGetPokemonMinimumExperience = GAME_ADDRESS(0x001681BC, 0x00168A28);
constexpr uptr kUtilsGetPokemonLevelFromExperience =
    GAME_ADDRESS(0x00168D60, 0x0014FDAC);
constexpr uptr kUtilsIsShiny = GAME_ADDRESS(0x00168AC8, 0x00168F48);
/// The calculation of the six statistics and the effect of the nature.
constexpr uptr kCalcMaxHp = GAME_ADDRESS(0x00168DA8, 0x001690C8);
constexpr uptr kCalcAttack = GAME_ADDRESS(0x00150280, 0x0014FCF4);
constexpr uptr kCalcDefense = GAME_ADDRESS(0x001502B0, 0x0014FD24);
constexpr uptr kCalcSpecialAttack = GAME_ADDRESS(0x001502E0, 0x0014FDF4);
constexpr uptr kCalcSpecialDefense = GAME_ADDRESS(0x00150310, 0x0014FE24);
constexpr uptr kCalcSpeed = GAME_ADDRESS(0x00150250, 0x0014FCC4);
constexpr uptr kCalcNatureCorrection = GAME_ADDRESS(0x00168C20, 0x00169024);
/// Tells if a nature raises or lowers a statistic. The screens use it to color the statistics.
constexpr uptr kNaturePowerTransform = GAME_ADDRESS(0x0039D2C4, 0x003B41B0);
constexpr uptr kUtilsToShiny = GAME_ADDRESS(0x00168B68, 0x00168F6C);
constexpr uptr kUtilsToNormal = GAME_ADDRESS(0x00168BC8, 0x00168FCC);
/// The function that turns the starting settings of a new Pokémon into exact values. It draws the
/// shiny value, and it repeats the draw more times when the player has the Shiny Charm.
constexpr uptr kResolveStartSettings = GAME_ADDRESS(0x0014F600, 0x0014EC00);
constexpr uptr kGetSpeciesName = GAME_ADDRESS(0x00399BB8, 0x003B08F8);
/// The function of the Pokémon icons that gives the file of the archive 91 for
/// a species, a form, a sex and an egg flag. XY: not known.
constexpr uptr kGetIconFile = GAME_ADDRESS(0, 0x0041EC98);
/// The function of the Pokédex pictures that gives the file of the archive 263
/// for a Pokémon: it reads the species (u16), the form (u8), the sex (u8) and
/// the other-colors flag (u8) of a structure, and returns 0 for a species that
/// it does not know. XY: not known.
constexpr uptr kGetPictureFile = GAME_ADDRESS(0, 0x004583E0);
/// The function that changes an icon with a palette into pixels, with a work
/// buffer: the image, the buffer and its size. XY: not known.
constexpr uptr kExpandIcon = GAME_ADDRESS(0, 0x0034FC18);
/// The same, with darker colors: the Pokédex. XY: not known.
constexpr uptr kExpandDarkIcon = GAME_ADDRESS(0, 0x0034FDA8);
/// The same, with a work buffer of a heap, for the screens that draw an icon
/// on a 3D model: the image and the heap. XY: not known.
constexpr uptr kExpandModelIcon = GAME_ADDRESS(0, 0x00139D60);
constexpr uptr kGetDefaultNickname = GAME_ADDRESS(0x0014F500, 0x00139E40);
constexpr uptr kSetAbilityName = GAME_ADDRESS(0x004287C8, 0x0045108C);
constexpr uptr kSetMoveName = GAME_ADDRESS(0x0042820C, 0x004509F4);
constexpr uptr kGetAbilityName = GAME_ADDRESS(0x00399E50, 0x003B0D1C);
constexpr uptr kGetAbilityDescription = GAME_ADDRESS(0x00399E24, 0x003B0CF0);
constexpr uptr kGetMoveName = GAME_ADDRESS(0x0039EF68, 0x003B5C54);
constexpr uptr kLoadMoveData = GAME_ADDRESS(0x00175130, 0x00175FB4);
/// The description function is at 0x003B79D8.
constexpr uptr kItemDataGetName = GAME_ADDRESS(0x003A0CAC, 0x003B7A64);
constexpr uptr kMoveDataTable = GAME_ADDRESS(0x005E8EB0, 0x0062B3A0);
/// The move data that the game keeps: a pointer to the buffer of the last move
/// (offset 4) and a pointer to the cache (offset 8). XY: not known.
constexpr uptr kMoveDataCache = GAME_ADDRESS(0, 0x00617A6C);
/// XY: not verified (2 calls).
constexpr uptr kCreatePokemon = GAME_ADDRESS(0x004424C4, 0x0046FE44);
constexpr uptr kAddPokemonToTeam = GAME_ADDRESS(0x0039FA78, 0x003B6754);
constexpr uptr kAppStatusUpdatePokemon = GAME_ADDRESS(0x006C64F8, 0x007122B4);
constexpr uptr kGetStats = GAME_ADDRESS(0x004A3174, 0x004D30BC);
constexpr uptr kGetEvs = GAME_ADDRESS(0x004A2AE4, 0x004D2A2C);
constexpr uptr kGetIvs = GAME_ADDRESS(0x004A2B6C, 0x004D2AB4);
constexpr uptr kPokedexFormTable = GAME_ADDRESS(0x0054BB34, 0x0058C4A4);
constexpr uptr kPokedexGetFormIndex = GAME_ADDRESS(0, 0x004EB37C);
constexpr uptr kCheckEggHatching = GAME_ADDRESS(0x006D7BAC, 0x00715D8C);
constexpr uptr kDayCareUpdate = GAME_ADDRESS(0, 0x007111F8);
/// The training friendship of a Pokémon (the steps that an egg has left before it hatches). The check of the eggs reads it: an egg
/// hatches when it is 0. XY: not found yet.
constexpr uptr kGetTrainingFriendship = GAME_ADDRESS(0, 0x004D224C);
/// True for an egg (the second parameter 0: only a legal egg). XY: not found yet.
constexpr uptr kIsEgg = GAME_ADDRESS(0, 0x004D3024);
constexpr uptr kEggGeneration = GAME_ADDRESS(0, 0x00711364);
constexpr uptr kDayCareMaxExp = GAME_ADDRESS(0x00438DBC, 0x00465A34);
/// XY: not verified (4 branches).
constexpr uptr kReplacePokemonModel = GAME_ADDRESS(0x00443818, 0x004713FC);
constexpr uptr kPokemonModelSettings = GAME_ADDRESS(0x00442000, 0x0046F950);
/// Gives the box of a model to the screens that fit it in a frame (Boxes,
/// Summary, Pokédex...).
constexpr uptr kPokemonModelFrameBox = GAME_ADDRESS(0x00450778, 0x00480074);
constexpr uptr kEncounterSetPokemon = GAME_ADDRESS(0, 0x0078DB30);
constexpr uptr kItemDataInitialize = GAME_ADDRESS(0x003A0DE8, 0x003B7B9C);
/// The two functions that the Bag calls to use a medicine on a Pokémon: the
/// check (a Pokémon, an item, a move, the heap) and the effect (a Pokémon, an
/// item, a move, the place, the helper of the Poké Assist power, the heap).
/// ORAS only.
constexpr uptr kItemRecoverCheck = GAME_ADDRESS(0, 0x0046DC98);
constexpr uptr kItemRecover = GAME_ADDRESS(0, 0x0046CE6C);
/// The function of the Bag (a CRO) that makes the HP bar count up after a
/// medicine: the Bag object, the counter, the new HP, the maximum HP and the
/// place of the Pokémon. ORAS only.
constexpr uptr kBagHpBarStep = GAME_ADDRESS(0, 0x00704AD8);
/// The table of the item icons: one 32-bit number for each item. It gives the
/// file of the icon in the archive of the item icons. ORAS only.
constexpr uptr kItemIconTable = GAME_ADDRESS(0, 0x0057C648);
/// The three places in the game code that hold the address of the table of the
/// item icons. ORAS only.
constexpr uptr kItemIconTableUser1 = GAME_ADDRESS(0, 0x0041E518);
constexpr uptr kItemIconTableUser2 = GAME_ADDRESS(0, 0x0041E5A0);
constexpr uptr kItemIconTableUser3 = GAME_ADDRESS(0, 0x0041E73C);
constexpr uptr kItemDataGetParam = GAME_ADDRESS(0x004A3D3C, 0x004D3C84);
constexpr uptr kLoadEvolutionTable = GAME_ADDRESS(0x0039A23C, 0x003B1108);
/// Makes a Pokémon evolve (the Pokémon, the next species, the place of the
/// evolution in the table). The form stays the same.
constexpr uptr kCoreEvolve = GAME_ADDRESS(0x0039E830, 0x003B5588);
/// Changes the form of a Pokémon (the Pokémon, the form): the ability, the
/// gender and the stats follow.
constexpr uptr kCoreChangeForm = GAME_ADDRESS(0x0039D56C, 0x003B4458);
/// The species and the form of the data of a Pokémon (the data is at +12 of
/// the Pokémon).
constexpr uptr kAccessorGetSpecies = GAME_ADDRESS(0x001532BC, 0x00153318);
constexpr uptr kAccessorGetForm = GAME_ADDRESS(0x00153284, 0x001532E0);
constexpr uptr kLoadMegaEvolutionTable = GAME_ADDRESS(0x00168108, 0x00168974);
constexpr uptr kGetMegaEvolvedFormNo = GAME_ADDRESS(0, 0x004D09E8);
/// Returns the first block of the data of a Pokémon (the data, 0). The
/// byte at +21 has the gender in the bits 1 and 2 and the form in the 5 high bits.
constexpr uptr kAccessorGetBlock = GAME_ADDRESS(0, 0x0016BC00);
constexpr uptr kCoreDataGetSpecies = GAME_ADDRESS(0, 0x00153310);
constexpr uptr kCoreDataGetItem = GAME_ADDRESS(0, 0x004D3094);
/// Returns true when the Pokémon knows a move (the Pokémon, the move).
constexpr uptr kCoreDataHasMove = GAME_ADDRESS(0, 0x004D347C);
/// Returns the ability of the data of a Pokémon (the data is at +12 of the
/// Pokémon).
constexpr uptr kPokemonDataGetAbility = GAME_ADDRESS(0, 0x004D1934);
constexpr uptr kSpeciesBound[] = {
    GAME_ADDRESS(0, 0x00168868), GAME_ADDRESS(0, 0x003B0ACC),
    GAME_ADDRESS(0, 0x003B0C14), GAME_ADDRESS(0, 0x00139FB4)};
constexpr uptr kResetMegaEvolution = GAME_ADDRESS(0x00441778, 0x0046F1FC);
constexpr uptr kScriptCreatePokemon = GAME_ADDRESS(0x00720444, 0x0077279C);
constexpr uptr kScriptAddPokemonToTeam = GAME_ADDRESS(0x007024A4, 0x0073F474);
constexpr uptr kGiftPokemonTable = GAME_ADDRESS(0x007A105C, 0x007EC06C);
constexpr uptr kTradePokemonTable = GAME_ADDRESS(0x0054807C, 0x00586AE8);
constexpr uptr kStaticEncounterTable = GAME_ADDRESS(0, 0x007E4B20);
constexpr uptr kHealTeam = GAME_ADDRESS(0x0039F2E4, 0x003B5FC0);
constexpr uptr kRemovePokemonFromTeam = GAME_ADDRESS(0x0039F3BC, 0x003B6098);
constexpr uptr kResetNickname = GAME_ADDRESS(0x0039E468, 0x003B51C0);
constexpr uptr kUpdateRuntimeData = GAME_ADDRESS(0x0039C730, 0x003B360C);
constexpr uptr kInitializePokemon = GAME_ADDRESS(0x0039ECEC, 0x0011F754);
constexpr uptr kCreateCoreDataFromDescriptor = GAME_ADDRESS(0, 0x0014EF94);
constexpr uptr kBattleCheckPokemonCaptured = GAME_ADDRESS(0x006DA3E4, 0x007247C8);
constexpr uptr kTechnicalMachineMoveTable = GAME_ADDRESS(0x00567A02, 0x005A69E2);
constexpr uptr kDatabase = GAME_ADDRESS(0x005D4B7C, 0x00617A00);
constexpr uptr kLoadMovepool = GAME_ADDRESS(0x0014F594, 0x0014EB80);
constexpr uptr kMovepool = GAME_ADDRESS(0, 0x08029330);
constexpr uptr kMovepoolPointer = GAME_ADDRESS(0, 0x00617A28);
/// The pointer to the learnsets that the game keeps after a load.
constexpr uptr kMovepoolCachePointer = GAME_ADDRESS(0, 0x00617A34);
/// The pointers to the experience table and the evolution table that the game
/// loaded, and to the tables that it keeps after a load (the same for the Mega
/// Evolution table that it loaded). ORAS only.
constexpr uptr kExperienceTablePointer = GAME_ADDRESS(0, 0x00617A20);
constexpr uptr kExperienceTableCachePointer = GAME_ADDRESS(0, 0x00617A24);
constexpr uptr kEvolutionTablePointer = GAME_ADDRESS(0, 0x00617A38);
constexpr uptr kEvolutionTableCachePointer = GAME_ADDRESS(0, 0x00617A3C);
constexpr uptr kMegaEvolutionTablePointer = GAME_ADDRESS(0, 0x00617A44);
constexpr uptr kItemEvTotalLimitCheck = GAME_ADDRESS(0x0044A600, 0x0047888C);
constexpr uptr kItemEvTotalLimitCheck2 = GAME_ADDRESS(0x0044A664, 0x004788F0);
constexpr uptr kItemEvTotalLimitClamp = GAME_ADDRESS(0x0044A670, 0x004788FC);
constexpr uptr kItemEvStatLimitCheck1 = GAME_ADDRESS(0x00440948, 0x0046E104);
constexpr uptr kItemEvStatLimitCheck2 = GAME_ADDRESS(0x004409E8, 0x0046E1A4);
constexpr uptr kItemEvStatLimitCheck3 = GAME_ADDRESS(0x00440A88, 0x0046E244);
constexpr uptr kItemEvStatLimitCheck4 = GAME_ADDRESS(0x00440B24, 0x0046E2E0);
constexpr uptr kItemEvStatLimitCheck5 = GAME_ADDRESS(0x00440BC0, 0x0046E37C);
constexpr uptr kItemEvStatLimitCheck6 = GAME_ADDRESS(0x00440C60, 0x0046E41C);

constexpr uptr kUtilsFromBallIdToItemId = GAME_ADDRESS(0x003A0610, 0x003B7300);

/// The skeleton motion of a Pokémon model (the animations of the pack section
/// 5). ORAS only. The vtable is the one of the motion object that the game
/// makes for each Pokémon model. The functions are: set up the motion with its
/// data, the model and the heap; move the motion forward one frame; copy the
/// bones of the motion to a model; make a block of memory in a game heap.
constexpr uptr kMotionVtable = GAME_ADDRESS(0, 0x005DED60);
constexpr uptr kMotionInitialize = GAME_ADDRESS(0, 0x003C0CB4);
constexpr uptr kMotionUpdate = GAME_ADDRESS(0, 0x003BFCBC);
constexpr uptr kMotionApplyToModel = GAME_ADDRESS(0, 0x003BED24);
constexpr uptr kMotionIsAvailable = GAME_ADDRESS(0, 0x003ADDB0);
constexpr uptr kHeapNew = GAME_ADDRESS(0, 0x001235A8);
/// Plays the cry of a Pokémon. Arguments: the voice (0), the species, the form,
/// the kind of cry (0), and true for a cry in 3D. ORAS only.
constexpr uptr kPlayCry = GAME_ADDRESS(0, 0x004500C0);
/// Reads the two files of a cry for a voice player: the player, the file of
/// the sequence, the file of the wave archive and a heap. kPlayCry calls it.
/// ORAS only.
constexpr uptr kLoadCryFiles = GAME_ADDRESS(0, 0x0044CC78);
/// The voice players of the game: the number of players is at +12 of the first
/// address, and the second address is the array of players. ORAS only.
constexpr uptr kVoiceManager = GAME_ADDRESS(0, 0x005F4F88);
constexpr uptr kVoicePlayers = GAME_ADDRESS(0, 0x00630F2C);

} // namespace address
} // namespace pokemon
