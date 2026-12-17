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
 * @file archive.cc
 * @brief Lets a product change the files that the game reads from its archives.
 *
 * The declarations are in core/patch/files/archive.h.
 */

#include "core/patch/files/archive.h"
#include <cstdlib>
#include <cstring>
#include "battle/patch/choreography/move_choreography.h"
#include "battle/patch/trainer/trainer_class.h"
#include "battle/patch/trainer/trainer_model_extension.h"
#include "battle/patch/choreography/effect_style.h"
#include "battle/patch/extension/item_extension.h"
#include "renderer/patch/type_icon.h"
#include "core/hook.h"
#include "core/debug/problems.h"
#include "pokemon/patch/egg_design.h"
#include "core/utils.h"
#include "system/native/file.h"
#include "system/address.h"

namespace core {

namespace {
core::Hook<bool(void*, ArchiveInput*)> read_file_async_hook;
core::Hook<bool(u32*, void*, u32, void*, u32, u32, u32)> read_file_async2_hook;
core::Hook<void*(u32*, u32, void*, void*, s32, u32*)> load_compressed_hook;
core::Hook<u32(u32*, u32)> get_file_size_hook;
core::Hook<u32(u32*, u32, void*)> load_data2_hook;
core::Hook<u32(u32*, u32)> get_file_size2_hook;
core::Hook<void(u32*, u32, u32*)> get_info_hook;
core::Hook<void(u32*, u32, u32, void*, u32*)> read_hook;
core::Hook<void(u32*, u32, u32)> seek_hook;
core::Hook<u32(u32*, u32, void*)> read_next_hook;
core::Hook<bool(void*, void*, const c16*, u32, u32, u32, void*, u32, void*, void*)>
    file_async_read_hook;
} // namespace

static bool FileStartAsyncReadHook(void* file, void* heap, const c16* filename,
                                   u32 offset, u32 size, u32 size_again,
                                   void* buffer, u32 priority, void* callback,
                                   void* work);

namespace {
} // namespace

// The entry of the hook of kArchiveGetInfo: it adds the object of the caller
// (the register r4) to the arguments. The place of the call stays in lr.
extern "C" __attribute__((used, noinline)) void SangoArchiveGetInfo(
    u32* archive, u32 file_id, u32* info, uptr caller_object) {
  Archive::GetInfoOfCaller(
      archive, file_id, info, caller_object,
      static_cast<const u32*>(__builtin_return_address(0)));
}

__attribute__((naked)) static void GetInfoEntry(u32*, u32, u32*) {
  asm volatile("mov r3, r4\n"
               "b SangoArchiveGetInfo\n");
}

void Archive::Initialize() {
  read_file_async_hook.Install(sys::address::kArchiveReadFileAsync,
                               ReadFileAsync);
  read_file_async2_hook.Install(sys::address::kArchiveReadFileAsync2,
                                ReadFileAsync2);
  load_compressed_hook.Install(sys::address::kArchiveLoadCompressedFile,
                               LoadCompressedHook);
  get_file_size_hook.Install(sys::address::kArchiveGetFileSize,
                             GetFileSizeHook);
  load_data2_hook.Install(sys::address::kArchiveLoadData2, LoadDataHook2);
  if (sys::address::kArchiveGetFileSize2) {
    get_file_size2_hook.Install(sys::address::kArchiveGetFileSize2,
                                GetFileSizeHook2);
  }
  file_async_read_hook.Install(sys::address::kFileStartAsyncRead,
                               FileStartAsyncReadHook);
  if (sys::address::kArchiveGetInfo) {
    get_info_hook.Install(sys::address::kArchiveGetInfo, GetInfoEntry);
    read_hook.Install(sys::address::kArchiveRead, ReadHook);
  }
  if (sys::address::kArchiveSeek && sys::address::kArchiveReadNext) {
    seek_hook.Install(sys::address::kArchiveSeek, SeekHook);
    read_next_hook.Install(sys::address::kArchiveReadNext, ReadNextHook);
  }
}

static bool OpenSd(sys::File* file, const c16* path) {
  static bool mounted = false;
  file->Open(path, sys::File::kRead);
  if (file->IsOpen()) return true;
  if (!mounted) {
    mounted = true;
    sys::File::MountSdmc();
    file->Open(path, sys::File::kRead);
  }
  return file->IsOpen();
}

struct OverrideEntry {
  u32 file_id;
  u32 size;
};

// The files of an archive that the SD card replaces. The index file has the
// number of files, then (file id, size) for each file, sorted by file id.
//
// With `whole_file` false, a file of the SD card has its size (4 bytes), then
// the data of the file without compression. With `whole_file` true, a file of
// the SD card has the same bytes as the file of the archive (compressed), and
// the game reads it as it reads the archive.
struct OverrideSet {
  ArchiveId archive;
  const c16* index_path;
  const c16* file_format; ///< The path of a file, with one `%d`.
  u32 token; ///< The bit that marks a read of this set in an offset.
  bool whole_file;
  OverrideEntry* entries;
  u32 capacity;
  u32 count;
  bool loaded;
  /// The places of `entries` that the plugin took from the heap. A set that is
  /// read from an index file starts with no list: the list takes the room that
  /// the file needs, once, and only when the file exists.
  u32 allocated;
};

// The offsets of the real archives are less than 0x40000000. A fake offset has
// the token in its four high bits and the file id in the other bits.
static constexpr u32 kPokemonToken = 0x80000000;
static constexpr u32 kOverworldToken = 0x40000000;
static constexpr u32 kLandToken = 0xC0000000;
static constexpr u32 kAreaToken = 0xD0000000;
static constexpr u32 kMatrixToken = 0xE0000000;
static constexpr u32 kZoneToken = 0x50000000;
static constexpr u32 kItemIconToken = 0xF0000000;
static constexpr u32 kItemDataToken = 0xB0000000;
static constexpr u32 kTrainerModelToken = 0xA0000000;
static constexpr u32 kTrainerSequenceToken = 0x90000000;
static constexpr u32 kTrainerLayoutToken = 0x70000000;
static constexpr u32 kBackgroundToken = 0x60000000;
// The fake offset of the Pokédex data file of Sango Studio. It is not a token
// of the four high bits: the offsets of the model archive (1 GB) take all the
// values below 0x40000000. A read is the one of the studio only when its
// archive is the Pokédex data (see ReadHook).
static constexpr u32 kStudioToken = 0x3F000000;
static constexpr u32 kStudioMask = 0xFF000000;
// The fake offset of the icons of the species that Sango Studio writes in
// sdmc:/sango-studio/species/icon. Like the token of the studio, it is not a
// token of the four high bits: it is valid only in the archive of the icons
// (a/0/9/1), which is small.
static constexpr u32 kIconToken = 0x3E000000;
// The same for the other small archives that Sango Studio replaces file by
// file: the level-up moves, the egg moves, the evolutions, the experience
// tables (leveling_rate) and the texts of the eight languages (game_text). The
// files of the SD card have the bytes of the files of the archive (these
// archives are not compressed).
static constexpr u32 kLevelUpToken = 0x3D000000;
static constexpr u32 kEggMoveToken = 0x3C000000;
static constexpr u32 kEvolutionToken = 0x3B000000;
static constexpr u32 kGrowthToken = 0x3A000000;
// The data, the teams and the classes of the trainers that Sango Studio
// writes (the archives 36, 38 and 37).
static constexpr u32 kTrainerDataToken = 0x30000000;
static constexpr u32 kTrainerClassToken = 0x2F000000;
static constexpr u32 kTrainerTeamToken = 0x2E000000;
// The pictures of the trainers that Sango Studio writes (the archive 160).
static constexpr u32 kTrainerPictureToken = 0x2D000000;
// The battle models of the trainers that Sango Studio writes (the archive
// 133): the files replace the models of the game by their number.
static constexpr u32 kStudioTrainerModelToken = 0x2C000000;
// The choreographies of the moves that Sango Studio writes (the archive 34): the
// files replace the choreographies of the game by their number.
static constexpr u32 kStudioChoreographyToken = 0x2B000000;
// The particle effects that Sango Studio writes (the archive 31): the files
// replace the effects of the game by their number.
static constexpr u32 kStudioEffectToken = 0x2A000000;
// The scripts that Sango Studio writes: the field scripts (the archive 29), the
// AI of the trainers (7) and the scripts of Pokémon-Amie (89). The files
// replace the files of the game by their number.
static constexpr u32 kStudioFieldScriptToken = 0x29000000;
static constexpr u32 kStudioBattleAiToken = 0x28000000;
static constexpr u32 kStudioAmieScriptToken = 0x27000000;
// The screen of the DexNav that Sango Studio writes (the archive 248, one file):
// the pictures and the layout of the bottom screen.
static constexpr u32 kStudioDexNavToken = 0x26000000;
static constexpr u32 kTextTokenFirst = 0x32000000;  // + 0x01000000 * language
// The cries: the sequences and the wave archives of the Pokémon (the archive
// 100), not compressed.
static constexpr u32 kVoiceToken = 0x31000000;
// The fonts that Sango Studio replaces (the archive 167), not compressed.
static constexpr u32 kFontToken = 0x25000000;
// The item icons that Sango Studio replaces (the archive 92), compressed as in
// the archive.
static constexpr u32 kStudioItemIconToken = 0x24000000;
// The layouts (the menus) that Sango Studio replaces: every archive that has
// layouts uses this token. The set of the archive is found by the archive, so
// the token can be the same for all of them. The files have the bytes of the
// files of the archive (compressed). A real offset of these archives is far
// smaller than this token (the biggest one is 42 MB).
static constexpr u32 kLayoutToken = 0x23000000;
// The files of the battle backgrounds that Sango Studio replaces (the archive
// 136), compressed as in the archive.
static constexpr u32 kStudioBackgroundToken = 0x22000000;
// The packs of the weather of the world that Sango Studio replaces (the archive
// 60, eight files), compressed as in the archive.
static constexpr u32 kStudioWeatherToken = 0x19000000;
// The camera animations of the battles that Sango Studio changes (the archive
// 3), not compressed.
static constexpr u32 kStudioCameraToken = 0x20000000;
// The data of Pokémon-Amie that Sango Studio changes: the decorations and the
// backgrounds (the archive 222, two files) and the Poké Puffs (the archive 223,
// one file), not compressed.
static constexpr u32 kStudioAmieGoodsToken = 0x18000000;
static constexpr u32 kStudioAmieCakeToken = 0x17000000;
// The pictures of the Poké Puffs (the archive 146, 26 files), compressed as in
// the archive.
static constexpr u32 kStudioAmiePuffToken = 0x16000000;
// The pictures of the Pokémon-Amie backgrounds (the archive 145, 241 files),
// compressed as in the archive.
static constexpr u32 kStudioAmieBackgroundToken = 0x15000000;
// The Battle Maison that Sango Studio changes: the Pokémon sets of the Normal
// Maison (182), of the Super Maison (184) and of the Inverse Battles (186), and
// the Trainers of the Normal Maison (183) and of the Super Maison (185). The
// files have the bytes of the files of the archives, not compressed.
static constexpr u32 kMaisonSetToken = 0x32000000;
static constexpr u32 kMaisonTrainerToken = 0x33000000;
static constexpr u32 kSuperMaisonSetToken = 0x34000000;
static constexpr u32 kSuperMaisonTrainerToken = 0x35000000;
static constexpr u32 kInverseSetToken = 0x36000000;
static constexpr u32 kMaxMaisonFiles = 1024;
// The Training Battles that Sango Studio changes: ten archives of records
// (stages, bosses, minions, their moves and AI, missiles, fire patterns,
// bullets and the prize tables). The files have the bytes of the files of the archives, not
// compressed, and the same size.
static constexpr u32 kTrainingBattleStageToken = 0x41000000;
static constexpr u32 kTrainingBattleBossToken = 0x42000000;
static constexpr u32 kTrainingBattleMinionToken = 0x43000000;
static constexpr u32 kTrainingBattleBossMoveToken = 0x44000000;
static constexpr u32 kTrainingBattleMinionMoveToken = 0x45000000;
static constexpr u32 kTrainingBattleBossAiToken = 0x46000000;
static constexpr u32 kTrainingBattleMinionAiToken = 0x47000000;
static constexpr u32 kTrainingBattleMissileToken = 0x48000000;
static constexpr u32 kTrainingBattleFireToken = 0x49000000;
static constexpr u32 kTrainingBattleBulletToken = 0x4A000000;
static constexpr u32 kTrainingBattleGoodsPrizeToken = 0x4B000000;
static constexpr u32 kTrainingBattleItemPrizeToken = 0x4C000000;
static constexpr u32 kMaxTrainingBattleFiles = 1024;
// The Contests that Sango Studio changes: the files of the archive 242 (the
// moves, the appeals, the contestants and the gifts of the fans), not
// compressed, and the same size.
static constexpr u32 kContestToken = 0x4D000000;
static constexpr u32 kMaxContestFiles = 16;
// The fake offset of the mega evolution tables that Sango Studio writes
// (the archive 193), not compressed.
static constexpr u32 kMegaEvolutionToken = 0x21000000;
// The PSS icons that Sango Studio replaces (the archive 108), the models of
// the player in the Soar sequence (the archive 254) and the pack of the
// introduction (the archive 269, with the portraits of the choice of the
// character). The files have the bytes of the files of the archives.
static constexpr u32 kPlayerIconToken = 0x1F000000;
static constexpr u32 kSoaringModelToken = 0x1E000000;
// The sky map with its islands, ship and birds (the archive 251) and the
// effects of the flight (the archive 253) that Sango Studio replaces. The files
// have the bytes of the files of the archives (compressed).
static constexpr u32 kSoaringFieldToken = 0x4E000000;
static constexpr u32 kSoaringEffectToken = 0x4F000000;
// The special motions of the characters of the overworld (the archive 169): the
// motions that a scene gives to its characters (ladders, gym puzzles, laughs).
// The files have the bytes of the files of the archive (compressed). A small
// token: this archive is small, and the token is valid only in it.
static constexpr u32 kSpecialMotionToken = 0x37000000;
// The bird of the move Fly with its animations (the archive 291): one file,
// with the bytes of the file of the archive (compressed). A small token too.
static constexpr u32 kFlyBirdToken = 0x38000000;
static constexpr u32 kIntroToken = 0x1D000000;
// The title screen that Sango Studio changes: the models of the scene (the
// archive 152, compressed as in the archive) and the two sequences that play
// it (the archive 162, not compressed).
static constexpr u32 kTitleDataToken = 0x1C000000;
static constexpr u32 kTitleSequenceToken = 0x1B000000;
// The sequences of the game that Sango Studio changes: all the files of the
// archive 162 (the opening, the truck, the evolution, the hatching, the trades...).
// The title screen is two of them.
static constexpr u32 kMaxCutsceneSequences = 96;
// The pictures of the Pokémon that the Pokédex shows (the archive 263), that
// Sango Studio writes in sdmc:/sango-studio/species/picture. Like the icons,
// the files have the bytes of the files of the archive (compressed).
static constexpr u32 kPictureToken = 0x1A000000;
static constexpr u32 kMaxPictures = 2048;
// True for the fake offset of a small archive: the token has no bit in the
// four high bits alone (a real offset of these archives is far smaller).
static constexpr bool IsSmallToken(u32 token) {
  return token != 0 && token < 0x40000000;
}
static constexpr u32 kTokenMask = 0xF0000000;
static constexpr u32 kFileIdMask = ~kTokenMask;
static OverrideEntry trainer_sequence_entries[64];
static OverrideEntry trainer_layout_entries[8];
static OverrideEntry background_entries[128];
// The icons of the new items: RegisterItemIcon() fills this list.
static constexpr u32 kMaxItemIcons = 128;
static OverrideEntry item_icon_entries[kMaxItemIcons];
static c16 item_icon_paths[kMaxItemIcons][96];
// The data of the new items: RegisterItemData() fills this list.
static constexpr u32 kMaxItemData = 128;
static OverrideEntry item_data_entries[kMaxItemData];
static u8 item_data_raw[kMaxItemData][Archive::kItemDataFileSize];
// The Pokédex data file of Sango Studio: SetPokedexDataFile() fills this list.
static constexpr u32 kPokedexDataFile = 1;
static const c16 kStudioPokedexPath[] =
    u"sdmc:/sango-studio/species/pokedex_data.bin";
static OverrideEntry studio_pokedex_entries[1];
// The icons of the species that Sango Studio changed: the index file lists them.
static constexpr u32 kMaxSpeciesIcons = 1280;
// The changed files of the other small archives of Sango Studio.
static constexpr u32 kMaxStudioFiles = 512;
static constexpr u32 kMaxMegaEvolutionFiles = 128;
static OverrideEntry mega_evolution_entries[kMaxMegaEvolutionFiles];
static constexpr u32 kMaxGrowthFiles = 16;
static OverrideEntry growth_entries[kMaxGrowthFiles];
static constexpr u32 kMaxTrainerFiles = 1024;
static OverrideEntry studio_field_script_entries[128];
static OverrideEntry studio_battle_ai_entries[32];
static OverrideEntry studio_amie_script_entries[8];
static OverrideEntry studio_dex_nav_entries[4];
// The cries of the game that changed, and one cry for each species of a pack.
static constexpr u32 kMaxVoiceFiles = 640;
static OverrideEntry font_entries[16];
static constexpr u32 kMaxStudioItemIcons = 1024;
static constexpr u32 kMaxPlayerIcons = 320;
static OverrideEntry soaring_model_entries[4];
static OverrideEntry intro_entries[2];
static OverrideEntry title_data_entries[16];
static OverrideEntry title_sequence_entries[kMaxCutsceneSequences];
static constexpr u32 kMaxTextFiles = 128;
// The texts of the story (the archives 79 to 86): a game has 636 files in each
// language, and a translation can change them all.
static constexpr u32 kMaxStoryFiles = 640;
// The changed files of the archives with layouts (see tools/gen_layout_sets.py):
// the sets of these archives share this list of entries.
static OverrideEntry studio_background_entries[160];
static OverrideEntry studio_camera_entries[256];
static OverrideEntry studio_amie_goods_entries[4];
static OverrideEntry studio_amie_cake_entries[4];
static OverrideEntry studio_amie_puff_entries[32];
static OverrideEntry studio_amie_background_entries[256];
static OverrideEntry studio_weather_entries[16];
#include "core/data/layout_pool.inc"
static OverrideEntry layout_entries[kLayoutPoolSize];
static OverrideSet override_sets[] = {
    {ArchiveId::kPokemonModel, u"sdmc:/sango-studio/species/model/index.bin",
     u"sdmc:/sango-studio/species/model/%d.pc", kPokemonToken, false, nullptr,
     6144, 0, false},
    {ArchiveId::kOverworldModel, u"sdmc:/sango-studio/overworld/model/index.bin",
     u"sdmc:/sango-studio/overworld/model/%d.bin", kOverworldToken, true, nullptr,
     1024, 0, false},
    {ArchiveId::kMapLandData, u"sdmc:/sango-studio/overworld/land/index.bin",
     u"sdmc:/sango-studio/overworld/land/%d.bin", kLandToken, true, nullptr, 1024, 0,
     false},
    {ArchiveId::kOverworldArea, u"sdmc:/sango-studio/overworld/area/index.bin",
     u"sdmc:/sango-studio/overworld/area/%d.bin", kAreaToken, true, nullptr, 512, 0,
     false},
    {ArchiveId::kMapMatrix, u"sdmc:/sango-studio/overworld/matrix/index.bin",
     u"sdmc:/sango-studio/overworld/matrix/%d.bin", kMatrixToken, true, nullptr, 512, 0,
     false},
    // The packs of the zones (the events: characters, warps, signs, triggers)
    // that the Overworld page of Sango Studio writes.
    {ArchiveId::kZoneData, u"sdmc:/sango-studio/overworld/zone/index.bin",
     u"sdmc:/sango-studio/overworld/zone/%d.bin", kZoneToken, true, nullptr, 1024, 0,
     false},
    // The models of the trainers of X and Y: the files after the last file of
    // the archive (see battle::TrainerModelExtension). The pack of X and Y of
    // Sango Studio writes them.
    {ArchiveId::kTrainerModel, u"sdmc:/sango-studio/trainer/xy_model/index.bin",
     u"sdmc:/sango-studio/trainer/xy_model/%d.bin", kTrainerModelToken, true,
     nullptr, 256, 0, false},
    // The introductions and the background of the trainers of X and Y: new
    // files of the archive of the battle animations and of the layouts of the
    // intros. The game gets them with the replacements of the extension.
    {ArchiveId::kBattleMoveChoreography,
     u"sdmc:/sango-studio/trainer/xy_sequence/index.bin",
     u"sdmc:/sango-studio/trainer/xy_sequence/%d.bin", kTrainerSequenceToken, true,
     trainer_sequence_entries, 64, 0, false},
    {ArchiveId::kMoveEffectLayout, u"sdmc:/sango-studio/trainer/xy_layout/index.bin",
     u"sdmc:/sango-studio/trainer/xy_layout/%d.bin", kTrainerLayoutToken, true,
     trainer_layout_entries, 8, 0, false},
    // The pieces of the battle backgrounds of X and Y: new files after the
    // last file of the archive (see battle::XyBackground).
    {ArchiveId::kBattleBackground, u"sdmc:/sango-studio/battle/xy_background/index.bin",
     u"sdmc:/sango-studio/battle/xy_background/%d.bin", kBackgroundToken, true,
     background_entries, 128, 0, false},
    // The files of the icons have the paths that RegisterItemIcon() got. The
    // list is in memory: no index file, so the set is already loaded.
    {ArchiveId::kItemIcon, u"", u"", kItemIconToken, true, item_icon_entries,
     kMaxItemIcons, 0, true},
    {ArchiveId::kItemData, u"", u"", kItemDataToken, true, item_data_entries,
     kMaxItemData, 0, true},
    // The Pokédex data file of Sango Studio. The list is in memory: no index
    // file, so the set is already loaded.
    {ArchiveId::kPokedexData, u"", u"", kStudioToken, true,
     studio_pokedex_entries, 1, 0, true},
    // The icons of the species: the files of Sango Studio have the same bytes
    // as the files of the archive (compressed), and the index file has the
    // number of files, then (file id, size) for each one, sorted by file id.
    {ArchiveId::kPokemonIcon, u"sdmc:/sango-studio/species/icon/index.bin",
     u"sdmc:/sango-studio/species/icon/%d.bin", kIconToken, true,
     nullptr, kMaxSpeciesIcons, 0, false},
    {ArchiveId::kPokemonPicture, u"sdmc:/sango-studio/species/picture/index.bin",
     u"sdmc:/sango-studio/species/picture/%d.bin", kPictureToken, true,
     nullptr, kMaxPictures, 0, false},
    // The moves, the evolutions and the experience tables.
    {ArchiveId::kLevelUpMove, u"sdmc:/sango-studio/species/level_up_moves/index.bin",
     u"sdmc:/sango-studio/species/level_up_moves/%d.bin", kLevelUpToken, true,
     nullptr, kMaxStudioFiles, 0, false},
    {ArchiveId::kEggMove, u"sdmc:/sango-studio/species/egg_moves/index.bin",
     u"sdmc:/sango-studio/species/egg_moves/%d.bin", kEggMoveToken, true,
     nullptr, kMaxStudioFiles, 0, false},
    {ArchiveId::kEvolutionTable, u"sdmc:/sango-studio/species/evolution/index.bin",
     u"sdmc:/sango-studio/species/evolution/%d.bin", kEvolutionToken, true,
     nullptr, kMaxStudioFiles, 0, false},
    {ArchiveId::kMegaEvolutionTable,
     u"sdmc:/sango-studio/species/mega_evolution/index.bin",
     u"sdmc:/sango-studio/species/mega_evolution/%d.bin", kMegaEvolutionToken,
     true, mega_evolution_entries, kMaxMegaEvolutionFiles, 0, false},
    {ArchiveId::kGrowthTable, u"sdmc:/sango-studio/leveling_rate/index.bin",
     u"sdmc:/sango-studio/leveling_rate/%d.bin", kGrowthToken, true,
     growth_entries, kMaxGrowthFiles, 0, false},
    // The trainers: their data, their classes and their teams.
    {ArchiveId::kTrainerData, u"sdmc:/sango-studio/trainer/data/index.bin",
     u"sdmc:/sango-studio/trainer/data/%d.bin", kTrainerDataToken, true,
     nullptr, kMaxTrainerFiles, 0, false},
    {ArchiveId::kTrainerTypeData, u"sdmc:/sango-studio/trainer/class/index.bin",
     u"sdmc:/sango-studio/trainer/class/%d.bin", kTrainerClassToken, true,
     nullptr, kMaxTrainerFiles, 0, false},
    {ArchiveId::kTrainerPokemonData, u"sdmc:/sango-studio/trainer/pokemon/index.bin",
     u"sdmc:/sango-studio/trainer/pokemon/%d.bin", kTrainerTeamToken, true,
     nullptr, kMaxTrainerFiles, 0, false},
    // The pictures of the trainers: the files have the bytes of the files of
    // the archive (compressed).
    {ArchiveId::kTrainerTexture, u"sdmc:/sango-studio/trainer/picture/index.bin",
     u"sdmc:/sango-studio/trainer/picture/%d.bin", kTrainerPictureToken, true,
     nullptr, kMaxTrainerFiles, 0, false},
    // The battle models of the trainers: the files have the bytes of the files
    // of the archive (compressed). This set comes after the one of the models of
    // X and Y: a file that Sango Studio replaces is found first.
    {ArchiveId::kTrainerModel, u"sdmc:/sango-studio/trainer/model/index.bin",
     u"sdmc:/sango-studio/trainer/model/%d.bin", kStudioTrainerModelToken, true,
     nullptr, 256, 0, false},
    // The choreographies of the moves: the files have the bytes of the files of the
    // archive (compressed).
    {ArchiveId::kBattleMoveChoreography,
     u"sdmc:/sango-studio/choreography/index.bin",
     u"sdmc:/sango-studio/choreography/%d.bin", kStudioChoreographyToken,
     true, nullptr, 1024, 0, false},
    // The particle effects: the files have the bytes of the files of the
    // archive (compressed).
    {ArchiveId::kMoveEffectParticle, u"sdmc:/sango-studio/effect/index.bin",
     u"sdmc:/sango-studio/effect/%d.bin", kStudioEffectToken, true,
     nullptr, 2048, 0, false},
    // The scripts: the files have the bytes of the files of the archive
    // (compressed).
    {ArchiveId::kOverworldScript, u"sdmc:/sango-studio/script/field/index.bin",
     u"sdmc:/sango-studio/script/field/%d.bin", kStudioFieldScriptToken, true,
     studio_field_script_entries, 128, 0, false},
    {ArchiveId::kBattleAi, u"sdmc:/sango-studio/script/ai/index.bin",
     u"sdmc:/sango-studio/script/ai/%d.bin", kStudioBattleAiToken, true,
     studio_battle_ai_entries, 32, 0, false},
    {ArchiveId::kPokemonAmieScript, u"sdmc:/sango-studio/script/amie/index.bin",
     u"sdmc:/sango-studio/script/amie/%d.bin", kStudioAmieScriptToken, true,
     studio_amie_script_entries, 8, 0, false},
    // The DexNav: one file with the bytes of the file of the archive
    // (compressed).
    {ArchiveId::kDexNav, u"sdmc:/sango-studio/dexnav/index.bin",
     u"sdmc:/sango-studio/dexnav/%d.bin", kStudioDexNavToken, true,
     studio_dex_nav_entries, 4, 0, false},
    // The cries: the files of the wave archives that the user replaced.
    {ArchiveId::kPokemonVoice, u"sdmc:/sango-studio/species/cry/index.bin",
     u"sdmc:/sango-studio/species/cry/%d.bin", kVoiceToken, true,
     nullptr, kMaxVoiceFiles, 0, false},
    // The fonts: the files have the bytes of the font files of the archive.
    {ArchiveId::kFont, u"sdmc:/sango-studio/font/index.bin",
     u"sdmc:/sango-studio/font/%d.bin", kFontToken, true,
     font_entries, 16, 0, false},
    // The item icons that Sango Studio replaces (the Item page and the icon
    // packs): the files have the bytes of the files of the archive (CLIM images
    // compressed with LZ11). This set comes after the set of the new items, so
    // the icons of the new items keep their own files.
    {ArchiveId::kItemIcon, u"sdmc:/sango-studio/item/icon/index.bin",
     u"sdmc:/sango-studio/item/icon/%d.bin", kStudioItemIconToken, true,
     nullptr, kMaxStudioItemIcons, 0, false},
    // The PSS icons: the files have the bytes of the files of the archive (CLIM
    // images with a palette, compressed with LZ11).
    {ArchiveId::kPlayerIcon, u"sdmc:/sango-studio/player/icon/index.bin",
     u"sdmc:/sango-studio/player/icon/%d.bin", kPlayerIconToken, true,
     nullptr, kMaxPlayerIcons, 0, false},
    // The packs of the player in the Soar sequence (compressed).
    {ArchiveId::kSoaringCharacter,
     u"sdmc:/sango-studio/player/soaring_model/index.bin",
     u"sdmc:/sango-studio/player/soaring_model/%d.bin", kSoaringModelToken, true,
     soaring_model_entries, 4, 0, false},
    // The sky map with its islands, ship and birds: four files.
    {ArchiveId::kSoaringOverworld, u"sdmc:/sango-studio/soaring/field/index.bin",
     u"sdmc:/sango-studio/soaring/field/%d.bin", kSoaringFieldToken, true,
     nullptr, 4, 0, false},
    // The effects of the flight: two files.
    {ArchiveId::kSoaringEffect, u"sdmc:/sango-studio/soaring/effect/index.bin",
     u"sdmc:/sango-studio/soaring/effect/%d.bin", kSoaringEffectToken, true,
     nullptr, 2, 0, false},
    // The bird of the move Fly: one file.
    {ArchiveId::kHmFlyModel, u"sdmc:/sango-studio/soaring/bird/index.bin",
     u"sdmc:/sango-studio/soaring/bird/%d.bin", kFlyBirdToken, true, nullptr, 1,
     0, false},
    // The special motions of the characters: one file for each scene.
    {ArchiveId::kOverworldSpecialMotion,
     u"sdmc:/sango-studio/overworld/special_motion/index.bin",
     u"sdmc:/sango-studio/overworld/special_motion/%d.bin", kSpecialMotionToken,
     true, nullptr, 64, 0, false},
    // The pack of the introduction: one file.
    {ArchiveId::kIntroMovie, u"sdmc:/sango-studio/player/intro/index.bin",
     u"sdmc:/sango-studio/player/intro/%d.bin", kIntroToken, true,
     intro_entries, 2, 0, false},
    // The title screen. The pictures of the logo are layouts: the set of the
    // layouts of the same archive has them.
    {ArchiveId::kCutsceneData, u"sdmc:/sango-studio/title/data/index.bin",
     u"sdmc:/sango-studio/title/data/%d.bin", kTitleDataToken, true,
     title_data_entries, 16, 0, false},
    {ArchiveId::kCutsceneSequence, u"sdmc:/sango-studio/title/sequence/index.bin",
     u"sdmc:/sango-studio/title/sequence/%d.bin", kTitleSequenceToken, true,
     title_sequence_entries, kMaxCutsceneSequences, 0, false},
    // The texts of the game, one archive for each language.
    {ArchiveId::kGameTextJapanese, u"sdmc:/sango-studio/game_text/ja/index.bin",
     u"sdmc:/sango-studio/game_text/ja/%d.bin", kTextTokenFirst, true,
     nullptr, kMaxTextFiles, 0, false},
    {ArchiveId::kGameTextKanji, u"sdmc:/sango-studio/game_text/ja_kanji/index.bin",
     u"sdmc:/sango-studio/game_text/ja_kanji/%d.bin", kTextTokenFirst + 0x01000000,
     true, nullptr, kMaxTextFiles, 0, false},
    {ArchiveId::kGameTextEnglish, u"sdmc:/sango-studio/game_text/en/index.bin",
     u"sdmc:/sango-studio/game_text/en/%d.bin", kTextTokenFirst + 0x02000000,
     true, nullptr, kMaxTextFiles, 0, false},
    {ArchiveId::kGameTextFrench, u"sdmc:/sango-studio/game_text/fr/index.bin",
     u"sdmc:/sango-studio/game_text/fr/%d.bin", kTextTokenFirst + 0x03000000,
     true, nullptr, kMaxTextFiles, 0, false},
    {ArchiveId::kGameTextItalian, u"sdmc:/sango-studio/game_text/it/index.bin",
     u"sdmc:/sango-studio/game_text/it/%d.bin", kTextTokenFirst + 0x04000000,
     true, nullptr, kMaxTextFiles, 0, false},
    {ArchiveId::kGameTextGerman, u"sdmc:/sango-studio/game_text/de/index.bin",
     u"sdmc:/sango-studio/game_text/de/%d.bin", kTextTokenFirst + 0x05000000,
     true, nullptr, kMaxTextFiles, 0, false},
    {ArchiveId::kGameTextSpanish, u"sdmc:/sango-studio/game_text/es/index.bin",
     u"sdmc:/sango-studio/game_text/es/%d.bin", kTextTokenFirst + 0x06000000,
     true, nullptr, kMaxTextFiles, 0, false},
    {ArchiveId::kGameTextKorean, u"sdmc:/sango-studio/game_text/ko/index.bin",
     u"sdmc:/sango-studio/game_text/ko/%d.bin", kTextTokenFirst + 0x07000000,
     true, nullptr, kMaxTextFiles, 0, false},
    // The texts of the story, one archive for each language. The token can be the
    // one of the other texts: a set is found by its archive.
    {ArchiveId::kScriptMessageJapanese, u"sdmc:/sango-studio/story_text/ja/index.bin",
     u"sdmc:/sango-studio/story_text/ja/%d.bin", kTextTokenFirst,
     true, nullptr, kMaxStoryFiles, 0, false},
    {ArchiveId::kScriptMessageJapaneseKanji, u"sdmc:/sango-studio/story_text/ja_kanji/index.bin",
     u"sdmc:/sango-studio/story_text/ja_kanji/%d.bin", kTextTokenFirst + 0x01000000,
     true, nullptr, kMaxStoryFiles, 0, false},
    {ArchiveId::kScriptMessageEnglish, u"sdmc:/sango-studio/story_text/en/index.bin",
     u"sdmc:/sango-studio/story_text/en/%d.bin", kTextTokenFirst + 0x02000000,
     true, nullptr, kMaxStoryFiles, 0, false},
    {ArchiveId::kScriptMessageFrench, u"sdmc:/sango-studio/story_text/fr/index.bin",
     u"sdmc:/sango-studio/story_text/fr/%d.bin", kTextTokenFirst + 0x03000000,
     true, nullptr, kMaxStoryFiles, 0, false},
    {ArchiveId::kScriptMessageItalian, u"sdmc:/sango-studio/story_text/it/index.bin",
     u"sdmc:/sango-studio/story_text/it/%d.bin", kTextTokenFirst + 0x04000000,
     true, nullptr, kMaxStoryFiles, 0, false},
    {ArchiveId::kScriptMessageGerman, u"sdmc:/sango-studio/story_text/de/index.bin",
     u"sdmc:/sango-studio/story_text/de/%d.bin", kTextTokenFirst + 0x05000000,
     true, nullptr, kMaxStoryFiles, 0, false},
    {ArchiveId::kScriptMessageSpanish, u"sdmc:/sango-studio/story_text/es/index.bin",
     u"sdmc:/sango-studio/story_text/es/%d.bin", kTextTokenFirst + 0x06000000,
     true, nullptr, kMaxStoryFiles, 0, false},
    {ArchiveId::kScriptMessageKorean, u"sdmc:/sango-studio/story_text/ko/index.bin",
     u"sdmc:/sango-studio/story_text/ko/%d.bin", kTextTokenFirst + 0x07000000,
     true, nullptr, kMaxStoryFiles, 0, false},
    // The pieces of the battle backgrounds (the ground, the plate...): the files
    // have the bytes of the files of the archive. This set comes after the one of
    // the pieces of X and Y: a piece that Sango Studio replaces is found first.
    {ArchiveId::kBattleBackground, u"sdmc:/sango-studio/battle/background/index.bin",
     u"sdmc:/sango-studio/battle/background/%d.bin", kStudioBackgroundToken, true,
     studio_background_entries, 160, 0, false},
    // The weather of the world: one pack for each weather, with the bytes of the
    // file of the archive (compressed). The game reads this archive in its fast
    // mode: not tested with a replaced file.
    {ArchiveId::kWeather, u"sdmc:/sango-studio/weather/world/index.bin",
     u"sdmc:/sango-studio/weather/world/%d.bin", kStudioWeatherToken, true,
     studio_weather_entries, 16, 0, false},
    // The camera animations of the battles: the files have the bytes of the
    // files of the archive (not compressed).
    {ArchiveId::kBattle3d, u"sdmc:/sango-studio/battle/camera/index.bin",
     u"sdmc:/sango-studio/battle/camera/%d.bin", kStudioCameraToken, true,
     studio_camera_entries, 256, 0, false},
    // The decorations, the backgrounds and the Poké Puffs of Pokémon-Amie: the
    // files have the bytes of the files of the archives (not compressed).
    {ArchiveId::kPokemonAmieGoodsData, u"sdmc:/sango-studio/amie/goods/index.bin",
     u"sdmc:/sango-studio/amie/goods/%d.bin", kStudioAmieGoodsToken, true,
     studio_amie_goods_entries, 4, 0, false},
    {ArchiveId::kPokemonAmieCakeData, u"sdmc:/sango-studio/amie/cake/index.bin",
     u"sdmc:/sango-studio/amie/cake/%d.bin", kStudioAmieCakeToken, true,
     studio_amie_cake_entries, 4, 0, false},
    {ArchiveId::kPokemonAmiePokePuff, u"sdmc:/sango-studio/amie/puff/index.bin",
     u"sdmc:/sango-studio/amie/puff/%d.bin", kStudioAmiePuffToken, true,
     studio_amie_puff_entries, 32, 0, false},
    {ArchiveId::kPokemonAmieBackground,
     u"sdmc:/sango-studio/amie/background/index.bin",
     u"sdmc:/sango-studio/amie/background/%d.bin", kStudioAmieBackgroundToken,
     true, studio_amie_background_entries, 256, 0, false},
    // The Battle Maison: the sets and the Trainers of each rank.
    {ArchiveId::kBattleMaisonMovesets, u"sdmc:/sango-studio/maison/set_normal/index.bin",
     u"sdmc:/sango-studio/maison/set_normal/%d.bin", kMaisonSetToken, true,
     nullptr, kMaxMaisonFiles, 0, false},
    {ArchiveId::kBattleMaisonTrainerData, u"sdmc:/sango-studio/maison/trainer_normal/index.bin",
     u"sdmc:/sango-studio/maison/trainer_normal/%d.bin", kMaisonTrainerToken, true,
     nullptr, kMaxMaisonFiles, 0, false},
    {ArchiveId::kSuperMaisonMovesets, u"sdmc:/sango-studio/maison/set_super/index.bin",
     u"sdmc:/sango-studio/maison/set_super/%d.bin", kSuperMaisonSetToken, true,
     nullptr, kMaxMaisonFiles, 0, false},
    {ArchiveId::kSuperMaisonTrainerData, u"sdmc:/sango-studio/maison/trainer_super/index.bin",
     u"sdmc:/sango-studio/maison/trainer_super/%d.bin", kSuperMaisonTrainerToken, true,
     nullptr, kMaxMaisonFiles, 0, false},
    {ArchiveId::kInverseBattleMovesets, u"sdmc:/sango-studio/maison/set_inverse/index.bin",
     u"sdmc:/sango-studio/maison/set_inverse/%d.bin", kInverseSetToken, true,
     nullptr, kMaxMaisonFiles, 0, false},
    // The Training Battles: one set for each kind of record.
    {ArchiveId::kSuperTrainingStageData, u"sdmc:/sango-studio/training_battle/stage/index.bin",
     u"sdmc:/sango-studio/training_battle/stage/%d.bin", kTrainingBattleStageToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingBossData, u"sdmc:/sango-studio/training_battle/boss/index.bin",
     u"sdmc:/sango-studio/training_battle/boss/%d.bin", kTrainingBattleBossToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingMookData, u"sdmc:/sango-studio/training_battle/minion/index.bin",
     u"sdmc:/sango-studio/training_battle/minion/%d.bin", kTrainingBattleMinionToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingBossAction, u"sdmc:/sango-studio/training_battle/boss_move/index.bin",
     u"sdmc:/sango-studio/training_battle/boss_move/%d.bin", kTrainingBattleBossMoveToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingMookAction, u"sdmc:/sango-studio/training_battle/minion_move/index.bin",
     u"sdmc:/sango-studio/training_battle/minion_move/%d.bin", kTrainingBattleMinionMoveToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingBossAi, u"sdmc:/sango-studio/training_battle/boss_ai/index.bin",
     u"sdmc:/sango-studio/training_battle/boss_ai/%d.bin", kTrainingBattleBossAiToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingMookAi, u"sdmc:/sango-studio/training_battle/minion_ai/index.bin",
     u"sdmc:/sango-studio/training_battle/minion_ai/%d.bin", kTrainingBattleMinionAiToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingMissileData, u"sdmc:/sango-studio/training_battle/missile/index.bin",
     u"sdmc:/sango-studio/training_battle/missile/%d.bin", kTrainingBattleMissileToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingFireData, u"sdmc:/sango-studio/training_battle/fire/index.bin",
     u"sdmc:/sango-studio/training_battle/fire/%d.bin", kTrainingBattleFireToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingBulletData, u"sdmc:/sango-studio/training_battle/bullet/index.bin",
     u"sdmc:/sango-studio/training_battle/bullet/%d.bin", kTrainingBattleBulletToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingGoodsData, u"sdmc:/sango-studio/training_battle/goods_prize/index.bin",
     u"sdmc:/sango-studio/training_battle/goods_prize/%d.bin", kTrainingBattleGoodsPrizeToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    {ArchiveId::kSuperTrainingItemData, u"sdmc:/sango-studio/training_battle/item_prize/index.bin",
     u"sdmc:/sango-studio/training_battle/item_prize/%d.bin", kTrainingBattleItemPrizeToken, true,
     nullptr, kMaxTrainingBattleFiles, 0, false},
    // The Contests: the files of the archive 242.
    {ArchiveId::kContestData, u"sdmc:/sango-studio/contest/index.bin",
     u"sdmc:/sango-studio/contest/%d.bin", kContestToken, true,
     nullptr, kMaxContestFiles, 0, false},
    // The layouts of the menus: one set for each archive that has some.
#include "core/data/layout_sets.inc"
};

static u32 OverrideSize(OverrideSet& set, u32 file_id);

// The set of an archive. When several sets are for the archive, the first one
// that replaces the file wins; else the first set of the archive.
static OverrideSet* FindSet(const u32* archive, u32 file_id) {
  OverrideSet* first = nullptr;
  for (OverrideSet& set : override_sets) {
    if (!Archive::IsArchive(archive, set.archive)) continue;
    if (first == nullptr) first = &set;
    if (OverrideSize(set, file_id) != 0) return &set;
  }
  return first;
}

// The number of experience tables that the archive of the game has.
static constexpr u32 kGameGrowthFiles = 8;

// A new leveling rate has its experience table only on the SD card. Without it (removed, or not written yet),
// the game stops: it asks its archive for a file that is not there. Such a rate takes the table of the first
// rate.
static u32 RateWithTable(const u32* archive, u32 file_id) {
  if (file_id < kGameGrowthFiles ||
      !Archive::IsArchive(archive, ArchiveId::kGrowthTable)) {
    return file_id;
  }
  OverrideSet* set = FindSet(archive, file_id);
  if (set != nullptr && OverrideSize(*set, file_id) != 0) return file_id;
  static bool told = false;
  if (!told) {
    told = true;
    core::Problems::Add(u"studio: a leveling rate has no table, the first one is used");
  }
  return 0;
}

// The set of a fake offset that has its token in the four high bits. A set with
// a small token (below 0x40000000) is never found here: a real offset of a large
// archive can have the same bits. The models of the species go up to 1 GB, so
// 0x30000000, the token of the trainer data, is also a real offset of their
// archive. A small token is valid only with its own archive (see ReadHook and
// FileStartAsyncReadHook).
static OverrideSet* FindSetByToken(u32 offset) {
  for (OverrideSet& set : override_sets) {
    if (IsSmallToken(set.token)) continue;
    if ((offset & kTokenMask) == set.token) return &set;
  }
  return nullptr;
}

// The threads of the game ask for files at the same time on a console, and the
// lists of the sets are read again while the game runs (see
// Archive::ReloadSdLists). One lock protects the lists and the table of the
// models: a thread that sees a list that is not read completely thinks that a
// file is not on the SD card, or takes a wrong size.
static LightLock override_index_lock = 1;

// Reads the list of a set, once. The caller holds the lock.
static void LoadOverrideIndex(OverrideSet& set) {
  if (set.loaded) return;
  // Try once: with no index file, the game calls this for each file it
  // reads, and a new try on the SD card each time makes the game freeze.
  set.loaded = true;
  set.count = 0;
  sys::File file;
  if (!OpenSd(&file, set.index_path)) return;
  u32 count = 0;
  if (file.Read(&count, 4) != 4) count = 0;
  if (count > set.capacity) count = set.capacity;
  // A list in a static array (allocated is 0) keeps its place.
  if (set.entries == nullptr || (set.allocated != 0 && set.allocated < count)) {
    // The old list is not read any more: the lock is held.
    std::free(set.entries);
    set.allocated = 0;
    set.entries = count != 0 ? static_cast<OverrideEntry*>(
                                   std::malloc(count * sizeof(OverrideEntry)))
                             : nullptr;
    if (set.entries == nullptr && count != 0) {
      file.Close();
      return;
    }
    set.allocated = count;
  }
  const s32 read = file.Read(set.entries, count * sizeof(OverrideEntry));
  file.Close();
  // A list that the computer writes at this moment can be shorter than it says.
  const u32 complete =
      read > 0 ? static_cast<u32>(read) / sizeof(OverrideEntry) : 0;
  set.count = complete < count ? complete : count;
}

// The file of the Egg of the hatching sequence (the archive of the cutscene
// models): when the Pokémon that hatches has an egg design, the file comes from
// species/hatch of the SD card. Returns its size, or 0 for the file of the game.
static constexpr u32 kHatchEggFile = 1053;
static u32 HatchEggFile(const OverrideSet& set, u32 file_id,
                        const c16*& path) {
  if (set.archive != ArchiveId::kCutsceneData || file_id != kHatchEggFile) {
    return 0;
  }
  return pokemon::EggDesign::FindHatchFile(path);
}

// Returns the size of the file of the SD card, or 0 when it is not there.
static u32 OverrideSize(OverrideSet& set, u32 file_id) {
  const c16* hatch_path = nullptr;
  if (const u32 hatch_size = HatchEggFile(set, file_id, hatch_path)) {
    return hatch_size;
  }
  LightLock_Lock(&override_index_lock);
  LoadOverrideIndex(set);
  u32 size = 0;
  u32 low = 0;
  u32 high = set.count;
  while (low < high) {
    const u32 mid = low + (high - low) / 2;
    if (set.entries[mid].file_id == file_id) {
      size = set.entries[mid].size;
      break;
    }
    if (set.entries[mid].file_id < file_id) {
      low = mid + 1;
    } else {
      high = mid;
    }
  }
  LightLock_Unlock(&override_index_lock);
  return size;
}

static u32 LzStoreSize(u32 raw) { return 4 + raw + (raw + 7) / 8; }

static bool ItemDataIsRegistered(u32 file_id) {
  for (OverrideSet& set : override_sets) {
    if (set.archive != ArchiveId::kItemData) continue;
    for (u32 i = 0; i < set.count; i++) {
      if (set.entries[i].file_id == file_id) return true;
    }
  }
  return false;
}

// Writes a line "code file size" in sdmc:/sango-studio/overworld/model/trace.log. It shows
// how the game reads the files that the SD card replaces. The codes: 1 size
// of a file, 2 information of a file, 3 read in a thread, 4 read with the
// offset.
static LightLock trace_lock = 1;

// The trace is off: the writes of a file slow the game down.
static constexpr bool kTraceEnabled = false;

static void WriteTrace(u32 what, u32 file_id, u32 size) {
  if (!kTraceEnabled) return;
  static sys::File file;
  static bool opened = false;
  static u32 lines = 0;
  if (lines >= 600) return;
  // Threads of the game write here at the same time on a console.
  LightLock_Lock(&trace_lock);
  if (lines < 600) {
    if (!opened) {
      opened = true;
      // The folders may not be there (a user who has no overworld models).
      sys::File::CreateDirectory(u"sdmc:/sango-studio");
      sys::File::CreateDirectory(u"sdmc:/sango-studio/overworld");
      sys::File::CreateDirectory(u"sdmc:/sango-studio/overworld/model");
      file.Open(u"sdmc:/sango-studio/overworld/model/trace.log");
    }
    if (file.IsOpen()) {
      lines++;
      file.WriteText(u"%u %u %u\n", what, file_id, size);
    }
  }
  LightLock_Unlock(&trace_lock);
}

static void Trace(OverrideSet* set, u32 what, u32 file_id, u32 size) {
  if (set == nullptr) return;
  // The sets of the item icons, of the item data and of the studio are in
  // memory: no log.
  if (set->token == kItemIconToken || set->archive == ArchiveId::kItemData ||
      set->token == kStudioToken) {
    return;
  }
  WriteTrace(what, file_id, size);
}

// A line for a file of the models that the species add (the numbers of these
// files are after the last file of the archive), whatever the set.
static void TraceId(u32 what, u32 file_id, u32 size) {
  if (file_id >= 8000 && file_id < 20000) WriteTrace(what, file_id, size);
}

static constexpr u32 kSpeciesTableFile = 0;

static void ServeLz(OverrideSet& set, u32 file_id, void* buffer, u32 size) {
  c16 path[64];
  Utils::Format(path, set.file_format, file_id);
  sys::File file;
  if (!OpenSd(&file, path)) {
    Trace(&set, 11, file_id, size);
    return;
  }
  u32 raw = 0;
  file.Read(&raw, 4);
  u8* out = (u8*)buffer;
  u8* end = out + size;
  const u32 header = 0x11 | (raw << 8);
  std::memcpy(out, &header, 4);
  out += 4;
  u8 chunk[512];
  u32 left = raw;
  while (left > 0 && out < end) {
    const u32 n = left < sizeof(chunk) ? left : sizeof(chunk);
    file.Read(chunk, n);
    left -= n;
    for (u32 k = 0; k < n && out < end; k += 8) {
      *out++ = 0;
      const u32 m = (n - k) < 8 ? (n - k) : 8;
      std::memcpy(out, chunk + k, m);
      out += m;
    }
  }
  file.Close();
  // The size of the data in the file and the bytes written to the buffer.
  Trace(&set, 12, raw, static_cast<u32>(out - static_cast<u8*>(buffer)));
}

static OverrideSet& GetItemIconSet() {
  for (OverrideSet& set : override_sets) {
    if (set.token == kItemIconToken) return set;
  }
  return override_sets[0];
}

// Writes the file of the icon of a new item as the game reads it: a stream
// of LZ11 without compression (a flag byte of 0, then 8 bytes).
static void ServeItemIcon(u32 file_id, void* buffer, u32 size) {
  OverrideSet& set = GetItemIconSet();
  const c16* path = nullptr;
  for (u32 i = 0; i < set.count; i++) {
    if (set.entries[i].file_id == file_id) path = item_icon_paths[i];
  }
  if (path == nullptr) return;

  static u8 raw[4096];
  const u32 length = renderer::TypeIcon::ReadFile(path, raw, sizeof(raw));
  if (length == 0) return;

  u8* out = static_cast<u8*>(buffer);
  u8* end = out + size;
  const u32 header = 0x11 | (length << 8);
  std::memcpy(out, &header, 4);
  out += 4;
  for (u32 k = 0; k < length && out < end; k += 8) {
    *out++ = 0;
    const u32 m = (length - k) < 8 ? (length - k) : 8;
    for (u32 j = 0; j < m && out < end; j++) *out++ = raw[k + j];
  }
}

static OverrideSet& GetItemDataSet() {
  for (OverrideSet& set : override_sets) {
    if (set.archive == ArchiveId::kItemData) return set;
  }
  return override_sets[0];
}

// Writes the data of a new item as the game reads it. The files of the item
// data have no compression: the game reads the 36 bytes as they are.
static void ServeItemData(u32 file_id, void* buffer, u32 size) {
  OverrideSet& set = GetItemDataSet();
  for (u32 i = 0; i < set.count; i++) {
    if (set.entries[i].file_id != file_id) continue;
    const u32 length = size < Archive::kItemDataFileSize
                           ? size
                           : Archive::kItemDataFileSize;
    std::memcpy(buffer, item_data_raw[i], length);
    return;
  }
}

// Copies a file of the SD card (a set with `whole_file`) to the buffer.
static void ServeFile(OverrideSet& set, u32 file_id, void* buffer, u32 size) {
  if (set.archive == ArchiveId::kItemData) {
    ServeItemData(file_id, buffer, size);
    return;
  }
  if (set.token == kItemIconToken) {
    ServeItemIcon(file_id, buffer, size);
    return;
  }
  if (set.token == kStudioToken) {
    sys::File file;
    if (OpenSd(&file, kStudioPokedexPath)) {
      file.Read(buffer, size);
      file.Close();
    }
    return;
  }
  c16 path[64];
  Utils::Format(path, set.file_format, file_id);
  const c16* open_path = path;
  HatchEggFile(set, file_id, open_path);
  sys::File file;
  if (!OpenSd(&file, open_path)) return;
  file.Read(buffer, size);
  file.Close();
  if (set.archive == ArchiveId::kBattleMoveChoreography) {
    battle::TrainerModelExtension::PatchPlayerPicture(file_id, buffer, size);
  }
}

// Copies a part of a file of the SD card (a set with `whole_file`) to the
// buffer.
static void ServePart(OverrideSet& set, u32 file_id, u32 position, void* buffer,
                      u32 size) {
  if (set.archive == ArchiveId::kItemData) {
    static u8 item[Archive::kItemDataFileSize];
    ServeItemData(file_id, item, sizeof(item));
    if (position < sizeof(item)) {
      const u32 left = sizeof(item) - position;
      std::memcpy(buffer, item + position, size < left ? size : left);
    }
    return;
  }
  // The list of this set is in memory: its files are only read at once.
  if (set.token == kItemIconToken) {
    if (position == 0) ServeItemIcon(file_id, buffer, size);
    return;
  }
  c16 path[64];
  if (set.token != kStudioToken) {
    Utils::Format(path, set.file_format, file_id);
  }
  const c16* open_path = path;
  HatchEggFile(set, file_id, open_path);
  sys::File file;
  if (!OpenSd(&file, set.token == kStudioToken ? kStudioPokedexPath : open_path)) {
    return;
  }
  file.Read(buffer, size, position);
  file.Close();
}

// The game reads some files piece by piece (the texts): it moves the reading
// position of an archive to a place in a file, then reads the next bytes. A
// file of the SD card has no place in the archive, so the plugin keeps the
// position of the archive here.
struct Cursor {
  const u32* archive; ///< Null: a free place.
  OverrideSet* set;
  u32 file_id;
  u32 position;
};

static constexpr u32 kMaxCursors = 16;
static Cursor cursors[kMaxCursors];
static u32 next_cursor = 0;
static LightLock cursor_lock = 1;

// The archive reads its own file again.
static void DropCursor(const u32* archive) {
  LightLock_Lock(&cursor_lock);
  for (Cursor& cursor : cursors) {
    if (cursor.archive == archive) cursor.archive = nullptr;
  }
  LightLock_Unlock(&cursor_lock);
}

// The next bytes of the archive come from a file of the SD card.
static void SetCursor(const u32* archive, OverrideSet* set, u32 file_id,
                      u32 position) {
  LightLock_Lock(&cursor_lock);
  Cursor* place = nullptr;
  for (Cursor& cursor : cursors) {
    if (cursor.archive == archive) place = &cursor;
  }
  for (u32 i = 0; place == nullptr && i < kMaxCursors; i++) {
    if (cursors[i].archive == nullptr) place = &cursors[i];
  }
  // No free place: the oldest ones go first.
  if (place == nullptr) place = &cursors[next_cursor++ % kMaxCursors];
  *place = {archive, set, file_id, position};
  LightLock_Unlock(&cursor_lock);
}

// Gives the position of the archive and moves it by `size` bytes. False when
// the archive reads its own file.
static bool TakeCursor(const u32* archive, u32 size, Cursor* out) {
  bool found = false;
  LightLock_Lock(&cursor_lock);
  for (Cursor& cursor : cursors) {
    if (cursor.archive != archive) continue;
    *out = cursor;
    cursor.position += size;
    found = true;
    break;
  }
  LightLock_Unlock(&cursor_lock);
  return found;
}

static constexpr u32 kMaxRawSize = 0x4000;
static u8 raw_table[kMaxRawSize];
static u32 raw_size = 0;
static bool raw_loaded = false;

// The caller holds the lock of the lists.
static void LoadRawTable() {
  if (raw_loaded) return;
  sys::File file;
  if (!OpenSd(&file, u"sdmc:/sango-studio/species/model/0.raw")) return;
  u32 size = 0;
  file.Read(&size, 4);
  if (size != 0 && size <= kMaxRawSize) {
    file.Read(raw_table, size);
    raw_size = size;
    raw_loaded = true;
  }
  file.Close();
}

static u32 RawSize() {
  LightLock_Lock(&override_index_lock);
  LoadRawTable();
  const u32 size = raw_size;
  LightLock_Unlock(&override_index_lock);
  return size;
}

static bool ServeRaw(void* buffer, u32 size) {
  LightLock_Lock(&override_index_lock);
  LoadRawTable();
  const bool found = raw_size != 0;
  if (found) {
    if (size > raw_size) size = raw_size;
    std::memcpy(buffer, raw_table, size);
  }
  LightLock_Unlock(&override_index_lock);
  return found;
}

static bool ItemDataIsRegistered(u32 file_id);

// The data of an item is the file of the archive of the item data that has the
// number of the item. A new item has no file: the game reads the file of the
// template item (see battle::ItemExtension). The data that the plugin changes
// (patch_data) is for the code that reads the item through ItemData.
static u32 RemapItemFile(const u32* archive, u32 file_id,
                         bool keep_registered = true) {
  if (file_id < battle::ItemExtension::kFirstId ||
      file_id > battle::ItemExtension::kLastId) {
    return file_id;
  }
  if (!Archive::IsArchive(archive, ArchiveId::kItemData)) return file_id;
  if (battle::ItemExtension::FindItem(static_cast<ItemId>(file_id)) ==
      nullptr) {
    return file_id;
  }
  // The plugin serves the data of an item that it has (the set of the archive).
  if (keep_registered && ItemDataIsRegistered(file_id)) return file_id;
  return battle::ItemExtension::kTemplateFile;
}

// The size of a file that the SD card replaces, as the game reads it. Returns
// 0 when the game must read its own file.
static u32 ReplacedSize(OverrideSet* set, u32 file_id) {
  if (set == nullptr) return 0;
  if (set->archive == ArchiveId::kPokemonModel &&
      file_id == kSpeciesTableFile && RawSize()) {
    return RawSize();
  }
  const u32 size = OverrideSize(*set, file_id);
  if (size == 0) return 0;
  return set->whole_file ? size : LzStoreSize(size);
}

u32 Archive::GetFileSizeHook(u32* archive, u32 file_id) {
  TraceId(30, file_id, 0);
  file_id = RemapItemFile(archive, file_id);
  file_id = ReplacedStreamFile(archive, file_id);
  file_id = RateWithTable(archive, file_id);
  if (IsArchive(archive, ArchiveId::kBattleMoveChoreography)) {
    const u32 patched = battle::MoveChoreographies::PatchedSize(archive, file_id);
    if (patched) return patched;
  }
  OverrideSet* set = FindSet(archive, file_id);
  const u32 replaced = ReplacedSize(set, file_id);
  if (replaced) {
    Trace(set, 1, file_id, replaced);
    return replaced;
  }
  return get_file_size_hook(archive, file_id);
}

u32 Archive::GetFileSizeHook2(u32* archive, u32 file_id) {
  TraceId(31, file_id, 0);
  file_id = RemapItemFile(archive, file_id);
  file_id = ReplacedStreamFile(archive, file_id);
  file_id = RateWithTable(archive, file_id);
  if (IsArchive(archive, ArchiveId::kBattleMoveChoreography)) {
    const u32 patched = battle::MoveChoreographies::PatchedSize(archive, file_id);
    if (patched) return patched;
  }
  OverrideSet* set = FindSet(archive, file_id);
  const u32 replaced = ReplacedSize(set, file_id);
  if (replaced) {
    Trace(set, 1, file_id, replaced);
    return replaced;
  }
  return get_file_size2_hook(archive, file_id);
}

void Archive::GetInfoHook(u32* archive, u32 file_id, u32* info) {
  TraceId(32, file_id, 0);
  file_id = RemapItemFile(archive, file_id);
  file_id = ReplacedStreamFile(archive, file_id);
  file_id = RateWithTable(archive, file_id);
  OverrideSet* set = FindSet(archive, file_id);
  const u32 replaced = info != nullptr ? ReplacedSize(set, file_id) : 0;
  if (replaced) {
    Trace(set, 2, file_id, replaced);
    info[0] = info[1] = replaced;
    info[2] = set->token | file_id;
    return;
  }
  get_info_hook(archive, file_id, info);
}

// The Pokedex of ORAS reads all the icons of the species in one block, and all
// the pictures of the species in another block. Then it takes each icon or
// picture in its block, at the place that the archive gives for the file,
// counted from the place of the first file. A replaced file has no place in the
// block. The Pokedex asks from its own code, which these instructions after the
// call show. ORAS only.
//
// The two requests for the first and the last file of the block.
static bool IsPokedexBlockRequest(const u32* code) {
  return (code[0] == 0xE5940014 && code[1] == 0xE5941020) ||
         (code[0] == 0xE59D101C && code[1] == 0xE59D2014);
}

// The request for one icon or picture of the block: `ldr rX, [r4, #0x18]!`,
// then `ldr r0, [sp, #...]`.
static bool IsPokedexIconRequest(const u32* code) {
  return (code[0] & 0xFFFF0FFF) == 0xE5B40018 &&
         (code[1] & 0xFFFFF000) == 0xE59D0000;
}

// The object of the block (the register r4 of the caller): the address of the
// block, and the place of its first file in the archive.
static constexpr u32 kPokedexBlockOffset = 0x18;
static constexpr u32 kPokedexBlockPlaceOffset = 0x2C;
// The largest replaced icon or picture: a picture of the game is 32 KB when
// it is not compressed.
static constexpr u32 kPokedexFileSize = 0x9000;

void Archive::GetInfoOfCaller(u32* archive, u32 file_id, u32* info,
                              uptr caller_object, const u32* caller_code) {
  const bool is_block =
      info != nullptr && (IsArchive(archive, ArchiveId::kPokemonIcon) ||
                          IsArchive(archive, ArchiveId::kPokemonPicture));
  if (is_block && IsPokedexBlockRequest(caller_code)) {
    // The size of the block comes from the places of the game.
    get_info_hook(archive, file_id, info);
    return;
  }
  GetInfoHook(archive, file_id, info);
  if (!is_block || !IsPokedexIconRequest(caller_code)) return;
  const u32 token = info[2] & kStudioMask;
  if (token != kIconToken && token != kPictureToken) return;
  // The plugin reads the replaced file and gives it as a place counted from the
  // block. The Pokedex uses the file before it asks for the next one.
  static u32 replaced[kPokedexFileSize / sizeof(u32)];
  const u32 id = info[2] & ~kStudioMask;
  const u32 block = READ32(caller_object + kPokedexBlockOffset);
  const u32 block_place = READ32(caller_object + kPokedexBlockPlaceOffset);
  // Without the file: the first file of the block.
  info[2] = block_place;
  for (OverrideSet& set : override_sets) {
    if (set.token != token || info[0] > sizeof(replaced)) continue;
    ServeFile(set, id, replaced, info[0]);
    info[2] = block_place + (reinterpret_cast<uptr>(replaced) - block);
    return;
  }
}

void Archive::SeekHook(u32* archive, u32 file_id, u32 offset) {
  u32 id = RemapItemFile(archive, file_id);
  id = ReplacedStreamFile(archive, id);
  OverrideSet* set = FindSet(archive, id);
  if (set != nullptr && set->whole_file && ReplacedSize(set, id) != 0) {
    // The game must not move to this file in its own archive: there is no such
    // place, and the game stops with an error.
    Trace(set, 9, id, offset);
    SetCursor(archive, set, id, offset);
    return;
  }
  DropCursor(archive);
  seek_hook(archive, file_id, offset);
}

u32 Archive::ReadNextHook(u32* archive, u32 size, void* buffer) {
  // The function Read of the game moves in the archive, then calls this one:
  // these bytes come from the archive, also when another thread reads a file of
  // the SD card with the same archive.
  const bool from_read = reinterpret_cast<uptr>(__builtin_return_address(0)) ==
                         sys::address::kArchiveReadReturn;
  Cursor cursor;
  if (from_read || !TakeCursor(archive, size, &cursor)) {
    return read_next_hook(archive, size, buffer);
  }
  const u32 length = OverrideSize(*cursor.set, cursor.file_id);
  if (cursor.position >= length) return 0;
  const u32 left = length - cursor.position;
  if (size > left) size = left;
  ServePart(*cursor.set, cursor.file_id, cursor.position, buffer, size);
  return size;
}

void Archive::ReadHook(u32* archive, u32 offset, u32 size,
                                void* buffer, u32* read) {
  if (offset >= 0x40000000) WriteTrace(37, offset, size);
  // The Pokédex data file of Sango Studio: a fake offset in the archive of the
  // Pokédex data (a real offset of this small archive never has this value).
  if (IsArchive(archive, ArchiveId::kPokedexData) &&
      (offset & kStudioMask) == kStudioToken) {
    for (OverrideSet& studio : override_sets) {
      if (studio.token != kStudioToken) continue;
      ServeFile(studio, offset & ~kStudioMask, buffer, size);
      SetCursor(archive, &studio, offset & ~kStudioMask, size);
      if (read != nullptr) *read = size;
      return;
    }
  }
  // The small archives that Sango Studio replaces file by file (the icons of
  // the species, the moves, the evolutions, the experience tables, the texts).
  // The fake offset is valid only in the archive of the set.
  if (IsSmallToken(offset & kStudioMask)) {
    for (OverrideSet& small : override_sets) {
      if (small.token == kStudioToken || small.token != (offset & kStudioMask)) {
        continue;
      }
      if (!IsArchive(archive, small.archive)) continue;
      Trace(&small, 4, offset & ~kStudioMask, size);
      ServeFile(small, offset & ~kStudioMask, buffer, size);
      SetCursor(archive, &small, offset & ~kStudioMask, size);
      if (read != nullptr) *read = size;
      return;
    }
  }
  OverrideSet* set = FindSetByToken(offset);
  if (set != nullptr) {
    const u32 file_id = offset & kFileIdMask;
    DropCursor(archive);
    if (set->archive == ArchiveId::kPokemonModel &&
        file_id == kSpeciesTableFile) {
      ServeRaw(buffer, size);
    } else if (set->whole_file) {
      Trace(set, 4, file_id, size);
      ServeFile(*set, file_id, buffer, size);
      SetCursor(archive, set, file_id, size);
    } else {
      Trace(set, 6, file_id, size);
      ServeLz(*set, file_id, buffer, size);
    }
    if (read != nullptr) *read = size;
    return;
  }
  // The game reads its own archive: the position is the one of the game again.
  DropCursor(archive);
  read_hook(archive, offset, size, buffer, read);
}

u32 Archive::LoadDataHook2(u32* archive, u32 file_id, void* buffer) {
  TraceId(33, file_id, 0);
  file_id = RemapItemFile(archive, file_id);
  file_id = ReplacedStreamFile(archive, file_id);
  file_id = RateWithTable(archive, file_id);
  if (IsArchive(archive, ArchiveId::kBattleMoveChoreography)) {
    u32 patched = 0;
    if (battle::MoveChoreographies::Serve(archive, file_id, buffer, &patched)) {
      return patched;
    }
  }
  OverrideSet* set = FindSet(archive, file_id);
  if (set != nullptr && set->whole_file) {
    // The game reads the whole file at once (a small file, for example).
    const u32 size = OverrideSize(*set, file_id);
    if (size) {
      Trace(set, 5, file_id, size);
      ServeFile(*set, file_id, buffer, size);
      return size;
    }
  }
  if (set != nullptr && !set->whole_file) {
    if (set->archive == ArchiveId::kPokemonModel &&
        file_id == kSpeciesTableFile && RawSize() &&
        ServeRaw(buffer, RawSize())) {
      return RawSize();
    }
    const u32 size = OverrideSize(*set, file_id);
    if (size) {
      Trace(set, 7, file_id, LzStoreSize(size));
      ServeLz(*set, file_id, buffer, LzStoreSize(size));
      return LzStoreSize(size);
    }
  }
  const u32 loaded = load_data2_hook(archive, file_id, buffer);
  if (IsArchive(archive, ArchiveId::kTrainerData)) {
    battle::TrainerClasses::Patch(file_id, buffer, loaded);
  } else if (IsArchive(archive, ArchiveId::kTrainerTypeData)) {
    battle::TrainerClasses::PatchRecord(file_id, buffer, loaded);
  }
  return loaded;
}

void* Archive::LoadCompressedHook(u32* archive, u32 file_id, void* heap_work,
                                  void* heap_data, s32 align, u32* out_size) {
  TraceId(34, file_id, 0);
  file_id = RemapItemFile(archive, file_id, false);
  file_id = ReplacedStreamFile(archive, file_id);
  OverrideSet* set = FindSet(archive, file_id);
  if (set != nullptr && !set->whole_file) {
    const u32 size = OverrideSize(*set, file_id);
    if (size) {
      Trace(set, 10, file_id, size);
      void* buffer = core::GameFunction<void*(void*, u32, u32)>::Call(
          sys::address::kHeapAlloc, heap_data, size, align ? align : 4);
      if (buffer != nullptr) {
        c16 path[64];
        Utils::Format(path, set->file_format, file_id);
        sys::File file;
        if (OpenSd(&file, path)) {
          u32 raw = 0;
          file.Read(&raw, 4);
          // The data of the file is the decompressed data: `raw` bytes.
          const u32 length = raw < size ? raw : size;
          file.Read(buffer, length);
          file.Close();
          if (length < size) {
            std::memset(static_cast<u8*>(buffer) + length, 0, size - length);
          }
          // The graphics chip and the other cores read this memory without
          // the cache of this core: the game does the same flush after it
          // decompresses a file. A console needs it, an emulator does not.
          svcFlushProcessDataCache(CUR_PROCESS_HANDLE,
                                   reinterpret_cast<u32>(buffer), size);
          if (out_size != nullptr) *out_size = length;
          return buffer;
        }
        core::GameFunction<void(void*)>::Call(sys::address::kHeapFree, buffer);
      }
    }
  }
  return load_compressed_hook(archive, file_id, heap_work, heap_data, align,
                              out_size);
}

// True when the text ends with `ending`.
static bool EndsWith(const c16* text, const c16* ending) {
  if (text == nullptr) return false;
  u32 length = 0;
  while (text[length] != 0) length++;
  u32 ending_length = 0;
  while (ending[ending_length] != 0) ending_length++;
  if (ending_length > length) return false;
  for (u32 i = 0; i < ending_length; i++) {
    if (text[length - ending_length + i] != ending[i]) return false;
  }
  return true;
}

// The game reads a part of an archive in a thread, with the offset that the
// archive gave. For a file of the SD card, the offset has the token of the set.
// The plugin copies the file to the buffer at once. The thread then reads four
// bytes of the real archive into a small buffer, so that the game sees the
// end of the read as usual.
static bool FileStartAsyncReadHook(void* file, void* heap, const c16* filename,
                                   u32 offset, u32 size, u32 size_again,
                                   void* buffer, u32 priority, void* callback,
                                   void* work) {
  OverrideSet* set = FindSetByToken(offset);
  if (offset >= 0x40000000) WriteTrace(38, offset, size);
  // The Pokédex data file of the studio: its fake offset is only valid in the
  // file of the Pokédex data (the id 132 is the file a/1/3/2).
  if (set == nullptr && (offset & kStudioMask) == kStudioToken &&
      EndsWith(filename, u"a/1/3/2")) {
    for (OverrideSet& studio : override_sets) {
      if (studio.token == kStudioToken) set = &studio;
    }
  }
  // The small archives of Sango Studio: the file of the archive is the last
  // part of the name that the game gives (for example "a/0/9/1").
  if (set == nullptr && IsSmallToken(offset & kStudioMask)) {
    for (OverrideSet& small : override_sets) {
      if (small.token == kStudioToken || small.token != (offset & kStudioMask)) {
        continue;
      }
      const u32 number = static_cast<u32>(small.archive);
      c16 name[16];
      name[0] = u'a';
      name[1] = u'/';
      name[2] = u'0' + (number / 100);
      name[3] = u'/';
      name[4] = u'0' + ((number / 10) % 10);
      name[5] = u'/';
      name[6] = u'0' + (number % 10);
      name[7] = 0;
      if (EndsWith(filename, name)) set = &small;
    }
  }
  if (set != nullptr && set->whole_file) {
    static u32 scratch[4];
    const u32 file_id = offset & (IsSmallToken(set->token) ? ~kStudioMask : kFileIdMask);
    Trace(set, 3, file_id, size);
    ServeFile(*set, file_id, buffer, size);
    return file_async_read_hook(file, heap, filename, 0, 4, 4, scratch,
                                priority, callback, work);
  }
  // A set that is not a whole file (the models of the species): the game must
  // not read its own archive at the fake offset. The plugin gives the data as
  // the synchronous read does, and the thread reads four real bytes.
  if (set != nullptr && !set->whole_file) {
    static u32 scratch_models[4];
    const u32 file_id = offset & kFileIdMask;
    if (set->archive == ArchiveId::kPokemonModel &&
        file_id == kSpeciesTableFile) {
      ServeRaw(buffer, size);
    } else {
      Trace(set, 8, file_id, size);
      ServeLz(*set, file_id, buffer, size);
    }
    return file_async_read_hook(file, heap, filename, 0, 4, 4, scratch_models,
                                priority, callback, work);
  }
  return file_async_read_hook(file, heap, filename, offset, size, size_again,
                              buffer, priority, callback, work);
}

u32 Archive::GetOriginalFileSize(u32* archive, u32 file_id) {
  return get_file_size_hook(archive, file_id);
}

u32 Archive::LoadOriginalData(u32* archive, u32 file_id, void* buffer) {
  return load_data2_hook(archive, file_id, buffer);
}

bool Archive::RegisterItemIcon(u32 file_id, const c16* path) {
  OverrideSet& set = GetItemIconSet();
  if (set.count >= kMaxItemIcons) return false;
  // The file must be a BCLIM image of the SD card.
  static u8 raw[4096];
  const u32 length = renderer::TypeIcon::ReadFile(path, raw, sizeof(raw));
  if (length == 0) return false;

  u32 i = 0;
  while (path[i] != 0 && i < SIZE(item_icon_paths[0]) - 1) {
    item_icon_paths[set.count][i] = path[i];
    i++;
  }
  item_icon_paths[set.count][i] = 0;
  set.entries[set.count].file_id = file_id;
  set.entries[set.count].size = LzStoreSize(length);
  set.count++;
  return true;
}

bool Archive::HasStudioFile(ArchiveId archive_id, u32 file_id) {
  for (OverrideSet& set : override_sets) {
    if (set.archive != archive_id) continue;
    if (OverrideSize(set, file_id) != 0) return true;
  }
  return false;
}

void Archive::ReloadSdLists() {
  LightLock_Lock(&override_index_lock);
  for (OverrideSet& set : override_sets) {
    // The lists that the plugin fills in memory have no index file.
    if (set.index_path[0] == 0) continue;
    // The next read of the archive reads the list again.
    set.loaded = false;
    set.count = 0;
  }
  raw_loaded = false;
  raw_size = 0;
  LightLock_Unlock(&override_index_lock);
}

void Archive::SetPokedexDataFile(u32 size) {
  for (OverrideSet& set : override_sets) {
    if (set.token != kStudioToken) continue;
    set.entries[0].file_id = kPokedexDataFile;
    set.entries[0].size = size;
    set.count = size != 0 ? 1 : 0;
  }
}

bool Archive::RegisterItemData(u32 item_id, const u8* data) {
  OverrideSet& set = GetItemDataSet();
  // The data of an item that the plugin already gave: replace it.
  for (u32 i = 0; i < set.count; i++) {
    if (set.entries[i].file_id == item_id) {
      std::memcpy(item_data_raw[i], data, kItemDataFileSize);
      return true;
    }
  }
  if (set.count >= kMaxItemData) return false;
  // The list stays sorted by the id of the item.
  u32 place = set.count;
  while (place > 0 && set.entries[place - 1].file_id > item_id) {
    set.entries[place] = set.entries[place - 1];
    std::memcpy(item_data_raw[place], item_data_raw[place - 1],
                kItemDataFileSize);
    place--;
  }
  set.entries[place].file_id = item_id;
  set.entries[place].size = kItemDataFileSize;
  std::memcpy(item_data_raw[place], data, kItemDataFileSize);
  set.count++;
  return true;
}

bool Archive::HasSdFile(ArchiveId archive_id, u32 file_id) {
  for (OverrideSet& set : override_sets) {
    if (set.archive == archive_id) return OverrideSize(set, file_id) != 0;
  }
  return false;
}

bool Archive::IsArchive(const u32* archive_data,
                             const ArchiveId archive_id) {
  u32* archive_table = (u32*)sys::address::kArchiveFilenameTable;
  return archive_data[12] == archive_table[static_cast<u32>(archive_id)];
}

bool Archive::IsArchive(const ArchiveInput* input, const ArchiveId archive_id) {
  return input->archive_id == archive_id;
}

bool Archive::ReadFileAsync2(u32* archive, void* heap, u32 file_id,
                                  void* buffer,
                                  u32 p4, u32 p5, u32 p6) {
  TraceId(35, file_id, 0);
  auto& feat = GetInstance();
  file_id = RemapItemFile(archive, file_id);
  file_id = ReplacedStreamFile(archive, file_id);
  if (feat.on_stream_file != nullptr) {
    file_id = feat.on_stream_file(archive, file_id);
  }
  return read_file_async2_hook(archive, heap, file_id, buffer, p4, p5, p6);
}

bool Archive::ReadFileAsync(void* file_manager, ArchiveInput* input) {
  TraceId(36, input->file_id, 0);
  auto& feat = GetInstance();
  battle::EffectStyles::TrackRead(input);
  input->file_id = ReplacedQueuedFile(input, input->file_id);
  if (feat.on_read_file != nullptr) feat.on_read_file(input);
  return read_file_async_hook(file_manager, input);
}

bool Archive::ReplaceFile(ArchiveId archive_id, u32 from, u32 to) {
  auto& feat = GetInstance();
  Replacement* same = feat.replacements_.Find([&](const Replacement& entry) {
    return entry.archive_id == archive_id && entry.from == from;
  });
  if (same != nullptr) {
    same->to = to;
    return true;
  }
  if (feat.replacements_.IsFull()) {
    Problems::Add(u"archive %u: more than %u replaced files",
                  static_cast<u32>(archive_id), kMaxReplacements);
    return false;
  }
  feat.replacements_.Add({archive_id, from, to});
  return true;
}

void Archive::ClearReplacements() { GetInstance().replacements_.Clear(); }

void Archive::RemoveReplacement(ArchiveId archive_id, u32 from) {
  GetInstance().replacements_.RemoveIf([&](const Replacement& entry) {
    return entry.archive_id == archive_id && entry.from == from;
  });
}

u32 Archive::ReplacedStreamFile(const u32* archive, u32 file_id) {
  const auto& feat = GetInstance();
  for (const Replacement& entry : feat.replacements_) {
    if (entry.from == file_id && IsArchive(archive, entry.archive_id)) {
      return entry.to;
    }
  }
  return file_id;
}

u32 Archive::ReplacedQueuedFile(const ArchiveInput* input, u32 file_id) {
  const auto& feat = GetInstance();
  for (const Replacement& entry : feat.replacements_) {
    if (entry.from == file_id && IsArchive(input, entry.archive_id)) {
      return entry.to;
    }
  }
  return file_id;
}

} // namespace core
