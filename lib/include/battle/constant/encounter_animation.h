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
 * @file encounter_animation.h
 * @brief The animations at the start of a battle.
 */

#pragma once

#include <types.h>

#include "core/game.h"

namespace battle {
#ifdef GAME_XY
enum class EncounterAnimationId : u8 {
  kNone = 0,
  kWildGrass = 1,
  kWildGrassRed = 2,
  kWildGrassBlue = 3,
  kWildGrassYellow = 4,
  kWildWater = 5,
  kWildCave = 6,
  kWildSnow = 7,
  kWildLongGrass = 8,
  kWildSwamp = 9,
  kWildRock = 10,
  kWildDesert = 11,
  kHordeGrass = 12,
  kHordeGrassRed = 13,
  kHordeGrassBlue = 14,
  kHordeGrassYellow = 15,
  kHordeCave = 16,
  kSurprise = 17,
  kSurpriseGrass = 18,
  kSurpriseFlight = 19,
  kSurpriseCave = 20,
  kSurpriseDust = 21,
  kSurpriseLand = 22,
  kPokeX = 23,
  kPokeY = 24,
  kPokeZ = 25,
  kWildSpecial01 = 26,
  kTrainerNormal2d = 27,
  kTrainerNormal3d = 28,
  kTrainerMulti2d = 29,
  kTrainerMulti3d = 30,
  kTrainerSky = 31,
  kRival = 32,
  kBugGymLeader = 33,
  kRockGymLeader = 34,
  kFightingGymLeader = 35,
  kGrassGymLeader = 36,
  kElectricGymLeader = 37,
  kFairyGymLeader = 38,
  kPsychicGymLeader = 39,
  kIceGymLeader = 40,
  kFlare = 41,
  kFlareBoss = 42,
  kEliteFourSteel = 43,
  kEliteFourFire = 44,
  kEliteFourDragon = 45,
  kEliteFourWater = 46,
  kChampion = 47,
  kAz = 48,
  kGymLeaderRematch = 49,
  kEliteFourRematch = 50,
  kChampionRematch = 51,
  kBattleChateauBoss = 52,
  kLinkBattle = 53,
  kLinkMulti = 54,
  kWcsQualifier = 55,
  kWcsFinal = 56,
  kFriend = 57,
  kFlare2d = 58,
  kPokeX2 = 59,
  kPokeY2 = 60,
  kFightingGymLeader2 = 61,
  kFightingGymLeader3 = 62,
  kSnorlax = 63,
};
#else
enum class EncounterAnimationId : u8 {
  kWildGeneric = 0,
  kWildGrass = 1,
  kWildAshes = 2,
  kWildWater = 3,
  kWildDive = 4,
  kWildCave = 5,
  kWildSand = 6,
  kWildIce = 7,
  kWildLongGrass = 8,
  kWildRock = 9,
  kHordeGrass = 10,
  kHordeCave = 11,
  kHordeIce = 12,
  kHordeLongGrass = 13,
  kContactGrass = 14,
  kContactWater = 15,
  kSkyTripLatias = 16,
  kSkyTripGiratina = 17,
  kSkyTripTrio = 18,
  kHiddenSpecial = 19,
  kHiddenHoOh = 20,
  kHiddenLugia = 21,
  kHiddenBeasts = 22,
  kHiddenLake = 23,
  kHiddenSwords = 24,
  kHiddenTao = 25,
  kHiddenHeatran = 26,
  kKyogre = 27,
  kGroudon = 28,
  kRayquaza = 29,
  kRegirock = 30,
  kRegice = 31,
  kRegisteel = 32,
  kRegigigas = 33,
  kDeoxys = 34,
  kTrainerNormal2d = 35,
  kTrainerNormal3d = 36,
  kTrainerMulti2d = 37,
  kSupportFemale3d = 38,
  kSupportMale3d = 39,
  kRival3dFirstHalf = 40,
  kRival3dSecondHalf = 41,
  kDeltaTrainer = 42,
  kDeltaTrainerFirst = 43,
  kGymLeaderRock = 44,
  kGymLeaderFighting = 45,
  kGymLeaderElectric = 46,
  kGymLeaderFire = 47,
  kGymLeaderNormal = 48,
  kGymLeaderFlying = 49,
  kGymLeaderPsychic = 50,
  kGymLeaderWater = 51,
  kMagmaTeam = 52,
  kMagmaTeamMulti = 53,
  kMagmaTeamBand = 54,
  kMagmaTeamBoss = 55,
  kAquaTeam = 56,
  kAquaTeamMulti = 57,
  kAquaTeamBand = 58,
  kAquaTeamBoss = 59,
  kEliteFourDark = 60,
  kEliteFourGhost = 61,
  kEliteFourIce = 62,
  kEliteFourDragon = 63,
  kChampion = 64,
  kBattleHouseBoss = 65,
  kLinkBattle = 66,
  kLinkMulti = 67,
  kWcsQualifier = 68,
  kWcsFinal = 69,
  kHordeSand = 70,
  kHordeGeneric = 71,
  kHordeAshes = 72,
};
#endif
} // namespace battle

using battle::EncounterAnimationId;
