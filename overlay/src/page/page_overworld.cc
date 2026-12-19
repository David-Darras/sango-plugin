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
 * @file page_overworld.cc
 * @brief The menu pages of the Overworld family.
 */

#include <cmath>

#include "core/native/data_manager.h"
#include "core/native/process_manager.h"
#include "overworld/native/encounter_state.h"
#include "overworld/native/map_manager.h"
#include "overworld/native/model_manager.h"
#include "overworld/native/prop_model_manager.h"
#include "studio/map.h"
#include "overworld/native/weather_manager.h"
#include "overworld/native/world_layout.h"
#include "overworld/patch/files/day_care.h"
#include "overworld/patch/overworld.h"
#include "overworld/patch/wild/wild_encounter.h"
#include "overworld/patch/player/healer_follower.h"
#include "overworld/patch/map/map_character.h"
#include "overworld/patch/map/map_data_loader.h"
#include "overworld/patch/map/map_graft.h"
#include "overworld/constant/decoration.h"
#include "overworld/patch/map/placed_decorations.h"
#include "overworld/patch/map/tile_editor.h"
#include "overworld/patch/weather/weather_override.h"
#include "overworld/patch/weather/weather_states.h"
#include "overworld/patch/map/world_overlay.h"
#include "pokemon/patch/model/model_loader.h"
#include "core/patch/time_override.h"
#include "overworld/native/hidden_item.h"
#include "renderer/native/h3d_shader_model.h"
#include "system/native/sound.h"
#include "ui/log.h"
#include "core/patch/audio/music_lock.h"
#include "ui/main_application.h"
#include "ui/page/enum_names.h"
#include "ui/page/page_common.h"
#include "ui/page/pages.h"
#include "ui/tile_editor_application.h"
#include "overworld/address.h"

namespace ui {
#include "overworld/data/tile.inc"
#include "overworld/data/decoration_names.inc"

#ifdef GAME_XY
static u8 forced_weather = 0;

static void ApplyForcedWeather(void*) {
  overworld::WeatherManager::GetInstance().ForceWeather(
      static_cast<overworld::Weather>(forced_weather),
      core::DataManager::GetInstance().GetSeason());
}

#endif

void LoadWeatherPage(MainApplication& app, void* args) {
#ifdef GAME_XY
  static const c8* WEATHERS[] = {
      "Sunny", "Sunny 2", "Sunny 3", "Sunny 4",
      "Sunny 5", "Sunny 6", "Sunny 7",
      "Sunny 8", "Sunny 9", "Sunny 10",
      "Sunny 11", "Sunny 12", "Sunny 13",
      "Cloudy", "Light Rain", "Rain", "Heavy Rain", "Light Snow", "Snow",
      "Heavy Snow", "Snowstorm", "Diamond Dust", "Sunny Wind", "None"
  };
#else
  static const c8* WEATHERS[] = {
      "Sunny", "Rainy", "Thunderstorm", "Misty", "Ash", "Sandstorm",
      "Cloudy", "Stormy", "Dry", "None"
  };
#endif

  auto& ctx = overworld::WeatherOverride::GetInstance();

  if (core::ProcessManager::IsOverworldActive()) {
    auto& manager = overworld::WeatherManager::GetInstance();
#ifdef GAME_XY
    forced_weather = static_cast<u8>(manager.GetCurrentWeather());
    app.OnChange(ApplyForcedWeather)
       .Add("Weather", forced_weather)
       .WithArray(WEATHERS, SIZE(WEATHERS))
       .WithBounds(0, SIZE(WEATHERS) - 1);
#else
    app.Add("Current Weather", manager.GetRequestedWeather())
       .WithArray(WEATHERS, SIZE(WEATHERS))
       .WithBounds(0, SIZE(WEATHERS) - 1);
#endif
  }

  app.AddSection("Options")
     .Add("Keep Weather Indoors", ctx.keep_weather_indoors)
     .Add("Ignore Zone Weather", ctx.ignore_zone_weather)
     .Add("Changing Weather", overworld::WeatherStates::GetInstance().is_enabled);
}

static void SetTimeOfDay(u8 hour) {
  auto& ctx = core::TimeOverride::GetInstance();
  ctx.is_enabled = true;
  ctx.hour = hour;
  ctx.minute = 0;
}

void LoadTimeOfDayPage(MainApplication& app, void* args) {
  auto& ctx = core::TimeOverride::GetInstance();

  app.AddSection("Time")
     .Add("Override Time", ctx.is_enabled)
     .Add("Hour", ctx.hour)
     .WithBounds(0, 23)
     .Add("Minute", ctx.minute)
     .WithBounds(0, 59)
     .AddSection("Quick Times")
     .Add("Morning (7:00)", [](void*) { SetTimeOfDay(7); })
     .Add("Day (12:00)", [](void*) { SetTimeOfDay(12); })
     .Add("Evening (18:00)", [](void*) { SetTimeOfDay(18); })
     .Add("Night (22:00)", [](void*) { SetTimeOfDay(22); })
     .Add("Midnight (0:00)", [](void*) { SetTimeOfDay(0); });
}

void LoadOverworldEncounterPage(MainApplication& app, void* args) {
  if (app.CheckProcess(overworld::address::kVtable)) return;

  auto& state = overworld::EncounterState::GetInstance();

  app.Add("Contact Encounters",
          overworld::MapDataLoader::GetInstance().is_contact_enabled)
     .AddSection("Current State")
     .Add("Walk Count", state.walk_count)
     .Add("Encounter Rate", state.encounter_rate)
     .Add("Fishing Chain", state.fishing_chain_count);
}

void LoadPropModelPage(MainApplication& app, void* args) {
  if (app.CheckProcess(overworld::address::kVtable)) return;
  auto& manager = overworld::PropModelManager::GetInstance();
  if (manager.count == 0) {
    app.Add("There is no prop on this map.");
    return;
  }

  static const char* PROP_SOUND_EFFECTS[] = {
      "None",
      "Normal Door",
      "Push Door",
      "Double Door",
      "Automatic Door",
      "Pokémon Center",
      "Big Double Door",
      "Temple Door",
      "Metal Door",
      "Elite Four Door"
  };

  static u32 choice = 0;

  if (choice >= manager.count) choice = 0;
  app.Add("Prop", choice)
     .WithBounds(0, manager.count - 1)
     .WithRefresh();

  auto& prop = manager.prop_models[choice];
  if (!prop.is_initialized) return;

  auto* shader = manager.prop_models[choice].shader;

  app.Add("Is Visible", shader->_0[0xE4])
     .WithBounds(0, 1)
     .Add("Sound Effect", prop.sound_effect)
     .WithArray(PROP_SOUND_EFFECTS, SIZE(PROP_SOUND_EFFECTS))
     .AddSection("Scale")
     .Add("Scale X", shader->scale.x)
     .WithFactor(0.2f)
     .Add("Scale Y", shader->scale.y)
     .WithFactor(0.2f)
     .Add("Scale Z", shader->scale.z)
     .WithFactor(0.2f)
     .AddSection("Rotation")
     .Add("Rotation X", shader->rotation.x)
     .WithFactor(M_PI / 12.0f)
     .Add("Rotation Y", shader->rotation.y)
     .WithFactor(M_PI / 12.0f)
     .Add("Rotation Z", shader->rotation.z)
     .WithFactor(M_PI / 12.0f)
     .AddSection("Position")
     .Add("Position X", shader->position.x)
     .Add("Position Y", shader->position.y)
     .Add("Position Z", shader->position.z);
}

void LoadWorldLayoutPage(MainApplication& app, void* args) {
  app.Folded();
  using overworld::WorldLayout;
  if (app.CheckProcess(overworld::address::kVtable)) return;

  static const c8* GRAFT_NAMES[overworld::MapGraft::kMaxRequests] = {
      "Graft 0", "Graft 1", "Graft 2", "Graft 3",
      "Graft 4", "Graft 5", "Graft 6", "Graft 7"
  };
  static const c8* LINK_NAMES[overworld::MapGraft::kMaxLinks] = {
      "Link 0", "Link 1", "Link 2", "Link 3",
      "Link 4", "Link 5", "Link 6", "Link 7"
  };

  auto& layout = WorldLayout::GetInstance();
  auto& graft = overworld::MapGraft::GetInstance();

  app.AddSection("Layout")
     .Add("Layout ID", layout.id)
     .Add("No Grafts", graft.is_disabled)
     .Add("Graft Logging", graft.is_logging_enabled)
     .Add("Character Logging",
          overworld::MapCharacter::GetInstance().is_logging_enabled)
     .Add("Apply Grafts (Reload Map)", RefreshMap);

  app.AddSection("Tile Editor");
#ifdef SANGO_INGAME_EDITORS
  app.Add("Tile Editor", [](void*) { TileEditorApplication::Open(); });
#endif
  app.Add("Ignore Tile Edits", overworld::TileEditor::GetInstance().is_disabled)
     .Add("Save Tile Edits", [](void*) { overworld::TileEditor::Save(); })
     .Add("Clear Tile Edits",
          [](void*) { overworld::TileEditor::ClearEdits(); })
     .WithConfirm()
     .WithDescription("Removes all the tile edits. Hold {A} to confirm.");

  for (u32 i = 0; i < overworld::MapGraft::GetCount(); i++) {
    auto& request = overworld::MapGraft::GetRequest(i);
    auto& result = overworld::MapGraft::GetResult(i);
    app.AddSection(GRAFT_NAMES[i])
       .Add("Is Applied", result.is_applied)
       .WithReadOnly()
       .Add("Anchor Map", request.anchor)
       .WithArray(kMapNames, GetMapNameCount())
       .Add("Side", request.side)
       .WithArray(kSideNames, SIZE(kSideNames))
       .Add("Grafted Map", request.map)
       .WithArray(kMapNames, GetMapNameCount())
       .Add("Shift (blocks)", request.shift)
       .WithMin(-31)
       .WithMax(31)
       .Add("Offset X (blocks)", result.offset_x)
       .Add("Offset Z (blocks)", result.offset_z);
  }

  for (u32 i = 0; i < overworld::MapGraft::GetLinkCount(); i++) {
    auto& link = overworld::MapGraft::GetLink(i);
    app.AddSection(LINK_NAMES[i])
       .Add("Leaving Map", link.from)
       .WithArray(kMapNames, GetMapNameCount())
       .Add("Through Side", link.side)
       .WithArray(kSideNames, SIZE(kSideNames))
       .Add("Lands On Map", link.to)
       .WithArray(kMapNames, GetMapNameCount())
       .Add("Tile X", link.tile_x)
       .WithBounds(0, WorldLayout::kMaxWidth * WorldLayout::kTilesPerBlockSide)
       .Add("Tile Z", link.tile_z)
       .WithBounds(
           0, WorldLayout::kMaxHeight * WorldLayout::kTilesPerBlockSide);
  }
}

namespace {
overworld::DecorationId selected_decoration =
    overworld::DecorationId::kSmallDesk;

void PlaceSelectedDecoration(void*) {
  overworld::PlacedDecorations::AddInFrontOfPlayer(selected_decoration, false);
}

void ClearDecorations(void*) { overworld::PlacedDecorations::Clear(); }
} // namespace

static void LoadDecorationPage(MainApplication& app, void* args) {
  app.Add("Decoration", selected_decoration)
     .WithArray(DECORATION_NAMES, SIZE(DECORATION_NAMES))
     .Add("Place In Front Of Player", PlaceSelectedDecoration)
     .Add("Remove All", ClearDecorations)
     .WithConfirm()
     .WithDescription("Removes all the decorations that the menu placed. "
         "Hold {A} to confirm.");
}

void LoadHiddenItemPage(MainApplication& app, void* args) {
  if (app.CheckProcess(overworld::address::kVtable)) return;

  static u32 hidden_item_index = 0;

  app.Add("Hidden Item", hidden_item_index)
     .WithBounds(0, overworld::HiddenItem::kCount - 1)
     .WithRefresh();

  auto& hidden_item = overworld::HiddenItem::GetInstance(hidden_item_index);

  app.AddSection("Item")
     .AddItem("Item", hidden_item.item_id)
     .Add("UID", hidden_item.uid)
     .AddSection("Place")
     .Add("Tile X", hidden_item.tile_x)
     .Add("Tile Z", hidden_item.tile_z)
     .Add("Height", hidden_item.height)
     .Add("Map ID", hidden_item.map_id)
     .WithArray(kMapNames, GetMapNameCount())
     .AddSection("Respawn")
     .Add("Respawn Rate", &hidden_item.flags, 0, 7)
     .WithBounds(0, 127)
     .Add("Initially Placed", &hidden_item.flags, 7, 1);
}

void LoadRandomHiddenItemPage(MainApplication& app, void* args) {
  app.Folded();
  if (app.CheckProcess(overworld::address::kVtable)) return;

  static u32 random_hidden_item_index = 0;

  app.Add("Random Hidden Item", random_hidden_item_index)
     .WithBounds(0, overworld::RandomHiddenItem::kCount - 1)
     .WithRefresh();

  auto& random_item = overworld::RandomHiddenItem::GetInstance(
      random_hidden_item_index);

  app.AddSection("Place")
     .Add("Map ID", random_item.map_id)
     .WithArray(kMapNames, GetMapNameCount())
     .Add("UID", &random_item.flags, 0, 15)
     .Add("Is Mirage Spot", &random_item.flags, 15, 1)
     .Add("Tile X", random_item.tile_x)
     .Add("Tile Z", random_item.tile_z)
     .Add("Height", random_item.height)
     .AddSection("Possible Items")
     .AddItem("Item ID 0", random_item.item_id[0])
     .AddItem("Item ID 1", random_item.item_id[1])
     .AddItem("Item ID 2", random_item.item_id[2])
     .AddItem("Item ID 3", random_item.item_id[3])
     .AddItem("Item ID 4", random_item.item_id[4])
     .AddItem("Item ID 5", random_item.item_id[5]);
}

#ifdef GAME_ORAS
static void LoadWorldOverlayPage(MainApplication& app, void* args) {
  app.Folded();
  static const c8* PIVOTS[] = {"Turned (3DS)", "Not Turned"};
  auto& overlay = overworld::WorldOverlay::GetInstance();

  app.Add("Enabled", overlay.is_enabled)
     .WithDescription("Shows marks on the map when the menu is closed. Turn "
         "on the Legend to see the colors.")
     .AddSection("Tiles")
     .Add("Hide Walls, Water, Wild Pokémon", overlay.hide_tiles)
     .WithDescription("Red: wall. Blue: water. Green: wild Pokémon.")
     .Add("Blocks Trainers", overlay.show_trainer_blockers)
     .WithDescription("Orange: the tile blocks the trainers.")
     .Add("Decoration Spots", overlay.show_decoration_spots)
     .WithDescription("Purple: a decoration can stand on the tile.")
     .Add("Plain Tiles", overlay.show_plain_tiles)
     .Add("Fill In Perspective", overlay.fill_tiles)
     .Add("Radius (tiles)", overlay.radius)
     .WithBounds(1, overworld::WorldOverlay::kMaxRadius)
     .Add("Opacity (%)", overlay.opacity)
     .WithBounds(10, 100)
     .AddSection("Events")
     .Add("Hide Signs", overlay.hide_signs)
     .WithDescription("Cyan: the zone where {A} starts a script.")
     .Add("Hide Triggers", overlay.hide_triggers)
     .WithDescription("Magenta: a script starts when you walk in. Pink: when "
         "you push against the zone.")
     .Add("Hide Warps", overlay.hide_warps)
     .WithDescription("Lime: the zones that change the map.")
     .Add("Hide Hidden Items", overlay.hide_hidden_items)
     .WithDescription("A yellow mark on each hidden item of the map.")
     .Add("Script Numbers", overlay.show_script_numbers)
     .AddSection("Characters")
     .Add("Hide Characters", overlay.hide_characters)
     .WithDescription("A square on each character. Orange: a trainer. Blue: "
         "another character.")
     .Add("Hide Trainer Sight", overlay.hide_trainer_sight)
     .WithDescription("Orange tiles: where the trainer sees the player. The "
         "line stops at the first wall.")
     .AddSection("Display")
     .Add("Player", overlay.show_player)
     .WithDescription("A white mark on the player. If it is not on the "
         "player, change Screen Pivot.")
     .Add("Legend", overlay.show_legend)
     .AddSection("State")
     .Add("Frames With A Camera", overlay.camera_frames)
     .WithReadOnly()
     .WithDescription("0 or not increasing: the overlay does not find the "
         "camera of the overworld.")
     .Add("Marks Of The Last Frame", overlay.marks_drawn)
     .WithReadOnly()
     .WithDescription("0 with a camera: the points are out of the screen "
         "(try the other Screen Pivot).")
     .Add("Strips Of The Last Frame", overlay.strips_drawn)
     .WithReadOnly()
     .WithDescription("The thin rectangles that fill the tiles. Many strips "
         "slow the game: lower the radius.")
     .Add("Scene Draws Seen", overlay.draws_seen)
     .WithReadOnly()
     .WithDescription("How many times the game drew a scene since the start. "
         "0: the hooks of the overlay are not called.")
     .Add("Top Cameras Found", overlay.cameras_found)
     .WithReadOnly()
     .WithDescription("The cameras with the shape of the top screen. 0 with "
         "draws: the overlay refuses all the cameras.")
     .Add("Cameras Refused", overlay.cameras_refused)
     .WithReadOnly()
     .AddSection("Advanced")
     .Add("Screen Pivot", overlay.pivot)
     .WithArray(PIVOTS, SIZE(PIVOTS));
}
#endif

namespace {
u32 target_map = 0;
// The destination in tiles, like the place of the player (Tile X, Tile Z,
// Height).
Vec3 target_tile = Vec3(20.0f, 0.0f, 20.0f);
// A tile is 18 x 18 units in the world; the step of the height is 9 units.
constexpr f32 kUnitsPerTile = 18.0f;
constexpr f32 kUnitsPerHeight = 9.0f;
bool is_target_set = false;

// Takes the map and the place of the player as the destination.
void TakeCurrentPlace() {
  target_map = static_cast<u32>(overworld::MapManager::GetInstance().GetMap());
  target_tile =
      overworld::ModelManager::GetInstance().GetPlayer().map_pos.coords;
}

// The entry "Use My Place": the page builds itself again with the new values.
void UseCurrentPlace(void*) {
  TakeCurrentPlace();
  MainApplication::GetInstance().Refresh();
}

// Sends the player to a place of a map. The position is in world units.
// Keeps the other fields of the position of the player (scale, rotation) and
// changes only the coordinates.
void GoTo(u32 map, f32 x, f32 y, f32 z) {
  auto& main_app = MainApplication::GetInstance();
  if (main_app.CheckProcess(overworld::address::kVtable)) return;

  overworld::Position position =
      overworld::ModelManager::GetInstance().GetPlayer().world_pos;
  position.coords.x = x;
  position.coords.y = y;
  position.coords.z = z;
  overworld::MapManager::ChangeMap(static_cast<overworld::MapId>(map),
                                   position, overworld::Facing::kUp, false,
                                   false);
  main_app.ForceClose();
}

// Sends the player to the destination. The game wants the world: the center
// of the tile, in units.
void Teleport(void*) {
  GoTo(target_map, (target_tile.x + 0.5f) * kUnitsPerTile,
       target_tile.y * kUnitsPerHeight, (target_tile.z + 0.5f) * kUnitsPerTile);
}

#ifndef GAME_XY
// The towns and the cities where Fly lands: the maps of the game that are
// numbered 6 to 22, and the Battle Resort. The place is the one that the game
// uses for Fly: it is in the settings of the map.
constexpr u16 kFlySpotMaps[] = {6,  7,  8,  9,  10, 11, 12, 13, 14,
                                15, 16, 17, 18, 19, 20, 21, 22, 210};
const c8* fly_spot_names[SIZE(kFlySpotMaps)];
u32 fly_spot = 0;

void GoToFlySpot(void*) {
  const overworld::MapSettings* table =
      overworld::MapGraft::GetSettingsTable();
  if (table == nullptr) return;
  const u16 map = kFlySpotMaps[fly_spot];
  const overworld::MapSettings& settings = table[map];
  GoTo(map, static_cast<f32>(settings.fly_x), static_cast<f32>(settings.fly_y),
       static_cast<f32>(settings.fly_z));
}

// The routes: the maps of the game that are numbered 23 to 63 (Route 101 to
// Route 134, some routes have two or three maps).
constexpr u16 kRouteFirstMap = 23;
constexpr u16 kRouteMapCount = 41;
const c8* route_names[kRouteMapCount];
u32 route_spot = 0;

// A route has no town place to land: the code takes the Fly place of the map
// when it has one, and the start place of the map if not.
void GoToRoute(void*) {
  const overworld::MapSettings* table =
      overworld::MapGraft::GetSettingsTable();
  if (table == nullptr) return;
  const u16 map = kRouteFirstMap + static_cast<u16>(route_spot);
  const overworld::MapSettings& settings = table[map];
  if (settings.fly_x != 0 || settings.fly_y != 0 || settings.fly_z != 0) {
    GoTo(map, static_cast<f32>(settings.fly_x),
         static_cast<f32>(settings.fly_y), static_cast<f32>(settings.fly_z));
  } else if (settings.start_x != 0 || settings.start_y != 0 ||
             settings.start_z != 0) {
    GoTo(map, static_cast<f32>(settings.start_x),
         static_cast<f32>(settings.start_y),
         static_cast<f32>(settings.start_z));
  } else {
    ui::Log::Print(u"map %u has no place to land: use Map, Tile X and Tile Z",
                   static_cast<u32>(map));
  }
}
#endif
} // namespace

void LoadLocationPage(MainApplication& app, void* args) {
  if (app.CheckProcess(overworld::address::kVtable)) return;

  // The first time, the destination is the place of the player.
  if (!is_target_set) {
    is_target_set = true;
    // Not UseCurrentPlace(): a Refresh() inside the loading of the page would
    // load the page a second time, and the page would have all its entries
    // twice.
    TakeCurrentPlace();
  }

  auto& map_manager = overworld::MapManager::GetInstance();
  auto& player = overworld::ModelManager::GetInstance().GetPlayer();

  app.AddSection("Teleport To");
#ifndef GAME_XY
  for (u32 i = 0; i < SIZE(kFlySpotMaps); i++) {
    fly_spot_names[i] = kMapNames[kFlySpotMaps[i]];
  }
  app.Add("Fly Spot", fly_spot)
     .WithArray(fly_spot_names, SIZE(fly_spot_names))
     .Add("Go To Fly Spot", GoToFlySpot)
     .WithDescription("Goes to the place where Fly lands in the town.");
  for (u32 i = 0; i < kRouteMapCount; i++) {
    route_names[i] = kMapNames[kRouteFirstMap + i];
  }
  app.Add("Route", route_spot)
     .WithArray(route_names, SIZE(route_names))
     .Add("Go To Route", GoToRoute)
     .WithDescription("Goes to the start place of the route. If the map has "
         "no such place, use Map, Tile X and Tile Z below.");
#endif
  app.Add("Map", target_map)
     .WithArray(kMapNames, GetMapNameCount())
     .Add("Tile X", target_tile.x)
     .Add("Tile Z", target_tile.z)
     .Add("Height", target_tile.y)
     .Add("Use My Place", UseCurrentPlace)
     .Add("Teleport", Teleport)
     .WithDescription("Goes to the map and to the tile above.");
  app.AddSection("Current Place")
     .Add("Reload Map", RefreshMap)
     .Add("Map", map_manager.GetMapId())
     .WithArray(kMapNames, GetMapNameCount())
     .WithReadOnly()
     .Add("Map ID", map_manager.GetMapId())
     .WithReadOnly()
     .Add("Tile X", player.map_pos.coords.x)
     .WithReadOnly()
     .Add("Tile Z", player.map_pos.coords.z)
     .WithReadOnly()
     .Add("Height", player.map_pos.coords.y)
     .WithReadOnly()
     .Add("World X", player.world_pos.coords.x)
     .WithReadOnly()
     .Add("World Z", player.world_pos.coords.z)
     .WithReadOnly()
     .Add("World Height", player.world_pos.coords.y)
     .WithReadOnly()
     .WithDescription("The position of the player in world units. A block "
         "has 720 x 720 units.");
}

// The first circle follows the drawing of the screens: the top, then
// clockwise. The editors of the characters, the props, the hidden items and
// the layout of the maps are in Sango Studio: the menu does not show them.
void LoadOverworldPage(MainApplication& app, void* args) {
  if (app.CheckProcess(overworld::address::kVtable)) return;

  app.AsPie()
     .Add("Location", LoadLocationPage)
     .Add("Weather", LoadWeatherPage)
     .Add("Time of Day", LoadTimeOfDayPage)
     .Add("Camera", LoadOverworldCameraPage)
     .Add("Field Moves", LoadOverworldFieldMovePage)
     .Add("Encounters", LoadOverworldEncounterPage)
     .Add("Berry Trees", LoadSaveDataBerryTreePage)
     .Add("Applications", LoadAppPage);
}

// The objects of the current map and its layout.
void LoadMapObjectsPage(MainApplication& app, void* args) {
  if (app.CheckProcess(overworld::address::kVtable)) return;

  app.AsPie()
     .Add("Decorations", LoadDecorationPage)
     .Add("Props", LoadPropModelPage)
     .Add("Hidden Items", LoadHiddenItemPage)
     .Add("Random Hidden Items", LoadRandomHiddenItemPage)
#ifdef GAME_ORAS
     .Add("World Overlay", LoadWorldOverlayPage)
#endif
     .Add("World Layout", LoadWorldLayoutPage);
}
} // namespace ui