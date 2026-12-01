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
 * @file studio_map.cc
 * @brief Loads the current map again when Sango Studio changes its file.
 *
 * The declarations are in overworld/patch/studio_map.h.
 */

#include "overworld/patch/studio_map.h"

#include "core/native/process_manager.h"
#include "core/utils.h"
#include "overworld/native/map_manager.h"
#include "overworld/native/model_manager.h"
#include "system/native/file.h"

namespace overworld {

u32 StudioMap::Hash(u32 map) {
  c16 path[64];
  core::Utils::Format(path, u"sdmc:/sango-studio/overworld/zone/%lu.bin", map);
  sys::File file;
  file.Open(path, sys::File::kRead);
  if (!file.IsOpen()) return 0;
  // The FNV-1a hash of the bytes of the file.
  u32 hash = 2166136261u;
  u8 part[512];
  while (true) {
    const s32 read = file.Read(part, sizeof(part));
    if (read <= 0) break;
    for (s32 i = 0; i < read; i++) hash = (hash ^ part[i]) * 16777619u;
    if (static_cast<u32>(read) < sizeof(part)) break;
  }
  file.Close();
  return hash;
}

void StudioMap::Update() {
#ifdef GAME_ORAS
  StudioMap& self = GetInstance();
  if (!self.is_enabled) {
    self.map_ = kNone;
    return;
  }
  // In a battle or a menu, a change waits.
  if (!core::ProcessManager::IsOverworldActive()) return;
  MapManager* manager = MapManager::GetInstanceOrNull();
  if (manager == nullptr || manager->GetNextMapId() != MapManager::kNoMap) {
    return;
  }
  const u32 map = manager->GetMapId();
  if (map != self.map_) {
    // The game just loaded this map: it has the file of now.
    self.map_ = map;
    self.hash_ = Hash(map);
    self.is_waiting_ = false;
    return;
  }
  if (!self.is_waiting_) return;
  const Position& position = ModelManager::GetInstance().GetPlayer().world_pos;
  if (!self.has_place_) {
    self.place_x_ = position.coords.x;
    self.place_z_ = position.coords.z;
    self.has_place_ = true;
    return;
  }
  if (position.coords.x == self.place_x_ &&
      position.coords.z == self.place_z_) {
    return;
  }
  self.is_waiting_ = false;
  MapManager::ChangeMap(manager->GetMap(), position, Facing::kUp, true, false);
#endif
}

void StudioMap::OnStudioChange() {
  StudioMap& self = GetInstance();
  if (!self.is_enabled || self.map_ == kNone) return;
  const u32 hash = Hash(self.map_);
  if (hash == self.hash_) return;
  self.hash_ = hash;
  self.is_waiting_ = true;
  self.has_place_ = false;
}

} // namespace overworld
