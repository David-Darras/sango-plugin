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
 * @file features.cc
 * @brief The features that Sango Studio sets.
 *
 * The declarations are in studio/features.h.
 *
 * Each setting is one line of the table: its key in the file and the variable.
 * The Features page of Sango Studio has the same keys.
 */

#include "pokemon/patch/model/following_model.h"
#include "studio/features.h"

#include <type_traits>

#include "battle/patch/battle.h"
#include "battle/patch/choreography/move_choreography.h"
#include "battle/patch/setup.h"
#include "battle/patch/choreography/shiny_entry.h"
#include "battle/patch/trainer/trainer_model_extension.h"
#include "core/cheat_code_manager.h"
#include "core/text/ini.h"
#include "core/text/parse_float.h"
#include "core/patch/game_speed.h"
#include "core/patch/audio/mixer.h"
#include "core/patch/audio/music_files.h"
#include "core/patch/audio/music_lock.h"
#include "studio/files.h"
#include "core/patch/time_override.h"
#include "overworld/patch/player/auto_surf.h"
#include "overworld/patch/player/camera.h"
#include "overworld/patch/wild/wild_encounter.h"
#include "overworld/patch/player/fishing_help.h"
#include "overworld/patch/files/day_care.h"
#include "overworld/patch/weather/weather_override.h"
#include "overworld/patch/weather/weather_states.h"
#include "pokemon/patch/mega_evolution.h"
#include "pokemon/patch/shiny.h"
#include "randomizer/randomizer.h"
#include "renderer/patch/lighting.h"
#include "renderer/patch/model_filter.h"
#include "ui/patch/app_status.h"
#include "ui/patch/starter_choice.h"
#include "ui/patch/keyboard_patch.h"
#include "ui/patch/new_game.h"
#include "ui/patch/title_screen.h"
#include "core/debug/crash_report.h"
#include "core/debug/frame_trace.h"
#include "system/native/file.h"
#include <3ds.h>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include "ui/flag_watcher.h"
#include "ui/script_log.h"
#include "ui/tile_info.h"
#include "ui/performance_overlay.h"
#ifdef GAME_ORAS
#include "net/remote_avatars.h"
#include "overworld/patch/player/field_move.h"
#include "overworld/patch/wild/gift_pokemon.h"
#include "overworld/patch/player/healer_follower.h"
#include "overworld/patch/map/map_character.h"
#include "overworld/patch/map/map_graft.h"
#include "overworld/patch/player/player_cheats.h"
#include "studio/map.h"
#include "overworld/patch/player/pokemon_flight.h"
#include "overworld/patch/player/run_animation.h"
#include "overworld/patch/wild/static_randomizer.h"
#include "overworld/patch/wild/tall_grass.h"
#include "overworld/patch/wild/wild_spawns.h"
#include "overworld/patch/wild/wild_encounter.h"
#include "overworld/patch/map/tile_editor.h"
#include "overworld/patch/wild/trade.h"
#include "overworld/patch/map/world_overlay.h"
#include "pokemon/patch/item_customizer.h"
#endif

namespace core {
namespace {
const c16* const kPath = u"sdmc:/sango-studio/features.ini";
const c8* const kSection = "features";

// The value of a line, in the type of the variable.
void Read(const c8* text, bool& value) {
  const c8 first = text[0] | 0x20;
  // 1, on, true and yes are true.
  value = text[0] == '1' || first == 't' || first == 'y' ||
          (first == 'o' && (text[1] | 0x20) == 'n');
}

void Read(const c8* text, f32& value) {
  c8* end = nullptr;
  const f32 read = ParseFloat(text, &end);
  if (end != text) value = read;
}

// A color: RRGGBB in hexadecimal. The alpha stays.
void Read(const c8* text, Color& value) {
  u32 hex = 0;
  u32 count = 0;
  for (; text[count] != '\0' && count < 6; count++) {
    const c8 digit = text[count] | 0x20;
    if (digit >= '0' && digit <= '9') {
      hex = hex * 16 + (digit - '0');
    } else if (digit >= 'a' && digit <= 'f') {
      hex = hex * 16 + (digit - 'a' + 10);
    } else {
      return;
    }
  }
  if (count != 6) return;
  value.r = ((hex >> 16) & 0xFF) / 255.0f;
  value.g = ((hex >> 8) & 0xFF) / 255.0f;
  value.b = (hex & 0xFF) / 255.0f;
}

// A whole number: a number, or a value of an enum.
template <class T>
typename std::enable_if<std::is_integral<T>::value ||
                        std::is_enum<T>::value>::type
Read(const c8* text, T& value) {
  const bool is_negative = text[0] == '-';
  u32 at = is_negative ? 1 : 0;
  if (text[at] < '0' || text[at] > '9') return;
  s32 number = 0;
  for (; text[at] >= '0' && text[at] <= '9'; at++) {
    number = number * 10 + (text[at] - '0');
  }
  value = static_cast<T>(is_negative ? -number : number);
}

// The text of a value, as Read() reads it.
void Write(c8* out, u32 size, bool value) {
  snprintf(out, size, "%d", value ? 1 : 0);
}

void Write(c8* out, u32 size, f32 value) {
  snprintf(out, size, "%.4f", (double)value);
}

void Write(c8* out, u32 size, const Color& value) {
  const auto byte = [](f32 part) -> u32 {
    const s32 number = (s32)(part * 255.0f + 0.5f);
    return number < 0 ? 0 : number > 255 ? 255 : (u32)number;
  };
  snprintf(out, size, "%02X%02X%02X", (unsigned)byte(value.r),
           (unsigned)byte(value.g), (unsigned)byte(value.b));
}

template <class T>
typename std::enable_if<std::is_integral<T>::value &&
                        !std::is_same<T, bool>::value>::type
Write(c8* out, u32 size, T value) {
  snprintf(out, size, "%ld", (long)value);
}

template <class T>
typename std::enable_if<std::is_enum<T>::value>::type Write(c8* out, u32 size,
                                                            T value) {
  snprintf(out, size, "%ld", (long)static_cast<s32>(value));
}

// The lines of a setting. The variable is asked only when the file has the
// line: some features are made at their first use.
struct Setting {
  const c8* key;
  void (*set)(const c8* text);
  /// The bytes of the variable, to keep the value that it had before the file.
  void* (*variable)(u32* size);
  /// The text of the line of the variable, for the file.
  void (*write)(c8* out, u32 size);
};

/// The most bytes of a variable of a setting (a color).
constexpr u32 kMaxValueSize = 16;

#define SANGO_FEATURE(key, expression)                          \
  {                                                             \
    key, [](const c8* text) { Read(text, expression); },        \
        [](u32* size) -> void* {                                \
          static_assert(sizeof(expression) <= kMaxValueSize,    \
                        "a value that is too big");             \
          *size = sizeof(expression);                           \
          return &(expression);                                 \
        },                                                      \
        [](c8* out, u32 size) { Write(out, size, expression); } \
  }

const Setting kSettings[] = {
    // Graphics.
    SANGO_FEATURE("graphics.no_outlines",
                  renderer::Lighting::GetInstance().no_outline),
    SANGO_FEATURE("graphics.outline_width",
                  renderer::Lighting::GetInstance().outline_scale),
    SANGO_FEATURE("graphics.use_outline_color",
                  renderer::Lighting::GetInstance().use_outline_color),
    SANGO_FEATURE("graphics.outline_color",
                  renderer::Lighting::GetInstance().outline_color),
    SANGO_FEATURE("graphics.use_ambient_light",
                  renderer::Lighting::GetInstance().use_ambient_light),
    SANGO_FEATURE("graphics.ambient_color",
                  renderer::Lighting::GetInstance().ambient_color),
    SANGO_FEATURE("graphics.use_diffuse_light",
                  renderer::Lighting::GetInstance().use_diffuse_light),
    SANGO_FEATURE("graphics.diffuse_color",
                  renderer::Lighting::GetInstance().diffuse_color),
    SANGO_FEATURE("graphics.pokemon_filter",
                  renderer::ModelFilter::GetInstance().filter),
    SANGO_FEATURE("graphics.trainer_filter",
                  renderer::ModelFilter::GetInstance().trainer_filter),
    SANGO_FEATURE("graphics.environment_filter",
                  renderer::ModelFilter::GetInstance().environment_filter),
    SANGO_FEATURE("graphics.map_filter",
                  renderer::ModelFilter::GetInstance().map_filter),
    SANGO_FEATURE("graphics.character_filter",
                  renderer::ModelFilter::GetInstance().character_filter),
    // Title screen.
    SANGO_FEATURE("title.top_video",
                  ui::TitleScreen::GetInstance().top_video),
    SANGO_FEATURE("title.bottom_video",
                  ui::TitleScreen::GetInstance().bottom_video),
    SANGO_FEATURE("title.cry_species",
                  ui::TitleScreen::GetInstance().pokemon_cry_species),
    SANGO_FEATURE("title.cry_volume",
                  ui::TitleScreen::GetInstance().pokemon_cry_volume),
    SANGO_FEATURE("title.no_delay", ui::TitleScreen::GetInstance().no_delay),
    SANGO_FEATURE("title.no_shadow", ui::TitleScreen::GetInstance().no_shadow),
    SANGO_FEATURE("title.skip_to_frame",
                  ui::TitleScreen::GetInstance().skip_to_frame),
    SANGO_FEATURE("title.skip_screen",
                  ui::TitleScreen::GetInstance().skip_screen),
    // New game.
    SANGO_FEATURE("new_game.skip_intro",
                  ui::NewGame::GetInstance().skip_intro),
    SANGO_FEATURE("new_game.player_gender",
                  ui::NewGame::GetInstance().player_gender),
    SANGO_FEATURE("new_game.start_zone", ui::NewGame::GetInstance().start_zone),
    SANGO_FEATURE("new_game.start_tile_x",
                  ui::NewGame::GetInstance().start_tile_x),
    SANGO_FEATURE("new_game.start_tile_z",
                  ui::NewGame::GetInstance().start_tile_z),
    SANGO_FEATURE("new_game.start_height",
                  ui::NewGame::GetInstance().start_height),
    SANGO_FEATURE("new_game.start_facing",
                  ui::NewGame::GetInstance().start_facing),
    // Battle.
    SANGO_FEATURE("battle.exp_multiplier",
                  battle::Battle::GetInstance().exp_multiplier),
    SANGO_FEATURE("battle.catch_multiplier",
                  battle::Battle::GetInstance().catch_multiplier),
    SANGO_FEATURE("battle.money_multiplier",
                  battle::Battle::GetInstance().money_multiplier),
    SANGO_FEATURE("battle.same_catch_rate",
                  battle::Battle::GetInstance().same_ratio_for_all_pokeball),
    SANGO_FEATURE("battle.no_items",
                  battle::Battle::GetInstance().no_items),
    SANGO_FEATURE("battle.no_mega_limit",
                  battle::Battle::GetInstance().no_mega_restriction),
    SANGO_FEATURE("battle.several_mega_evolutions_per_turn",
                  battle::Battle::GetInstance().several_megas_per_turn),
    SANGO_FEATURE("battle.real_sizes",
                  battle::Battle::GetInstance().fix_pokemon_size),
    SANGO_FEATURE("battle.type_helper",
                  battle::Battle::GetInstance().show_type_helper),
    SANGO_FEATURE("battle.hp_gradient",
                  battle::Battle::GetInstance().hp_gradient),
    SANGO_FEATURE("battle.no_shader", battle::Battle::GetInstance().no_shader),
    SANGO_FEATURE("battle.short_trainer_intro",
                  battle::Battle::GetInstance().short_trainer_intro),
    SANGO_FEATURE("battle.always_escape_wild",
                  battle::Battle::GetInstance().always_escape_wild),
    SANGO_FEATURE("battle.escape_from_trainers",
                  battle::Battle::GetInstance().escape_from_trainers),
    SANGO_FEATURE("battle.dynamax", battle::Battle::GetInstance().dynamax),
    SANGO_FEATURE("battle.level_caps", battle::Battle::GetInstance().level_caps),
    SANGO_FEATURE("battle.one_catch_per_zone",
                  battle::Battle::GetInstance().one_catch_per_zone),
    SANGO_FEATURE("battle.permadeath", battle::Battle::GetInstance().permadeath),
    SANGO_FEATURE("wild.scale_levels",
                  overworld::WildEncounter::GetInstance().scale_levels),
    SANGO_FEATURE("battle.fixed_camera",
                  battle::Battle::GetInstance().fixed_camera),
    SANGO_FEATURE("battle.encounter_animation",
                  battle::Battle::GetInstance().encounter_animation),
    SANGO_FEATURE("battle.mega_evolve_animation",
                  battle::Battle::GetInstance().mega_evolve_animation),
    SANGO_FEATURE("battle.enemy_view",
                  battle::Battle::GetInstance().show_enemy_pov),
    SANGO_FEATURE("battle.no_trainer_animation",
                  battle::Battle::GetInstance().no_trainer_animation),
    SANGO_FEATURE("battle.no_ball_animation",
                  battle::Battle::GetInstance().no_pokeball_animation),
    SANGO_FEATURE("battle.fade_in",
                  battle::Battle::GetInstance().show_fade_in),
    SANGO_FEATURE("battle.no_shiny_animation",
                  battle::Battle::GetInstance().no_shiny_animation),
    SANGO_FEATURE("battle.shiny_entry",
                  battle::ShinyEntry::GetInstance().is_enabled),
    SANGO_FEATURE("battle.trainer_models",
                  battle::TrainerModelExtension::GetInstance().is_enabled),
    SANGO_FEATURE("battle.player_model",
                  battle::TrainerModelExtension::GetInstance().player_model),
    // Pokémon.
    SANGO_FEATURE("pokemon.shiny_custom", pokemon::Shiny::GetInstance().is_enabled),
    SANGO_FEATURE("pokemon.shiny_percent", pokemon::Shiny::GetInstance().percent),
    SANGO_FEATURE("pokemon.summary_editor",
                  ui::AppStatus::GetInstance().is_enabled),
    SANGO_FEATURE("pokemon.instant_egg_hatch",
                  overworld::DayCare::GetInstance().instant_egg_hatch),
    // Overworld.
    SANGO_FEATURE("overworld.fishing_instant_bite",
                  overworld::FishingHelp::GetInstance().instant_bite),
    SANGO_FEATURE("overworld.fishing_no_escape",
                  overworld::FishingHelp::GetInstance().never_escapes),
    SANGO_FEATURE("overworld.auto_surf",
                  overworld::AutoSurf::GetInstance().is_enabled),
    SANGO_FEATURE("weather.keep_indoors",
                  overworld::WeatherOverride::GetInstance()
                      .keep_weather_indoors),
    SANGO_FEATURE("weather.states",
                  overworld::WeatherStates::GetInstance().is_enabled),
    SANGO_FEATURE("weather.ignore_zone",
                  overworld::WeatherOverride::GetInstance()
                      .ignore_zone_weather),
    // Randomizer.
    SANGO_FEATURE("random.seed", randomizer::Randomizer::GetInstance().seed),
    SANGO_FEATURE("random.stats", randomizer::Randomizer::GetInstance().stats),
    SANGO_FEATURE("random.stats_method",
                  randomizer::Randomizer::GetInstance().stats_method),
    SANGO_FEATURE("random.types", randomizer::Randomizer::GetInstance().types),
    SANGO_FEATURE("random.abilities",
                  randomizer::Randomizer::GetInstance().abilities),
    SANGO_FEATURE("random.growth", randomizer::Randomizer::GetInstance().growth),
    SANGO_FEATURE("random.catch_rate",
                  randomizer::Randomizer::GetInstance().catch_rate),
    SANGO_FEATURE("random.moves", randomizer::Randomizer::GetInstance().moves),
    SANGO_FEATURE("random.keep_move_types",
                  randomizer::Randomizer::GetInstance().keep_move_types),
    SANGO_FEATURE("random.keep_move_power",
                  randomizer::Randomizer::GetInstance().keep_move_power),
    SANGO_FEATURE("random.keep_move_accuracy",
                  randomizer::Randomizer::GetInstance().keep_move_accuracy),
    SANGO_FEATURE("random.keep_move_pp",
                  randomizer::Randomizer::GetInstance().keep_move_pp),
    SANGO_FEATURE("random.learnsets",
                  randomizer::Randomizer::GetInstance().learnsets),
    SANGO_FEATURE("random.wild", randomizer::Randomizer::GetInstance().wild),
    SANGO_FEATURE("random.wild_style",
                  randomizer::Randomizer::GetInstance().wild_style),
    SANGO_FEATURE("random.wild_legendaries",
                  randomizer::Randomizer::GetInstance().wild_legendaries),
    SANGO_FEATURE("random.weather",
                  randomizer::Randomizer::GetInstance().weather),
    SANGO_FEATURE("random.machines",
                  randomizer::Randomizer::GetInstance().machines),
    SANGO_FEATURE("random.machine_hms",
                  randomizer::Randomizer::GetInstance().machine_hms),
    SANGO_FEATURE("random.trainers",
                  randomizer::Randomizer::GetInstance().trainers),
    SANGO_FEATURE("random.any_trainer_strength",
                  randomizer::Randomizer::GetInstance().any_trainer_strength),
    SANGO_FEATURE("random.trainer_moves",
                  randomizer::Randomizer::GetInstance().trainer_moves),
    SANGO_FEATURE("random.trainer_items",
                  randomizer::Randomizer::GetInstance().trainer_items),
    SANGO_FEATURE("random.evolutions",
                  randomizer::Randomizer::GetInstance().evolutions),
    SANGO_FEATURE("random.shops",
                  randomizer::Randomizer::GetInstance().shops),
    SANGO_FEATURE("random.type_chart",
                  randomizer::Randomizer::GetInstance().type_chart),
    SANGO_FEATURE("time.enabled", TimeOverride::GetInstance().is_enabled),
    SANGO_FEATURE("time.hour", TimeOverride::GetInstance().hour),
    SANGO_FEATURE("time.minute", TimeOverride::GetInstance().minute),
    // System.
    SANGO_FEATURE("system.game_speed", GameSpeed::GetInstance().game_speed),
    SANGO_FEATURE("system.frame_rate", GameSpeed::GetInstance().frame_rate),
    SANGO_FEATURE("system.no_music_files",
                  MusicFiles::GetInstance().is_disabled),
    SANGO_FEATURE("system.music_lock", MusicLock::GetInstance().is_enabled),
    SANGO_FEATURE("system.music_volume", Mixer::GetInstance().music),
    SANGO_FEATURE("system.effects_volume", Mixer::GetInstance().effects),
    SANGO_FEATURE("system.cries_volume", Mixer::GetInstance().cries),
    SANGO_FEATURE("system.free_keyboard",
                  ui::KeyboardPatch::GetInstance().is_enabled),
    SANGO_FEATURE("system.performance",
                  ui::PerformanceOverlay::GetInstance().is_enabled),
    SANGO_FEATURE("system.flag_watcher", ui::FlagWatcher::GetInstance().is_enabled),
    SANGO_FEATURE("system.script_log", ui::ScriptLog::GetInstance().is_enabled),
    SANGO_FEATURE("system.black_box", core::FrameTrace::is_enabled),
    SANGO_FEATURE("system.crash_report", core::CrashReport::is_enabled),
    SANGO_FEATURE("system.tile_info", ui::TileInfo::GetInstance().is_enabled),
    SANGO_FEATURE("system.change_message",
                  StudioFiles::GetInstance().show_change_message),
#ifdef GAME_ORAS
    SANGO_FEATURE("overworld.run_animation",
                  overworld::RunAnimation::GetInstance().enabled),
    SANGO_FEATURE("overworld.no_collision",
                  overworld::PlayerCheats::GetInstance().no_collision),
    SANGO_FEATURE("overworld.walk_frames",
                  overworld::PlayerCheats::GetInstance().walk_frames),
    SANGO_FEATURE("overworld.run_frames",
                  overworld::PlayerCheats::GetInstance().run_frames),
    SANGO_FEATURE("overworld.other_players",
                  net::RemoteAvatars::GetInstance().is_enabled),
    SANGO_FEATURE("overworld.following_pokemon", FollowingPokemonSwitch()),
    SANGO_FEATURE("overworld.nurse_follower",
                  overworld::HealerFollower::GetInstance().is_enabled),
    SANGO_FEATURE("overworld.nurse_model",
                  overworld::HealerFollower::GetInstance().model),
    SANGO_FEATURE("flight.enabled",
                  overworld::PokemonFlight::GetInstance().is_enabled),
    SANGO_FEATURE("flight.species",
                  overworld::PokemonFlight::GetInstance().species),
    SANGO_FEATURE("flight.size",
                  overworld::PokemonFlight::GetInstance().scale),
    SANGO_FEATURE("flight.speed",
                  overworld::PokemonFlight::GetInstance().speed),
    SANGO_FEATURE("flight.climb_speed",
                  overworld::PokemonFlight::GetInstance().climb_speed),
    SANGO_FEATURE("ride.enabled",
                  overworld::PokemonFlight::GetInstance().is_ride_enabled),
    SANGO_FEATURE("ride.species",
                  overworld::PokemonFlight::GetInstance().ride_species),
    SANGO_FEATURE("ride.size",
                  overworld::PokemonFlight::GetInstance().ride_scale),
    SANGO_FEATURE("ride.speed",
                  overworld::PokemonFlight::GetInstance().ride_speed),
    SANGO_FEATURE("ride.height",
                  overworld::PokemonFlight::GetInstance().ride_height),
    SANGO_FEATURE("ride.spread",
                  overworld::PokemonFlight::GetInstance().ride_spread),
    SANGO_FEATURE("ride.back",
                  overworld::PokemonFlight::GetInstance().ride_back),
    SANGO_FEATURE("grass.everywhere",
                  overworld::TallGrass::GetInstance().everywhere),
    SANGO_FEATURE("grass.enabled",
                  overworld::TallGrass::GetInstance().is_enabled),
    SANGO_FEATURE("grass.types", overworld::TallGrass::GetInstance().mix),
    SANGO_FEATURE("grass.battles",
                  overworld::TallGrass::GetInstance().starts_battles),
    SANGO_FEATURE("grass.battle_chance",
                  overworld::TallGrass::GetInstance().battle_chance),
    SANGO_FEATURE("grass.radius", overworld::TallGrass::GetInstance().radius),
    SANGO_FEATURE("grass.density",
                  overworld::TallGrass::GetInstance().density),
    SANGO_FEATURE("wild_spawns.enabled",
                  overworld::WildSpawns::GetInstance().is_enabled),
    SANGO_FEATURE("wild_spawns.count",
                  overworld::WildSpawns::GetInstance().count),
    SANGO_FEATURE("wild_spawns.stay_seconds",
                  overworld::WildSpawns::GetInstance().stay_seconds),
    SANGO_FEATURE("camera.mode",
                  overworld::Camera::GetInstance().overworld_state),
    SANGO_FEATURE("camera.distance", overworld::Camera::GetInstance().tps_dist),
    SANGO_FEATURE("camera.height", overworld::Camera::GetInstance().tps_height),
    SANGO_FEATURE("camera.shoulder",
                  overworld::Camera::GetInstance().tps_offset),
    SANGO_FEATURE("camera.eye_height",
                  overworld::Camera::GetInstance().fpv_height),
    SANGO_FEATURE("camera.eye_offset",
                  overworld::Camera::GetInstance().fpv_offset),
    SANGO_FEATURE("camera.orbit_radius", overworld::Camera::GetInstance().radius),
    SANGO_FEATURE("camera.orbit_height", overworld::Camera::GetInstance().height),
    SANGO_FEATURE("camera.orbit_speed",
                  overworld::Camera::GetInstance().theta_speed),
    SANGO_FEATURE("marks.enabled",
                  overworld::WorldOverlay::GetInstance().is_enabled),
    SANGO_FEATURE("marks.hide_tiles",
                  overworld::WorldOverlay::GetInstance().hide_tiles),
    SANGO_FEATURE("marks.hide_signs",
                  overworld::WorldOverlay::GetInstance().hide_signs),
    SANGO_FEATURE("marks.hide_triggers",
                  overworld::WorldOverlay::GetInstance().hide_triggers),
    SANGO_FEATURE("marks.hide_warps",
                  overworld::WorldOverlay::GetInstance().hide_warps),
    SANGO_FEATURE("marks.hide_hidden_items",
                  overworld::WorldOverlay::GetInstance().hide_hidden_items),
    SANGO_FEATURE("marks.hide_characters",
                  overworld::WorldOverlay::GetInstance().hide_characters),
    SANGO_FEATURE("marks.hide_trainer_sight",
                  overworld::WorldOverlay::GetInstance().hide_trainer_sight),
    SANGO_FEATURE("marks.legend",
                  overworld::WorldOverlay::GetInstance().show_legend),
    SANGO_FEATURE("marks.radius",
                  overworld::WorldOverlay::GetInstance().radius),
    SANGO_FEATURE("marks.opacity",
                  overworld::WorldOverlay::GetInstance().opacity),
    SANGO_FEATURE("maps.ignore_tile_changes",
                  overworld::TileEditor::GetInstance().is_disabled),
    SANGO_FEATURE("maps.no_joined_maps",
                  overworld::MapGraft::GetInstance().is_disabled),
    SANGO_FEATURE("pokemon.starter_preview",
                  ui::StarterChoice::GetInstance().show_real_pokemon),
    SANGO_FEATURE("pokemon.random_gifts",
                  overworld::GiftPokemon::GetInstance().randomize_species),
    SANGO_FEATURE("pokemon.random_trades",
                  overworld::Trade::GetInstance().randomize_species),
    SANGO_FEATURE("pokemon.random_encounters",
                  overworld::StaticRandomizer::GetInstance().randomize_species),
    SANGO_FEATURE("pokemon.no_ev_limit",
                  pokemon::ItemCustomizer::GetInstance().remove_limit),
#endif
};

#undef SANGO_FEATURE

constexpr u32 kSettingCount = sizeof(kSettings) / sizeof(kSettings[0]);

/// The value that a variable had before the first line of the file for it.
struct Original {
  bool is_kept;
  u8 bytes[kMaxValueSize];
};

Original originals[kSettingCount];

/// A cheat code that the file changed, and its state before.
struct CheatOriginal {
  bool is_kept;
  bool was_enabled;
};

// A cheat code of the menu, which the file turns on. `text` is null when the
// file has no line for it.
void ApplyCheatCode(const c8* text, CheatCodeId id, CheatOriginal& original) {
  if (text == nullptr && !original.is_kept) return;
  CheatCode* code = CheatCodeManager::GetInstance().Get(id);
  if (code == nullptr) return;
  bool wanted = original.was_enabled;
  if (text != nullptr) {
    if (!original.is_kept) original = {true, code->IsEnabled()};
    Read(text, wanted);
  } else {
    original.is_kept = false;
  }
  if (code->IsEnabled() != wanted) code->Toggle();
}

// The cheat codes that the file can turn on, with their keys.
struct CheatKey {
  const c8* key;
  CheatCodeId id;
};
const CheatKey kCheatKeys[] = {{"overworld.noclip", CheatCodeId::kNoclip},
                               {"overworld.swarm", CheatCodeId::kSwarmMod}};

// 8 KB: out of the stack. Apply() and Save() read the file with it.
Ini ini;
// The output of Save().
Ini output;

// The values that the plugin has without a line in the file: the file
// holds only the settings that differ.
u8 defaults[kSettingCount][kMaxValueSize];
bool is_default_known = false;

// A number that changes when any setting changes.
u32 GetChecksum() {
  u32 hash = 2166136261u;
  const auto add = [&hash](const void* bytes, u32 size) {
    for (u32 i = 0; i < size; i++) {
      hash = (hash ^ static_cast<const u8*>(bytes)[i]) * 16777619u;
    }
  };
  for (u32 i = 0; i < kSettingCount; i++) {
    u32 size = 0;
    add(kSettings[i].variable(&size), size);
  }
  for (const CheatKey& cheat : kCheatKeys) {
    CheatCode* code = CheatCodeManager::GetInstance().Get(cheat.id);
    const u8 is_on = code != nullptr && code->IsEnabled() ? 1 : 0;
    add(&is_on, 1);
  }
  return hash;
}

// The checksum of the last file that was read or written, and the one that
// the settings had at the last check.
u32 saved_checksum = 0;
u32 pending_checksum = 0;
} // namespace

void StudioFeatures::Update() {
  static u32 frame = 0;
  static u32 last_write_frame = 0;
  if (!is_default_known || ++frame % 30 != 0) return;
  const u32 checksum = GetChecksum();
  if (checksum == saved_checksum) {
    pending_checksum = checksum;
    return;
  }
  // The change must stay for one check (a slider that moves changes at each
  // frame), and the file is written five seconds apart at most.
  if (checksum != pending_checksum) {
    pending_checksum = checksum;
    return;
  }
  if (last_write_frame != 0 && frame - last_write_frame < 300) return;
  last_write_frame = frame;
  saved_checksum = checksum;

  // The lines of the file that this version does not know stay as they are.
  const bool is_loaded = ini.Load(kPath);
  output.Clear();
  output.AddComment("The settings of the plugin. Sango Studio and the menu of "
                    "the plugin both write this file.");
  output.AddComment("A setting that is not here has the value of the game.");
  output.AddSection(kSection);
  const auto is_known = [](const c8* key) {
    for (const Setting& setting : kSettings) {
      if (strcasecmp(setting.key, key) == 0) return true;
    }
    for (const CheatKey& cheat : kCheatKeys) {
      if (strcasecmp(cheat.key, key) == 0) return true;
    }
    return false;
  };
  for (u32 i = 0; is_loaded && i < ini.GetCount(); i++) {
    const c8* section;
    const c8* key;
    const c8* value;
    ini.GetEntry(i, &section, &key, &value);
    if (strcasecmp(section, kSection) == 0 && !is_known(key)) {
      output.Set(key, value);
    }
  }
  for (u32 i = 0; i < kSettingCount; i++) {
    u32 size = 0;
    if (std::memcmp(kSettings[i].variable(&size), defaults[i], size) == 0) {
      continue;
    }
    c8 text[24];
    kSettings[i].write(text, sizeof(text));
    output.Set(kSettings[i].key, text);
  }
  for (const CheatKey& cheat : kCheatKeys) {
    CheatCode* code = CheatCodeManager::GetInstance().Get(cheat.id);
    if (code != nullptr && code->IsEnabled()) output.Set(cheat.key, "1");
  }
  sys::File::CreateDirectory(u"sdmc:/sango-studio");
  output.Save(kPath);
}

s32 StudioFeatures::ResetAll() {
  // The service of the file system, as libctru gives it.
  srvInit();
  if (R_FAILED(fsInit())) return -1;
  FS_Archive card;
  if (R_FAILED(FSUSER_OpenArchive(&card, ARCHIVE_SDMC,
                                  fsMakePath(PATH_EMPTY, "")))) {
    fsExit();
    return -1;
  }
  static const char16_t kRoot[] = u"/sango-studio";
  Handle folder;
  s32 removed = 0;
  if (R_SUCCEEDED(FSUSER_OpenDirectory(
          &folder, card, fsMakePath(PATH_UTF16, kRoot)))) {
    // The names first: a folder that changes while it is read can skip lines.
    struct Item {
      char16_t path[0x120];
      bool is_directory;
    };
    static Item items[96];
    u32 count = 0;
    FS_DirectoryEntry entry;
    u32 read = 0;
    while (count < 96 && R_SUCCEEDED(FSDIR_Read(folder, &read, 1, &entry)) &&
           read == 1) {
      static const char16_t kPlugin[] = u"plugin";
      u32 length = 0;
      while (entry.name[length] != 0) length++;
      bool is_plugin = length == 6;
      for (u32 i = 0; is_plugin && i < 6; i++) {
        is_plugin = entry.name[i] == kPlugin[i];
      }
      // The files of the plugin (settings, logs) stay.
      if (is_plugin || length > 0x100) continue;
      u32 at = 0;
      for (const char16_t* c = kRoot; *c != 0; c++) items[count].path[at++] = *c;
      items[count].path[at++] = u'/';
      for (u32 i = 0; i < length; i++) items[count].path[at++] = entry.name[i];
      items[count].path[at] = 0;
      items[count].is_directory = (entry.attributes & FS_ATTRIBUTE_DIRECTORY) != 0;
      count++;
    }
    FSDIR_Close(folder);
    for (u32 i = 0; i < count; i++) {
      const FS_Path path = fsMakePath(PATH_UTF16, items[i].path);
      const Result result = items[i].is_directory
                                ? FSUSER_DeleteDirectoryRecursively(card, path)
                                : FSUSER_DeleteFile(card, path);
      if (R_SUCCEEDED(result)) removed++;
    }
  }
  FSUSER_CloseArchive(card);
  fsExit();

  // Without the file, every setting takes back the value of the game.
  Apply();
  return removed;
}

void StudioFeatures::Apply() {
  if (!is_default_known) {
    // The first call: the plugin still has the values of the game.
    for (u32 i = 0; i < kSettingCount; i++) {
      u32 size = 0;
      std::memcpy(defaults[i], kSettings[i].variable(&size), size);
    }
    is_default_known = true;
  }
  // Without the file, every setting takes back its value.
  const bool is_loaded = ini.Load(kPath);
  const auto line = [&](const c8* key) -> const c8* {
    return is_loaded ? ini.Get(kSection, key) : nullptr;
  };
  for (u32 i = 0; i < kSettingCount; i++) {
    const Setting& setting = kSettings[i];
    Original& original = originals[i];
    const c8* text = line(setting.key);
    if (text == nullptr && !original.is_kept) continue;
    u32 size = 0;
    void* variable = setting.variable(&size);
    if (text != nullptr) {
      if (!original.is_kept) {
        std::memcpy(original.bytes, variable, size);
        original.is_kept = true;
      }
      setting.set(text);
    } else {
      // The line left the file: the value from before comes back.
      std::memcpy(variable, original.bytes, size);
      original.is_kept = false;
    }
  }
  static CheatOriginal noclip;
  static CheatOriginal swarm;
  ApplyCheatCode(line("overworld.noclip"), CheatCodeId::kNoclip, noclip);
  ApplyCheatCode(line("overworld.swarm"), CheatCodeId::kSwarmMod, swarm);
#ifdef GAME_ORAS
  pokemon::ItemCustomizer::UpdateLimitPatch();
  // As the menu does after a change: a feature that is off stops what it did.
  overworld::PokemonFlight::Apply(nullptr);
  ui::AppStatus::Apply(nullptr);
  // The short intro changes choreography files: they are built again.
  battle::MoveChoreographies::Invalidate();
#endif
  // The free camera needs the application of the menu: at the start of the
  // game it would stay still, so the file never starts it.
  auto& camera = overworld::Camera::GetInstance();
  if (camera.overworld_state == overworld::CameraState::kFree) {
    camera.overworld_state = overworld::CameraState::kIdle;
  }
  // What the file gave is not a change to write again.
  saved_checksum = GetChecksum();
  pending_checksum = saved_checksum;
}
} // namespace core
