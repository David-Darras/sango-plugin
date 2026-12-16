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
 * @file trainer.h
 * @brief The ids of the trainers.
 *
 * The first names are by hand. The others were made from the texts of the
 * game: a map, a title and a name, for example kRoute102YoungsterCalvin. A trainer with no known map has the name
 * kTrainer<n>. A rematch ends with "Rematch".
 */

#pragma once

#include <types.h>

namespace battle {

/// The id of a trainer of the game.
enum class TrainerId : u16 {
  kNone = 0,

  // The trainer of Petalburg Woods that no map gives.
  kPetalburgWoodsTeamAquaGrunt = 20,

  // The names below were made from the texts of the game.

  // Route 103
  kRoute103PokemonTrainerBrendan = 1,
  kRoute103PokemonTrainerBrendan2 = 2,
  kRoute103PokemonTrainerBrendan3 = 3,
  kRoute103PokemonTrainerMay = 4,
  kRoute103PokemonTrainerMay2 = 5,
  kRoute103PokemonTrainerMay3 = 6,
  kRoute103AromaLadyDaisy = 11,
  kRoute103TwinsAmyLiv = 12,
  kRoute103FishermanAndrew = 13,
  kRoute103TwinsAmyLivRematch = 55,
  kRoute103TwinsAmyLivRematch2 = 368,
  kRoute103TwinsAmyLivRematch3 = 596,
  kRoute103TwinsAmyLivRematch4 = 597,
  kRoute103PokeFanMiguel = 644,
  kRoute103PokeFanMiguelRematch = 651,
  kRoute103PokeFanMiguelRematch2 = 652,
  kRoute103PokeFanMiguelRematch3 = 653,
  kRoute103PokeFanMiguelRematch4 = 654,

  // Route 102
  kRoute102YoungsterCalvin = 7,
  kRoute102BugCatcherRick = 8,
  kRoute102LassTiana = 10,
  kRoute102YoungsterCalvinRematch = 195,
  kRoute102YoungsterCalvinRematch2 = 196,
  kRoute102YoungsterCalvinRematch3 = 197,
  kRoute102YoungsterCalvinRematch4 = 198,
  kRoute102YoungsterAllen = 301,

  // Petalburg Woods
  kPetalburgWoodsBugCatcherLyle = 9,
  kPetalburgWoodsBugCatcherJames = 302,
  kPetalburgWoodsBugCatcherJamesRematch = 477,
  kPetalburgWoodsBugCatcherJamesRematch2 = 478,
  kPetalburgWoodsBugCatcherJamesRematch3 = 479,
  kPetalburgWoodsBugCatcherJamesRematch4 = 480,

  // Route 104 North
  kRoute104NorthFishermanIvan = 14,
  kRoute104NorthLassHaley = 17,
  kRoute104NorthLassHaleyRematch = 199,
  kRoute104NorthLassHaleyRematch2 = 200,
  kRoute104NorthLassHaleyRematch3 = 201,
  kRoute104NorthLassHaleyRematch4 = 202,
  kRoute104NorthTwinsGinaMia = 275,
  kRoute104NorthLadyCindyRematch4 = 559,
  kRoute104NorthLadyCindy = 640,
  kRoute104NorthLadyCindyRematch = 655,
  kRoute104NorthLadyCindyRematch2 = 656,
  kRoute104NorthLadyCindyRematch3 = 657,

  // Route 114
  kRoute114FishermanClaude = 15,
  kRoute114HikerLenny = 90,
  kRoute114HikerLucas = 91,
  kRoute114CamperShane = 92,
  kRoute114PokeManiacSteve = 94,
  kRoute114FishermanNolan = 272,
  kRoute114KindlerBernie = 366,
  kRoute114PokeManiacSteveRematch = 401,
  kRoute114PokeManiacSteveRematch2 = 402,
  kRoute114PokeManiacSteveRematch3 = 403,
  kRoute114PokeManiacSteveRematch4 = 404,
  kRoute114KindlerBernieRematch = 405,
  kRoute114KindlerBernieRematch2 = 406,
  kRoute114KindlerBernieRematch3 = 407,
  kRoute114KindlerBernieRematch4 = 408,
  kRoute114TeammatesTyraIvy = 632,

  // Route 104 South
  kRoute104SouthYoungsterBilly = 16,
  kRoute104SouthRichBoyWinstonRematch4 = 560,
  kRoute104SouthRichBoyWinston = 639,
  kRoute104SouthRichBoyWinstonRematch = 658,
  kRoute104SouthRichBoyWinstonRematch2 = 659,
  kRoute104SouthRichBoyWinstonRematch3 = 660,

  // Route 116
  kRoute116SchoolkidJerry = 18,
  kRoute116SchoolkidKaren = 19,
  kRoute116YoungsterJoey = 23,
  kRoute116BugCatcherJose = 24,
  kRoute116LassJanice = 25,
  kRoute116HikerClark = 273,
  kRoute116SchoolkidJerryRematch = 413,
  kRoute116SchoolkidJerryRematch2 = 414,
  kRoute116SchoolkidJerryRematch3 = 415,
  kRoute116SchoolkidJerryRematch4 = 416,
  kRoute116SchoolkidKarenRematch = 417,
  kRoute116SchoolkidKarenRematch2 = 418,
  kRoute116SchoolkidKarenRematch3 = 419,
  kRoute116SchoolkidKarenRematch4 = 420,

  // Aqua Hideout
  kAquaHideoutTeamAquaGrunt = 21,
  kAquaHideoutTeamAquaGrunt2 = 179,
  kAquaHideoutTeamAquaGrunt3 = 180,
  kAquaHideoutTeamAquaGrunt4 = 206,

  // Rustboro City Gym
  kRustboroCityGymYoungsterTommy = 22,
  kRustboroCityGymLeaderRoxanne = 561,
  kRustboroCityGymYoungsterJosh = 562,
  kRustboroCityGymSchoolkidGeorgia = 667,

  // Route 105
  kRoute105SwimmerLuis = 26,
  kRoute105SwimmerAustin = 27,
  kRoute105SwimmerBeverly = 28,
  kRoute105SwimmerDawn = 29,
  kRoute105RuinManiacFoster = 595,
  kRoute105TriathleteVin = 716,

  // Route 106
  kRoute106SwimmerDouglas = 30,
  kRoute106SwimmerNicole = 31,
  kRoute106FishermanElliot = 32,
  kRoute106FishermanNed = 33,
  kRoute106TriathleteCaleb = 163,
  kRoute106FishermanElliotRematch = 369,
  kRoute106FishermanElliotRematch2 = 370,
  kRoute106FishermanElliotRematch3 = 371,
  kRoute106FishermanElliotRematch4 = 372,
  kRoute106BackpackerGraeme = 720,
  kRoute106BackpackerGraemeRematch = 725,
  kRoute106BackpackerGraemeRematch2 = 726,
  kRoute106BackpackerGraemeRematch3 = 727,
  kRoute106BackpackerGraemeRematch4 = 728,

  // Mauville City Gym
  kMauvilleCityGymGuitaristKirk = 34,
  kMauvilleCityGymGuitaristShawn = 35,
  kMauvilleCityGymLeaderWattson = 567,
  kMauvilleCityGymYoungsterBen = 568,
  kMauvilleCityGymBattleGirlVivian = 614,

  // Route 107
  kRoute107SwimmerDarrin = 36,
  kRoute107SwimmerTony = 37,
  kRoute107SwimmerDenise = 38,
  kRoute107SwimmerBeth = 39,
  kRoute107SwimmerTonyRematch = 511,
  kRoute107SwimmerTonyRematch2 = 512,
  kRoute107SwimmerTonyRematch3 = 513,
  kRoute107SwimmerTonyRematch4 = 514,
  kRoute107SisBroLisaRay = 550,

  // Route 108
  kRoute108SwimmerJerome = 40,
  kRoute108SwimmerMatthew = 41,
  kRoute108SwimmerTara = 42,
  kRoute108SwimmerMissy = 43,
  kRoute108AceTrainerNeville = 806,
  kRoute108AceTrainerNevilleRematch = 810,
  kRoute108AceTrainerNevilleRematch2 = 811,
  kRoute108AceTrainerNevilleRematch3 = 812,
  kRoute108AceTrainerNevilleRematch4 = 813,
  kRoute108AceTrainerConstance = 814,

  // Route 109
  kRoute109SwimmerDavid = 44,
  kRoute109SwimmerAlice = 45,
  kRoute109SailorHuey = 46,
  kRoute109SailorEdmond = 47,
  kRoute109TuberLola = 48,
  kRoute109TuberGwen = 359,
  kRoute109FishermanCarter = 360,
  kRoute109TuberCarmen = 361,
  kRoute109TuberLolaRematch = 373,
  kRoute109TuberLolaRematch2 = 374,
  kRoute109TuberLolaRematch3 = 375,
  kRoute109TuberLolaRematch4 = 376,
  kRoute109TuberRicky = 564,
  kRoute109TuberRickyRematch = 598,
  kRoute109TuberRickyRematch2 = 599,
  kRoute109TuberRickyRematch3 = 600,
  kRoute109TuberRickyRematch4 = 601,
  kRoute109YoungCoupleMelPaul = 633,
  kRoute109AceTrainerPortia = 815,
  kRoute109AceTrainerPortiaRematch = 819,
  kRoute109AceTrainerPortiaRematch2 = 820,
  kRoute109AceTrainerPortiaRematch3 = 821,
  kRoute109AceTrainerPortiaRematch4 = 822,

  // Route 110 B
  kRoute110BTriathleteJacob = 49,
  kRoute110BTriathleteAnthony = 50,
  kRoute110BBeautyMelissa = 74,
  kRoute110BTriathleteBenjamin = 274,
  kRoute110BTriathleteBenjaminRematch = 377,
  kRoute110BTriathleteBenjaminRematch2 = 378,
  kRoute110BTriathleteBenjaminRematch3 = 379,
  kRoute110BTriathleteBenjaminRematch4 = 380,
  kRoute110BTriathleteSloan = 714,
  kRoute110BTriathleteDolph = 715,

  // Route 110 A
  kRoute110ACollectorEdwin = 53,
  kRoute110AFishermanDale = 54,
  kRoute110AYoungsterTimmy = 305,
  kRoute110ACollectorEdwinRematch = 385,
  kRoute110ACollectorEdwinRematch2 = 386,
  kRoute110ACollectorEdwinRematch3 = 387,
  kRoute110ACollectorEdwinRematch4 = 388,
  kRoute110APsychicEdward = 565,
  kRoute110APokeFanIsabel = 650,
  kRoute110APokeFanIsabelRematch = 661,
  kRoute110APokeFanIsabelRematch2 = 662,
  kRoute110APokeFanIsabelRematch3 = 663,
  kRoute110APokeFanIsabelRematch4 = 664,

  // Dewford Town Gym
  kDewfordTownGymBlackBeltHideki = 56,
  kDewfordTownGymBattleGirlTessa = 59,
  kDewfordTownGymBattleGirlLaura = 60,
  kDewfordTownGymLeaderBrawly = 563,

  // Route 134
  kRoute134BlackBeltHitoshi = 57,
  kRoute134SwimmerJack = 141,
  kRoute134SwimmerLaurel = 156,
  kRoute134AceTrainerElaine = 228,
  kRoute134BirdKeeperAlex = 504,
  kRoute134DragonTamerAaron = 505,

  // Route 132
  kRoute132BlackBeltKiyo = 58,
  kRoute132SwimmerGilbert = 139,
  kRoute132FishermanRonald = 502,

  // Petalburg Gym Room 1
  kPetalburgGymRoom1AceTrainerRandall = 63,

  // Petalburg Gym Room 3
  kPetalburgGymRoom3AceTrainerParker = 64,

  // Petalburg Gym Room 5
  kPetalburgGymRoom5AceTrainerGeorge = 65,

  // Petalburg Gym Room 7
  kPetalburgGymRoom7AceTrainerBerke = 66,

  // Petalburg Gym Room 2
  kPetalburgGymRoom2AceTrainerMary = 67,

  // Petalburg Gym Room 4
  kPetalburgGymRoom4AceTrainerLori = 68,

  // Petalburg Gym Room 6
  kPetalburgGymRoom6AceTrainerJody = 69,

  // Route 111 C
  kRoute111CTheWinstratesVivi = 76,
  kRoute111CPicnickerIrene = 308,
  kRoute111CCamperTravis = 309,
  kRoute111CTheWinstratesVicky = 578,
  kRoute111CTheWinstratesVictor = 641,
  kRoute111CTheWinstratesVictoria = 642,
  kRoute111CBackpackerEmory = 721,

  // Route 112 B
  kRoute112BHikerBrice = 77,
  kRoute112BHikerTrent = 78,
  kRoute112BCamperLarry = 79,
  kRoute112BPicnickerCarol = 80,
  kRoute112BHikerTrentRematch = 397,
  kRoute112BHikerTrentRematch2 = 398,
  kRoute112BHikerTrentRematch3 = 399,
  kRoute112BHikerTrentRematch4 = 400,

  // Lavaridge Town Gym
  kLavaridgeTownGymKindlerCole = 81,
  kLavaridgeTownGymKindlerAxle = 83,
  kLavaridgeTownGymKindlerAndy = 85,
  kLavaridgeTownGymLeaderFlannery = 569,
  kLavaridgeTownGymAceTrainerZane = 613,
  kLavaridgeTownGymBattleGirlSadie = 615,
  kLavaridgeTownGymNinjaBoyShoji = 823,
  kLavaridgeTownGymNinjaBoyHiromichi = 824,

  // Route 113
  kRoute113YoungsterNeal = 86,
  kRoute113YoungsterDillion = 87,
  kRoute113NinjaBoyLung = 314,
  kRoute113ParasolLadyMadeline = 579,
  kRoute113NinjaBoyLao = 591,
  kRoute113ParasolLadyMadelineRematch = 619,
  kRoute113ParasolLadyMadelineRematch2 = 620,
  kRoute113ParasolLadyMadelineRematch3 = 621,
  kRoute113ParasolLadyMadelineRematch4 = 622,
  kRoute113FairyTaleGirlFranny = 767,
  kRoute113NinjaBoyLaoRematch = 914,
  kRoute113NinjaBoyLaoRematch2 = 915,
  kRoute113NinjaBoyLaoRematch3 = 916,
  kRoute113NinjaBoyLaoRematch4 = 917,

  // Route 117
  kRoute117PokemonBreederLydia = 89,
  kRoute117PokemonBreederIsaac = 126,
  kRoute117BugManiacDerek = 306,
  kRoute117TriathleteDylan = 492,
  kRoute117TriathleteDylanRematch = 494,
  kRoute117TriathleteDylanRematch2 = 495,
  kRoute117TriathleteDylanRematch3 = 496,
  kRoute117TriathleteDylanRematch4 = 497,
  kRoute117PokemonBreederLydiaRematch = 519,
  kRoute117PokemonBreederLydiaRematch2 = 520,
  kRoute117PokemonBreederLydiaRematch3 = 521,
  kRoute117PokemonBreederLydiaRematch4 = 522,
  kRoute117PokemonBreederIsaacRematch = 523,
  kRoute117PokemonBreederIsaacRematch2 = 524,
  kRoute117PokemonBreederIsaacRematch3 = 525,
  kRoute117PokemonBreederIsaacRematch4 = 526,
  kRoute117TeammatesAnnaMeg = 585,
  kRoute117TeammatesAnnaMegRematch = 623,
  kRoute117TeammatesAnnaMegRematch2 = 624,
  kRoute117TeammatesAnnaMegRematch3 = 625,
  kRoute117TeammatesAnnaMegRematch4 = 626,

  // Route 115
  kRoute115ExpertTimothy = 95,
  kRoute115BlackBeltKoichi = 96,
  kRoute115BlackBeltNob = 97,
  kRoute115BattleGirlCyndy = 98,
  kRoute115CollectorHector = 99,
  kRoute115BlackBeltNobRematch = 203,
  kRoute115BlackBeltNobRematch2 = 204,
  kRoute115BlackBeltNobRematch3 = 205,
  kRoute115CollectorHector2 = 315,
  kRoute115BattleGirlCyndyRematch = 409,
  kRoute115BattleGirlCyndyRematch2 = 410,
  kRoute115BattleGirlCyndyRematch3 = 411,
  kRoute115BattleGirlCyndyRematch4 = 412,
  kRoute115ExpertTimothyRematch = 606,
  kRoute115ExpertTimothyRematch2 = 607,
  kRoute115ExpertTimothyRematch3 = 608,
  kRoute115ExpertTimothyRematch4 = 609,
  kRoute115BlackBeltNobRematch4 = 643,
  kRoute115RuinManiacHayes = 786,

  // Route 118
  kRoute118AromaLadyRose = 100,
  kRoute118BirdKeeperPerry = 102,
  kRoute118FishermanBarny = 316,
  kRoute118FishermanWade = 317,
  kRoute118BirdKeeperChester = 318,
  kRoute118GuitaristDalton = 367,
  kRoute118AromaLadyRoseRematch = 421,
  kRoute118AromaLadyRoseRematch2 = 422,
  kRoute118AromaLadyRoseRematch3 = 423,
  kRoute118AromaLadyRoseRematch4 = 424,
  kRoute118GuitaristDaltonRematch = 425,
  kRoute118GuitaristDaltonRematch2 = 426,
  kRoute118GuitaristDaltonRematch3 = 427,
  kRoute118GuitaristDaltonRematch4 = 428,
  kRoute118DelinquentMiley = 799,

  // Route 119 B
  kRoute119BBugManiacBrent = 103,
  kRoute119BBugManiacDonald = 104,
  kRoute119BBugManiacTaylor = 105,
  kRoute119BBugCatcherDoug = 106,
  kRoute119BBugCatcherGreg = 107,
  kRoute119BBugCatcherKent = 108,
  kRoute119BPokemonRangerCatherine = 110,
  kRoute119BPokemonRangerCatherineRematch = 433,
  kRoute119BPokemonRangerCatherineRematch2 = 434,
  kRoute119BPokemonRangerCatherineRematch3 = 435,
  kRoute119BPokemonRangerCatherineRematch4 = 436,
  kRoute119BFishermanEugene = 551,
  kRoute119BBrainsBrawnJaelKael = 731,
  kRoute119BBrainsBrawnJaelKaelRematch = 733,
  kRoute119BBrainsBrawnJaelKaelRematch2 = 734,
  kRoute119BBrainsBrawnJaelKaelRematch3 = 735,
  kRoute119BBrainsBrawnJaelKaelRematch4 = 736,

  // Route 119 A
  kRoute119APokemonRangerJackson = 109,
  kRoute119ABirdKeeperHugh = 111,
  kRoute119ABirdKeeperPhil = 112,
  kRoute119ANinjaBoyYasu = 113,
  kRoute119ANinjaBoyTakashi = 114,
  kRoute119APokemonRangerJacksonRematch = 429,
  kRoute119APokemonRangerJacksonRematch2 = 430,
  kRoute119APokemonRangerJacksonRematch3 = 431,
  kRoute119APokemonRangerJacksonRematch4 = 432,
  kRoute119ANinjaBoyHideo = 616,

  // Fortree City Gym
  kFortreeCityGymBirdKeeperJared = 115,
  kFortreeCityGymBirdKeeperWill = 118,
  kFortreeCityGymCamperTerrell = 516,
  kFortreeCityGymPicnickerKylee = 517,
  kFortreeCityGymLeaderWinona = 571,
  kFortreeCityGymBirdKeeperBran = 730,

  // Route 120 A
  kRoute120ABirdKeeperColin = 119,
  kRoute120ABirdKeeperRobert = 120,
  kRoute120APokemonRangerCarlos = 123,
  kRoute120APokemonRangerJenna = 124,
  kRoute120ABugManiacBrandon = 125,
  kRoute120AAceTrainerJennifer = 323,
  kRoute120AParasolLadyClarissa = 324,
  kRoute120AParasolLadyAngelica = 325,
  kRoute120ABirdKeeperRobertRematch = 437,
  kRoute120ABirdKeeperRobertRematch2 = 438,
  kRoute120ABirdKeeperRobertRematch3 = 439,
  kRoute120ABugManiacBrandonRematch = 441,
  kRoute120ABugManiacBrandonRematch2 = 442,
  kRoute120ABugManiacBrandonRematch3 = 443,
  kRoute120ANinjaBoyTsunao = 618,

  // Meteor Falls Room 1 F 2
  kMeteorFallsRoom1F2DragonTamerNicolas = 129,
  kMeteorFallsRoom1F2DragonTamerNicolasRematch = 481,
  kMeteorFallsRoom1F2OldCoupleJohnJay = 634,
  kMeteorFallsRoom1F2OldCoupleJohnJayRematch = 635,

  // Route 124
  kRoute124SwimmerSpencer = 130,
  kRoute124SwimmerRoland = 131,
  kRoute124SwimmerJenny = 143,
  kRoute124SwimmerGrace = 144,
  kRoute124SwimmerChad = 193,
  kRoute124SwimmerJennyRematch = 507,
  kRoute124SwimmerJennyRematch2 = 508,
  kRoute124SisBroRitaSam = 545,
  kRoute124SisBroRitaSamRematch = 546,
  kRoute124SisBroRitaSamRematch2 = 547,
  kRoute124SisBroRitaSamRematch3 = 548,

  // Route 125
  kRoute125SwimmerCody = 132,
  kRoute125SwimmerStan = 133,
  kRoute125SwimmerTanya = 145,
  kRoute125SwimmerSharon = 146,
  kRoute125SailorErnest = 194,
  kRoute125SailorErnestRematch = 453,
  kRoute125SailorErnestRematch2 = 454,
  kRoute125TeammatesKimIris = 631,

  // Route 126
  kRoute126SwimmerBarry = 134,
  kRoute126SwimmerDean = 135,
  kRoute126SwimmerNikki = 147,
  kRoute126SwimmerBrenda = 148,
  kRoute126TriathleteDenzel = 718,
  kRoute126AceTrainerLeopold = 809,
  kRoute126AceTrainerHarriet = 817,

  // Route 130
  kRoute130SwimmerRodney = 136,
  kRoute130SwimmerKatie = 149,
  kRoute130TriathleteKarsen = 719,

  // Route 131
  kRoute131SwimmerRichard = 137,
  kRoute131SwimmerHerman = 138,
  kRoute131SwimmerSusie = 150,
  kRoute131SwimmerKara = 151,
  kRoute131SisBroRellIan = 544,
  kRoute131SootopolitanWallace = 943,

  // Route 133
  kRoute133SwimmerFranklin = 140,
  kRoute133SwimmerSheryl = 152,
  kRoute133SwimmerDebra = 153,
  kRoute133SwimmerLinda = 154,
  kRoute133AceTrainerWarren = 503,
  kRoute133BirdKeeperBeck = 506,
  kRoute133BackpackerGrayson = 724,
  kRoute133FishermanRiver = 779,

  // Mossdeep City Gym
  kMossdeepCityGymPsychicPreston = 157,
  kMossdeepCityGymPsychicVirgil = 158,
  kMossdeepCityGymPsychicFritz = 159,
  kMossdeepCityGymHexManiacPatricia = 225,
  kMossdeepCityGymPsychicJoshua = 226,
  kMossdeepCityGymHexManiacKindra = 320,
  kMossdeepCityGymLeadersLizaTate = 552,

  // Route 128
  kRoute128TriathleteIsaiah = 165,
  kRoute128TriathleteIsaiahRematch = 484,
  kRoute128TriathleteIsaiahRematch2 = 485,
  kRoute128TriathleteIsaiahRematch3 = 486,
  kRoute128FishermanWayne = 539,
  kRoute128AceTrainerCornelius = 808,
  kRoute128TuberDelmar = 827,
  kRoute128TuberMarlene = 828,

  // Route 129
  kRoute129TriathleteChase = 167,
  kRoute129SwimmerReed = 541,
  kRoute129SwimmerTisha = 542,
  kRoute129FishermanSheaffer = 777,
  kRoute129FishermanFisk = 778,
  kRoute129AceTrainerHonor = 818,

  // Team Aqua Hideout Room 1 F 3
  kTeamAquaHideoutRoom1F3TeamAquaGrunt = 181,
  kTeamAquaHideoutRoom1F3TeamAquaGrunt2 = 207,
  kTeamAquaHideoutRoom1F3TeamAquaGrunt3 = 334,
  kTeamAquaHideoutRoom1F3TeamAquaGrunt4 = 335,
  kTeamAquaHideoutRoom1F3TeamAquaGrunt5 = 861,
  kTeamAquaHideoutRoom1F3TeamAquaGrunt6 = 948,

  // Petalburg Poke Center
  kPetalburgPokeCenterTeamAquaGrunt = 182,
  kPetalburgPokeCenterTeamAquaGrunt2 = 234,
  kPetalburgPokeCenterTeamAquaGrunts = 672,
  kPetalburgPokeCenterAquaAdminMatt = 685,

  // Slateport City Room 6
  kSlateportCityRoom6TeamAquaGrunt = 184,
  kSlateportCityRoom6TeamMagmaGrunt = 241,
  kSlateportCityRoom6TeamAquaGrunt2 = 328,
  kSlateportCityRoom6TeamMagmaGrunt2 = 329,

  // Seafloor Cavern Room 1 F 3
  kSeafloorCavernRoom1F3TeamAquaGrunt = 185,
  kSeafloorCavernRoom1F3TeamAquaGrunt2 = 186,
  kSeafloorCavernRoom1F3TeamMagmaGrunt = 242,
  kSeafloorCavernRoom1F3TeamMagmaGrunt2 = 243,

  // Seafloor Cavern Room 1 F 7
  kSeafloorCavernRoom1F7TeamAquaGrunt = 187,
  kSeafloorCavernRoom1F7TeamMagmaGrunt = 244,

  // Mt Pyre Room 1
  kMtPyreRoom1PsychicWilliam = 189,
  kMtPyreRoom1PokeManiacMark = 191,
  kMtPyreRoom1HexManiacValerie = 330,
  kMtPyreRoom1HexManiacValerieRematch = 461,
  kMtPyreRoom1HexManiacValerieRematch2 = 462,
  kMtPyreRoom1HexManiacValerieRematch3 = 463,

  // Route 109 Room 1
  kRoute109Room1SailorDwayne = 208,
  kRoute109Room1TuberSimon = 209,
  kRoute109Room1BeautyJohanna = 515,
  kRoute109Room1StreetThugBlair = 789,
  kRoute109Room1DelinquentDestinee = 798,

  // Route 110 Room 1 F 3
  kRoute110Room1F3YoungsterEddie = 210,
  kRoute110Room1F3LassSally = 211,
  kRoute110Room1F3BattleGirlCora = 213,

  // Route 110 Room 1 F 5
  kRoute110Room1F5LassRobin = 212,
  kRoute110Room1F5SchoolkidTed = 215,
  kRoute110Room1F5AceDuoPikeShiel = 829,

  // Route 110 Room 1 F 4
  kRoute110Room1F4SchoolkidGeorgie = 217,
  kRoute110Room1F4BlackBeltYuji = 221,
  kRoute110Room1F4PokemonRangerSebastian = 222,
  kRoute110Room1F4PokemonRangerSophia = 223,

  // Route 123
  kRoute123PicnickerMartha = 219,
  kRoute123TwinsMiuYuki = 276,
  kRoute123AromaLadyViolet = 319,
  kRoute123PsychicCameron = 321,
  kRoute123AceTrainerJulie = 352,
  kRoute123PsychicCameronRematch = 445,
  kRoute123PsychicCameronRematch2 = 446,
  kRoute123PsychicCameronRematch3 = 447,
  kRoute123AceTrainerWendy = 580,
  kRoute123AceTrainerClyde = 581,
  kRoute123FishermanTimin = 774,
  kRoute123FishermanFinley = 775,
  kRoute123FishermanFisher = 776,
  kRoute123StreetThugHannibal = 792,
  kRoute123DelinquentKylie = 801,

  // Mt Chimney Room 1
  kMtChimneyRoom1TeamAquaGrunt = 233,
  kMtChimneyRoom1TeamMagmaGrunt = 252,

  // Team Magma Hideout Room 1 F 2
  kTeamMagmaHideoutRoom1F2TeamMagmaGrunt = 237,
  kTeamMagmaHideoutRoom1F2TeamMagmaGrunt2 = 248,
  kTeamMagmaHideoutRoom1F2TeamMagmaGrunt3 = 336,
  kTeamMagmaHideoutRoom1F2TeamMagmaGrunt4 = 859,

  // Team Magma Hideout Room 1 F 3
  kTeamMagmaHideoutRoom1F3TeamMagmaGrunt = 238,
  kTeamMagmaHideoutRoom1F3TeamMagmaGrunt2 = 239,
  kTeamMagmaHideoutRoom1F3TeamMagmaGrunt3 = 249,
  kTeamMagmaHideoutRoom1F3TeamMagmaGrunt4 = 250,
  kTeamMagmaHideoutRoom1F3TeamMagmaGrunt5 = 337,
  kTeamMagmaHideoutRoom1F3TeamMagmaGrunt6 = 949,

  // Team Magma Hideout Room 1 F 4
  kTeamMagmaHideoutRoom1F4TeamMagmaGrunt = 240,
  kTeamMagmaHideoutRoom1F4TeamMagmaGrunt2 = 253,
  kTeamMagmaHideoutRoom1F4TeamMagmaGrunts = 669,
  kTeamMagmaHideoutRoom1F4MagmaAdminCourtney = 696,

  // Route 119 Room 1
  kRoute119Room1TeamAquaGrunt = 256,
  kRoute119Room1TeamAquaGrunt2 = 257,
  kRoute119Room1TeamMagmaGrunt = 261,
  kRoute119Room1TeamMagmaGrunt2 = 262,

  // Route 119 Room 1 F 2
  kRoute119Room1F2TeamAquaGrunt = 258,
  kRoute119Room1F2TeamAquaGrunt2 = 259,
  kRoute119Room1F2TeamMagmaGrunt = 263,
  kRoute119Room1F2TeamMagmaGrunt2 = 264,

  // Jagged Pass Room 1 F 2
  kJaggedPassRoom1F2HikerEric = 279,
  kJaggedPassRoom1F2CamperEthan = 280,
  kJaggedPassRoom1F2PicnickerDiana = 281,
  kJaggedPassRoom1F2ExpertShelby = 365,
  kJaggedPassRoom1F2ExpertShelbyRematch = 457,
  kJaggedPassRoom1F2ExpertShelbyRematch2 = 458,
  kJaggedPassRoom1F2ExpertShelbyRematch3 = 459,
  kJaggedPassRoom1F2ExpertShelbyRematch4 = 460,
  kJaggedPassRoom1F2CamperEthanRematch = 469,
  kJaggedPassRoom1F2CamperEthanRematch2 = 470,
  kJaggedPassRoom1F2CamperEthanRematch3 = 471,
  kJaggedPassRoom1F2CamperEthanRematch4 = 472,
  kJaggedPassRoom1F2PicnickerDianaRematch = 473,
  kJaggedPassRoom1F2PicnickerDianaRematch2 = 474,
  kJaggedPassRoom1F2PicnickerDianaRematch3 = 475,
  kJaggedPassRoom1F2PicnickerDianaRematch4 = 476,
  kJaggedPassRoom1F2FairyTaleGirlNellie = 769,

  // Mt Pyre Room 1 F 6
  kMtPyreRoom1F6TeamAquaGrunt = 283,
  kMtPyreRoom1F6TeamAquaGrunt2 = 284,
  kMtPyreRoom1F6TeamAquaGrunt3 = 285,
  kMtPyreRoom1F6TeamMagmaGrunt = 286,
  kMtPyreRoom1F6TeamMagmaGrunt2 = 287,
  kMtPyreRoom1F6TeamMagmaGrunt3 = 288,

  // Rusturf Tunnel Room 1
  kRusturfTunnelRoom1HikerMike = 307,

  // Route 111 B
  kRoute111BAceTrainerWilton = 310,
  kRoute111BAceTrainerBrooke = 311,
  kRoute111BAceTrainerWiltonRematch = 389,
  kRoute111BAceTrainerWiltonRematch2 = 390,
  kRoute111BAceTrainerWiltonRematch3 = 391,
  kRoute111BAceTrainerWiltonRematch4 = 392,
  kRoute111BAceTrainerBrookeRematch = 393,
  kRoute111BAceTrainerBrookeRematch2 = 394,
  kRoute111BAceTrainerBrookeRematch3 = 395,
  kRoute111BAceTrainerBrookeRematch4 = 396,
  kRoute111BBackpackerDeon = 722,
  kRoute111BFairyTaleGirlCece = 766,

  // Route 111 A
  kRoute111ABlackBeltDaisuke = 312,
  kRoute111ACamperDrew = 573,
  kRoute111APicnickerHeidi = 574,
  kRoute111ACamperCliff = 575,
  kRoute111APicnickerBecky = 576,
  kRoute111ARuinManiacDusty = 577,
  kRoute111ARuinManiacDustyRematch = 602,
  kRoute111ARuinManiacDustyRematch2 = 603,
  kRoute111ARuinManiacDustyRematch3 = 604,
  kRoute111ARuinManiacDustyRematch4 = 605,

  // Route 121
  kRoute121HexManiacTammy = 326,
  kRoute121GentlemanWalter = 327,
  kRoute121GentlemanWalterRematch = 444,
  kRoute121TeammatesKateJoy = 584,
  kRoute121BeautyJessica = 593,
  kRoute121GentlemanWalterRematch2 = 610,
  kRoute121GentlemanWalterRematch3 = 611,
  kRoute121BeautyJessicaRematch = 627,
  kRoute121BeautyJessicaRematch2 = 628,
  kRoute121BeautyJessicaRematch3 = 629,
  kRoute121PokeFanVanessa = 645,

  // Mt Pyre Room 1 F 3
  kMtPyreRoom1F3HexManiacTasha = 331,
  kMtPyreRoom1F3BackpackerDarnell = 723,
  kMtPyreRoom1F3MysteriousSistersElleAya = 781,

  // Mt Pyre Room 1 F 2
  kMtPyreRoom1F2YoungCoupleDezLuke = 332,
  kMtPyreRoom1F2BlackBeltAtsushi = 333,
  kMtPyreRoom1F2FairyTaleGirlMomo = 768,
  kMtPyreRoom1F2FairyTaleGirlMomoRematch = 770,
  kMtPyreRoom1F2FairyTaleGirlMomoRematch2 = 771,
  kMtPyreRoom1F2FairyTaleGirlMomoRematch3 = 772,

  // Sootopolis City Gym
  kSootopolisCityGymBeautyConnie = 338,
  kSootopolisCityGymBeautyBridget = 339,
  kSootopolisCityGymBeautyTiffany = 340,
  kSootopolisCityGymLassAndrea = 341,
  kSootopolisCityGymLassCrissy = 342,
  kSootopolisCityGymLeaderWallace = 572,
  kSootopolisCityGymBeautyOlivia = 594,
  kSootopolisCityGymLadyBrianna = 646,
  kSootopolisCityGymPokeFanMarissa = 647,

  // Victory Road Room 1 F 2
  kVictoryRoadRoom1F2AceTrainerEdgar = 343,
  kVictoryRoadRoom1F2AceTrainerAlbert = 344,
  kVictoryRoadRoom1F2AceTrainerHope = 348,
  kVictoryRoadRoom1F2BrainsBrawnAdenFinn = 732,
  kVictoryRoadRoom1F2StreetThugRegan = 793,

  // Victory Road Room 1 F 3
  kVictoryRoadRoom1F3AceTrainerVito = 346,
  kVictoryRoadRoom1F3DragonTamerEgon = 764,
  kVictoryRoadRoom1F3ExpertTheodore = 765,
  kVictoryRoadRoom1F3AceDuoJudeRory = 830,
  kVictoryRoadRoom1F3AceDuoJudeRoryRematch = 831,
  kVictoryRoadRoom1F3ExpertBryn = 835,

  // Seafloor Cavern Room 1 F 10
  kSeafloorCavernRoom1F10TeamAquaGrunt = 353,
  kSeafloorCavernRoom1F10TeamMagmaGrunt = 862,

  // SS Tidal Pokemon Center 3
  kSSTidalPokemonCenter_3GentlemanTucker = 354,
  kSSTidalPokemonCenter_3GentlemanThomas = 355,
  kSSTidalPokemonCenter_3YoungCoupleLeaJed = 356,
  kSSTidalPokemonCenter_3PokeFanColton = 558,
  kSSTidalPokemonCenter_3LadyAnette = 648,
  kSSTidalPokemonCenter_3RichBoyGarret = 649,

  // SS Tidal Pokemon Center 2
  kSSTidalPokemonCenter_2SailorPhillip = 357,
  kSSTidalPokemonCenter_2SailorLeonard = 358,

  // Sea Mauville Room 1
  kSeaMauvilleRoom1TuberCharlie = 362,
  kSeaMauvilleRoom1SailorDuncan = 363,

  // Sea Mauville Room 1 F 3
  kSeaMauvilleRoom1F3YoungCoupleLoisHal = 364,
  kSeaMauvilleRoom1F3YoungCoupleLoisHalRematch = 465,
  kSeaMauvilleRoom1F3YoungCoupleLoisHalRematch2 = 466,
  kSeaMauvilleRoom1F3YoungCoupleLoisHalRematch3 = 467,
  kSeaMauvilleRoom1F3YoungCoupleLoisHalRematch4 = 468,
  kSeaMauvilleRoom1F3MysteriousSistersScallIon = 780,
  kSeaMauvilleRoom1F3MysteriousSistersScallIonRematch = 782,
  kSeaMauvilleRoom1F3MysteriousSistersScallIonRematch2 = 783,
  kSeaMauvilleRoom1F3MysteriousSistersScallIonRematch3 = 784,
  kSeaMauvilleRoom1F3MysteriousSistersScallIonRematch4 = 785,

  // Route 127
  kRoute127FishermanJonah = 533,
  kRoute127FishermanHenry = 534,
  kRoute127FishermanRoger = 535,
  kRoute127BlackBeltKoji = 538,
  kRoute127BirdKeeperByron = 540,
  kRoute127TriathleteJaylon = 717,
  kRoute127AceTrainerHisato = 807,
  kRoute127AceTrainerClaudia = 816,

  // Pokemon League Room 1
  kPokemonLeagueRoom1EliteFourSidney = 553,
  kPokemonLeagueRoom1EliteFourSidneyRematch = 909,

  // Pokemon League Room 1 F 2
  kPokemonLeagueRoom1F2EliteFourPhoebe = 554,
  kPokemonLeagueRoom1F2EliteFourPhoebeRematch = 910,

  // Pokemon League Room 1 F 3
  kPokemonLeagueRoom1F3EliteFourGlacia = 555,
  kPokemonLeagueRoom1F3EliteFourGlaciaRematch = 911,

  // Pokemon League Room 1 F 4
  kPokemonLeagueRoom1F4EliteFourDrake = 556,
  kPokemonLeagueRoom1F4EliteFourDrakeRematch = 912,

  // Pokemon League Room 1 F 5
  kPokemonLeagueRoom1F5ChampionSteven = 557,
  kPokemonLeagueRoom1F5ChampionStevenRematch = 913,

  // Petalburg Gym Final Room
  kPetalburgGymFinalRoomLeaderNorman = 570,

  // Victory Road Room 1 F 5
  kVictoryRoadRoom1F5PokemonTrainerWally = 583,

  // Route 120 B
  kRoute120BRuinManiacChip = 592,
  kRoute120BNinjaBoyKeigo = 617,
  kRoute120BStreetThugGomez = 791,
  kRoute120BStreetThugGomezRematch = 794,
  kRoute120BStreetThugGomezRematch2 = 795,
  kRoute120BStreetThugGomezRematch3 = 796,
  kRoute120BDelinquentSharlene = 800,
  kRoute120BDelinquentSharleneRematch = 802,
  kRoute120BDelinquentSharleneRematch2 = 803,
  kRoute120BDelinquentSharleneRematch3 = 804,

  // Mauville City Room 3
  kMauvilleCityRoom3RotationGirlCircie = 682,

  // Meteor Falls Room 1 F 3
  kMeteorFallsRoom1F3BattleGirlTess = 729,
  kMeteorFallsRoom1F3DragonTamerDray = 763,

  // Route 124 2
  kRoute124_2ScubaDiverKylan = 737,
  kRoute124_2ScubaDiverDmitry = 738,
  kRoute124_2ScubaDiverKylanRematch = 746,
  kRoute124_2ScubaDiverKylanRematch2 = 747,
  kRoute124_2FreeDiverArzu = 750,
  kRoute124_2FreeDiverRischel = 751,
  kRoute124_2FreeDiverArzuRematch = 759,
  kRoute124_2FreeDiverArzuRematch2 = 760,

  // Route 107 2
  kRoute107_2ScubaDiverKeaton = 739,
  kRoute107_2FreeDiverHollie = 752,

  // Route 126 2
  kRoute126_2ScubaDiverYutaka = 740,
  kRoute126_2ScubaDiverTristan = 741,
  kRoute126_2FreeDiverJillian = 753,

  // Route 130 2
  kRoute130_2ScubaDiverSilas = 742,
  kRoute130_2FreeDiverCordura = 755,

  // Route 129 2
  kRoute129_2ScubaDiverJason = 743,
  kRoute129_2ScubaDiverColten = 744,
  kRoute129_2FreeDiverCoral = 756,

  // Route 127 2
  kRoute127_2ScubaDiverJavier = 745,
  kRoute127_2FreeDiverKailyn = 757,
  kRoute127_2FreeDiverAileen = 758,

  // Route 128 2
  kRoute128_2FreeDiverMayu = 754,

  // Granite Cave Room 1 F 3
  kGraniteCaveRoom1F3RuinManiacOmari = 787,
  kGraniteCaveRoom1F3HikerDavian = 788,

  // Route 112 A
  kRoute112AStreetThugJaylin = 790,

  // Seafloor Cavern Room 1 F 9
  kSeafloorCavernRoom1F9TeamMagmaGrunt = 858,
  kSeafloorCavernRoom1F9TeamAquaGrunt = 860,

  // Granite Cave Room 1 F 4
  kGraniteCaveRoom1F4PokemonTrainerZinnia = 898,

  // Battle Resort Room 10
  kBattleResortRoom10PokemonTrainerWally = 944,
  kBattleResortRoom10PokemonTrainerWallyRematch = 946,

  // No known map
  kTrainer51 = 51,
  kTrainer52 = 52,
  kTrainer61 = 61,
  kTrainer62 = 62,
  kTrainer70 = 70,
  kTrainer71 = 71,
  kTrainer72 = 72,
  kTrainer73 = 73,
  kTrainer75 = 75,
  kTrainer82 = 82,
  kTrainer84 = 84,
  kTrainer88 = 88,
  kTrainer93 = 93,
  kTrainer101 = 101,
  kTrainer116 = 116,
  kTrainer117 = 117,
  kTrainer121 = 121,
  kTrainer122 = 122,
  kTrainer127 = 127,
  kTrainer128 = 128,
  kTrainer142 = 142,
  kTrainer155 = 155,
  kTrainer160 = 160,
  kTrainer161 = 161,
  kTrainer162 = 162,
  kTrainer164 = 164,
  kTrainer166 = 166,
  kTrainer168 = 168,
  kTrainer169 = 169,
  kTrainer170 = 170,
  kTrainer171 = 171,
  kTrainer172 = 172,
  kTrainer173 = 173,
  kTrainer174 = 174,
  kTrainer175 = 175,
  kTrainer176 = 176,
  kTrainer177 = 177,
  kTrainer178 = 178,
  kTrainer183 = 183,
  kTrainer188 = 188,
  kTrainer190 = 190,
  kTrainer192 = 192,
  kTrainer214 = 214,
  kTrainer216 = 216,
  kTrainer218 = 218,
  kTrainer220 = 220,
  kTrainer224 = 224,
  kTrainer227 = 227,
  kTrainer229 = 229,
  kTrainer230 = 230,
  kTrainer231 = 231,
  kTrainer232 = 232,
  kTrainer235 = 235,
  kTrainer236 = 236,
  kTrainer245 = 245,
  kTrainer246 = 246,
  kTrainer247 = 247,
  kTrainer251 = 251,
  kTrainer254 = 254,
  kTrainer255 = 255,
  kTrainer260 = 260,
  kTrainer265 = 265,
  kTrainer266 = 266,
  kTrainer267 = 267,
  kTrainer268 = 268,
  kTrainer269 = 269,
  kTrainer270 = 270,
  kTrainer271 = 271,
  kTrainer277 = 277,
  kTrainer278 = 278,
  kTrainer282 = 282,
  kTrainer289 = 289,
  kTrainer290 = 290,
  kTrainer291 = 291,
  kTrainer292 = 292,
  kTrainer293 = 293,
  kTrainer294 = 294,
  kTrainer295 = 295,
  kTrainer296 = 296,
  kTrainer297 = 297,
  kTrainer298 = 298,
  kTrainer299 = 299,
  kTrainer300 = 300,
  kTrainer303 = 303,
  kTrainer304 = 304,
  kTrainer313 = 313,
  kTrainer322 = 322,
  kTrainer345 = 345,
  kTrainer347 = 347,
  kTrainer349 = 349,
  kTrainer350 = 350,
  kTrainer351 = 351,
  kTrainer381 = 381,
  kTrainer382 = 382,
  kTrainer383 = 383,
  kTrainer384 = 384,
  kTrainer440 = 440,
  kTrainer448 = 448,
  kTrainer449 = 449,
  kTrainer450 = 450,
  kTrainer451 = 451,
  kTrainer452 = 452,
  kTrainer455 = 455,
  kTrainer456 = 456,
  kTrainer464 = 464,
  kTrainer482 = 482,
  kTrainer483 = 483,
  kTrainer487 = 487,
  kTrainer488 = 488,
  kTrainer489 = 489,
  kTrainer490 = 490,
  kTrainer491 = 491,
  kTrainer493 = 493,
  kTrainer498 = 498,
  kTrainer499 = 499,
  kTrainer500 = 500,
  kTrainer501 = 501,
  kTrainer509 = 509,
  kTrainer510 = 510,
  kTrainer518 = 518,
  kTrainer527 = 527,
  kTrainer528 = 528,
  kTrainer529 = 529,
  kTrainer530 = 530,
  kTrainer531 = 531,
  kTrainer532 = 532,
  kTrainer536 = 536,
  kTrainer537 = 537,
  kTrainer543 = 543,
  kTrainer549 = 549,
  kTrainer566 = 566,
  kTrainer582 = 582,
  kTrainer586 = 586,
  kTrainer587 = 587,
  kTrainer588 = 588,
  kTrainer589 = 589,
  kTrainer590 = 590,
  kTrainer612 = 612,
  kTrainer630 = 630,
  kTrainer636 = 636,
  kTrainer637 = 637,
  kTrainer638 = 638,
  kTrainer665 = 665,
  kTrainer666 = 666,
  kTrainer668 = 668,
  kTrainer670 = 670,
  kTrainer671 = 671,
  kTrainer673 = 673,
  kTrainer674 = 674,
  kTrainer675 = 675,
  kTrainer676 = 676,
  kTrainer677 = 677,
  kTrainer678 = 678,
  kTrainer679 = 679,
  kTrainer680 = 680,
  kTrainer681 = 681,
  kTrainer683 = 683,
  kTrainer684 = 684,
  kTrainer686 = 686,
  kTrainer687 = 687,
  kTrainer688 = 688,
  kTrainer689 = 689,
  kTrainer690 = 690,
  kTrainer691 = 691,
  kTrainer692 = 692,
  kTrainer693 = 693,
  kTrainer694 = 694,
  kTrainer695 = 695,
  kTrainer697 = 697,
  kTrainer698 = 698,
  kTrainer699 = 699,
  kTrainer700 = 700,
  kTrainer701 = 701,
  kTrainer702 = 702,
  kTrainer703 = 703,
  kTrainer704 = 704,
  kTrainer705 = 705,
  kTrainer706 = 706,
  kTrainer707 = 707,
  kTrainer708 = 708,
  kTrainer709 = 709,
  kTrainer710 = 710,
  kTrainer711 = 711,
  kTrainer712 = 712,
  kTrainer713 = 713,
  kTrainer748 = 748,
  kTrainer749 = 749,
  kTrainer761 = 761,
  kTrainer762 = 762,
  kTrainer773 = 773,
  kTrainer797 = 797,
  kTrainer805 = 805,
  kTrainer825 = 825,
  kTrainer826 = 826,
  kTrainer832 = 832,
  kTrainer833 = 833,
  kTrainer834 = 834,
  kTrainer836 = 836,
  kTrainer837 = 837,
  kTrainer838 = 838,
  kTrainer839 = 839,
  kTrainer840 = 840,
  kTrainer841 = 841,
  kTrainer842 = 842,
  kTrainer843 = 843,
  kTrainer844 = 844,
  kTrainer845 = 845,
  kTrainer846 = 846,
  kTrainer847 = 847,
  kTrainer848 = 848,
  kTrainer849 = 849,
  kTrainer850 = 850,
  kTrainer851 = 851,
  kTrainer852 = 852,
  kTrainer853 = 853,
  kTrainer854 = 854,
  kTrainer855 = 855,
  kTrainer856 = 856,
  kTrainer857 = 857,
  kTrainer863 = 863,
  kTrainer864 = 864,
  kTrainer865 = 865,
  kTrainer866 = 866,
  kTrainer867 = 867,
  kTrainer868 = 868,
  kTrainer869 = 869,
  kTrainer870 = 870,
  kTrainer871 = 871,
  kTrainer872 = 872,
  kTrainer873 = 873,
  kTrainer874 = 874,
  kTrainer875 = 875,
  kTrainer876 = 876,
  kTrainer877 = 877,
  kTrainer878 = 878,
  kTrainer879 = 879,
  kTrainer880 = 880,
  kTrainer881 = 881,
  kTrainer882 = 882,
  kTrainer883 = 883,
  kTrainer884 = 884,
  kTrainer885 = 885,
  kTrainer886 = 886,
  kTrainer887 = 887,
  kTrainer888 = 888,
  kTrainer889 = 889,
  kTrainer890 = 890,
  kTrainer891 = 891,
  kTrainer892 = 892,
  kTrainer893 = 893,
  kTrainer894 = 894,
  kTrainer895 = 895,
  kTrainer896 = 896,
  kTrainer897 = 897,
  kTrainer899 = 899,
  kTrainer900 = 900,
  kTrainer901 = 901,
  kTrainer902 = 902,
  kTrainer903 = 903,
  kTrainer904 = 904,
  kTrainer905 = 905,
  kTrainer906 = 906,
  kTrainer907 = 907,
  kTrainer908 = 908,
  kTrainer918 = 918,
  kTrainer919 = 919,
  kTrainer920 = 920,
  kTrainer921 = 921,
  kTrainer922 = 922,
  kTrainer923 = 923,
  kTrainer924 = 924,
  kTrainer925 = 925,
  kTrainer926 = 926,
  kTrainer927 = 927,
  kTrainer928 = 928,
  kTrainer929 = 929,
  kTrainer930 = 930,
  kTrainer931 = 931,
  kTrainer932 = 932,
  kTrainer933 = 933,
  kTrainer934 = 934,
  kTrainer935 = 935,
  kTrainer936 = 936,
  kTrainer937 = 937,
  kTrainer938 = 938,
  kTrainer939 = 939,
  kTrainer940 = 940,
  kTrainer941 = 941,
  kTrainer942 = 942,
  kTrainer945 = 945,
  kTrainer947 = 947,
};
} // namespace battle

using battle::TrainerId;
