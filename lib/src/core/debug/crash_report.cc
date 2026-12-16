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
 * @file crash_report.cc
 * @brief The crash report. See core/debug/crash_report.h.
 */

#include "core/data_folder.h"
#include "core/debug/crash_report.h"

#include <stdio.h>
#include <string.h>

#include "core/native/event_manager.h"
#include "core/native/process_manager.h"
#include "core/utils.h"
#include "overworld/native/map_manager.h"
#include "system/native/file.h"
#include "ui/script_log.h"

namespace core {
bool CrashReport::is_enabled = false;

namespace {
const c16* const kPath = u"sdmc:/sango-studio/plugin/crash_report.txt";
/// The file always has this size: a new write replaces the old text.
constexpr u32 kFileSize = 512;
/// The frames between two reads of the state of the game.
constexpr u32 kReadInterval = 30;
constexpr u32 kScriptLines = 6;

u32 frame = 0;
u32 zone = 0xFFFFFFFF;
c8 process_name[48] = "";
c8 event_name[48] = "";
bool is_directory_made = false;

void Copy(c8* out, u32 size, const c8* text) {
  strncpy(out, text, size - 1);
  out[size - 1] = '\0';
}

void Write() {
  c8 text[kFileSize];
  int length = snprintf(text, sizeof(text),
                        "time: %lu s\nzone: %ld\nprocess: %s\nevent: %s\n"
                        "last scripts (number, zone):\n",
                        (unsigned long)(frame / 60),
                        zone == 0xFFFFFFFF ? -1L : (long)zone, process_name,
                        event_name);
  for (u32 back = 0; back < kScriptLines && length > 0; back++) {
    u16 script_zone;
    s32 script_id;
    if (!ui::ScriptLog::GetRecent(back, &script_zone, &script_id)) break;
    if ((u32)length >= kFileSize) break;
    length += snprintf(text + length, kFileSize - length, "%ld, %lu\n",
                       (long)script_id, (unsigned long)script_zone);
  }
  u32 used = length < 0 ? 0 : (u32)length;
  if (used >= kFileSize) used = kFileSize - 1;
  memset(text + used, ' ', kFileSize - used);
  text[kFileSize - 1] = '\n';

  if (!is_directory_made) {
    is_directory_made = true;
    core::MakeDataFolder();
  }
  sys::File file;
  file.Open(kPath);
  if (!file.IsOpen()) return;
  file.Write(text, kFileSize);
  file.Close();
}
} // namespace

void CrashReport::OnScriptStart() {
  if (is_enabled) Write();
}

void CrashReport::Update() {
  frame++;
  if (!is_enabled || frame % kReadInterval != 0) return;
  uptr vtable = 0;
  // Unmangle() returns the same buffer each time: copy the first name.
  c8 process[sizeof(process_name)];
  Copy(process, sizeof(process),
       Utils::Unmangle(ProcessManager::GetInstance().GetCurrentProcessName(
           vtable)));
  const c8* event = Utils::Unmangle(
      EventManager::GetInstance().GetCurrentEventName(vtable));
  u32 current_zone = 0xFFFFFFFF;
  if (ProcessManager::IsOverworldActive()) {
    current_zone = overworld::MapManager::GetInstance().GetMapId();
  }
  if (current_zone == zone && strcmp(process, process_name) == 0 &&
      strcmp(event, event_name) == 0) {
    return;
  }
  zone = current_zone;
  Copy(process_name, sizeof(process_name), process);
  Copy(event_name, sizeof(event_name), event);
  Write();
}
} // namespace core
