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
 * @file tile_info.cc
 * @brief Shows what is under the player on the top screen.
 *
 * The declarations are in ui/tile_info.h.
 */

#include "ui/tile_info.h"

#include "core/cheat_code_manager.h"
#include "core/native/process_manager.h"
#include "core/utils.h"
#include "overworld/native/map_manager.h"
#include "overworld/native/model_manager.h"
#include "overworld/native/weather_manager.h"
#include "overworld/native/world_layout.h"
#include "overworld/patch/tile_editor.h"
#include "overworld/patch/trigger_editor.h"
#include "system/native/graphics.h"
#include "ui/main_application.h"

namespace ui {
namespace {
using namespace overworld;

constexpr u32 kLineHeight = 13;
constexpr f32 kHeightWindow = 2.0f * WorldLayout::kUnitsPerTile;

bool Contains(s32 x, s32 z, s32 tile_x, s32 tile_z, s32 width, s32 depth) {
  return x >= tile_x && x < tile_x + width && z >= tile_z && z < tile_z + depth;
}

f32 Abs(f32 value) { return value < 0 ? -value : value; }

/// Writes the line of the event on the tile.
void DescribeEvent(c16* text, s32 x, s32 z, f32 ground) {
  const MapEventData* events = TriggerEditor::GetEvents();
  if (events == nullptr) {
    core::Utils::Format(text, u"Event: none");
    return;
  }
  for (u32 i = 0; i < TriggerEditor::GetSignCount(); i++) {
    const SignEvent* sign = TriggerEditor::GetSign(i);
    if (Abs(static_cast<f32>(sign->tiles.height) - ground) >= kHeightWindow ||
        !Contains(x, z, sign->tiles.tile_x, sign->tiles.tile_z,
                  sign->tiles.width, sign->tiles.depth)) {
      continue;
    }
    core::Utils::Format(text, u"Event: sign %lu", (unsigned long)sign->id);
    return;
  }
  for (u32 i = 0; i < TriggerEditor::GetTriggerCount(); i++) {
    const TriggerEvent* trigger = TriggerEditor::GetTrigger(i);
    if (Abs(static_cast<f32>(trigger->tiles.height) - ground) >=
            kHeightWindow ||
        !Contains(x, z, trigger->tiles.tile_x, trigger->tiles.tile_z,
                  trigger->tiles.width, trigger->tiles.depth)) {
      continue;
    }
    core::Utils::Format(text, u"Event: trigger %lu", (unsigned long)trigger->id);
    return;
  }
  const s32 unit = static_cast<s32>(WorldLayout::kUnitsPerTile);
  for (u32 i = 0; i < TriggerEditor::GetWarpCount(); i++) {
    const WarpEvent* warp = TriggerEditor::GetWarp(i);
    if (warp->position_kind != 0) continue;
    const s32 width = (warp->world.width + unit - 1) / unit;
    const s32 depth = (warp->world.depth + unit - 1) / unit;
    if (Abs(static_cast<f32>(warp->world.y) - ground) >= kHeightWindow ||
        !Contains(x, z, warp->world.x / unit, warp->world.z / unit,
                  width < 1 ? 1 : width, depth < 1 ? 1 : depth)) {
      continue;
    }
    core::Utils::Format(text, u"Event: warp to zone %lu",
                        (unsigned long)warp->map_id);
    return;
  }
  core::Utils::Format(text, u"Event: none");
}
} // namespace

void TileInfo::DrawTop() {
#ifndef GAME_ORAS
  return;
#else
  if (!GetInstance().is_enabled) return;
  if (!core::ProcessManager::IsOverworldActive()) return;
  auto& menu = MainApplication::GetInstance();
  if (menu.IsOpened()) return;

  auto& player = ModelManager::GetInstance().GetPlayer();
  const s32 x = static_cast<s32>(player.map_pos.coords.x);
  const s32 z = static_cast<s32>(player.map_pos.coords.z);
  const f32 ground = player.world_pos.coords.y;

  c16 lines[4][64];
  core::Utils::Format(lines[0], u"Zone %lu  tile %ld, %ld  height %ld",
                      (unsigned long)MapManager::GetInstance().GetMapId(),
                      (long)x, (long)z, (long)ground);

  TileEditor::Block blocks[TileEditor::kMaxBlocks];
  const u32 count = TileEditor::CollectBlocks(blocks, TileEditor::kMaxBlocks);
  Tile tile;
  if (!TileEditor::Read(blocks, count, x, z, &tile)) {
    core::Utils::Format(lines[1], u"Tile: unknown");
  } else if (tile.is_impassable) {
    core::Utils::Format(lines[1], u"Tile: wall");
  } else if (tile.is_water) {
    core::Utils::Format(lines[1], u"Tile: water");
  } else if (tile.permits_encounters) {
    core::Utils::Format(lines[1], u"Tile: grass (encounters)");
  } else {
    core::Utils::Format(lines[1], u"Tile: plain");
  }
  DescribeEvent(lines[2], x, z, ground);
  static const char16_t* const kWeathers[10] = {
      u"Weather: sunny",   u"Weather: rain",   u"Weather: thunderstorm",
      u"Weather: fog",     u"Weather: ash",    u"Weather: sandstorm",
      u"Weather: clouds",  u"Weather: storm",  u"Weather: drought",
      u"Weather: none"};
  const u32 weather =
      static_cast<u32>(WeatherManager::GetInstance().GetCurrentWeather());
  core::Utils::Format(lines[3], kWeathers[weather < 10 ? weather : 9]);

  sys::Graphics::DrawRect(0, 240 - 4 * kLineHeight - 5, 250,
                          4 * kLineHeight + 5, Color(0, 0, 0, 0.6f));
  sys::Graphics::SetTextScale(0.45f, 0.45f);
  for (u32 i = 0; i < 4; i++) {
    sys::Graphics::DrawText(4, (240 - 4 * kLineHeight - 5) * 16 / 15 + 2 + kLineHeight * i,
                            lines[i], Color(1, 1, 1, 1));
  }
#endif
}

void TileInfo::DrawNoclip() {
  core::CheatCode* noclip =
      core::CheatCodeManager::GetInstance().Get(CheatCodeId::kNoclip);
  if (noclip == nullptr || !noclip->IsEnabled()) return;
  if (!core::ProcessManager::IsOverworldActive()) return;
  if (MainApplication::GetInstance().IsOpened()) return;

  auto& player = overworld::ModelManager::GetInstance().GetPlayer();
  c16 lines[3][32];
  core::Utils::Format(lines[0], u"Tile X: %ld",
                      (long)static_cast<s32>(player.map_pos.coords.x));
  core::Utils::Format(lines[1], u"Tile Z: %ld",
                      (long)static_cast<s32>(player.map_pos.coords.z));
  core::Utils::Format(lines[2], u"Height: %ld",
                      (long)player.world_pos.coords.y);
  sys::Graphics::DrawRect(0, 0, 62, 3 * kLineHeight + 5, Color(0, 0, 0, 0.6f));
  sys::Graphics::SetTextScale(0.45f, 0.45f);
  for (u32 i = 0; i < 3; i++) {
    sys::Graphics::DrawText(4, 2 + kLineHeight * i, lines[i],
                            Color(1, 1, 1, 1));
  }
}
} // namespace ui
