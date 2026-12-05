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
 * @file page_system.cc
 * @brief The menu pages of the System family.
 */

#include <cstdio>

#include "net/studio_link.h"
#include "ui/log.h"
#include "ui/main_application.h"
#include "core/crash_report.h"
#include "core/frame_trace.h"
#include "core/patch/game_speed.h"
#include "core/patch/studio_files.h"
#include "overworld/patch/studio_map.h"
#include "core/problems.h"
#include "ui/page/pages.h"
#include "ui/flag_watcher.h"
#include "ui/script_log.h"
#include "ui/tile_info.h"
#include "ui/performance_overlay.h"
#include "ui/patch/keyboard_patch.h"

namespace ui {
namespace {
// The lines of the log as UTF-8: the names of the entries of the log page.
constexpr u32 kLogLineLength = 96;
c8 log_lines[Log::GetLineCount()][kLogLineLength];
// The problems of the start as UTF-8.
c8 problem_lines[core::Problems::kMaxProblems][kLogLineLength];

// Converts a UTF-16 text into UTF-8.
void ToUtf8(const c16* text, c8* out, u32 size) {
  u32 length = 0;
  for (; *text != 0; text++) {
    const c16 c = *text;
    if (c < 0x80) {
      if (length + 2 > size) break;
      out[length++] = (c8)c;
    } else if (c < 0x800) {
      if (length + 3 > size) break;
      out[length++] = (c8)(0xC0 | (c >> 6));
      out[length++] = (c8)(0x80 | (c & 0x3F));
    } else {
      if (length + 4 > size) break;
      out[length++] = (c8)(0xE0 | (c >> 12));
      out[length++] = (c8)(0x80 | ((c >> 6) & 0x3F));
      out[length++] = (c8)(0x80 | (c & 0x3F));
    }
  }
  out[length] = '\0';
}
} // namespace

void LoadLogPage(MainApplication& app, void* args) {
  app.Add("Clear The Log", [](void*) {
       Log::Clear();
       MainApplication::GetInstance().Refresh();
     })
     .Add("Read Again", [](void*) { MainApplication::GetInstance().Refresh(); })
     .WithDescription("Shows the new messages of the log.")
     .AddSection("Messages (the newest last)");
  u32 count = 0;
  for (u32 i = 0; i < Log::GetLineCount(); i++) {
    const c16* line = Log::GetLine(i);
    if (line[0] == 0) continue;
    ToUtf8(line, log_lines[i], kLogLineLength);
    // The bottom screen shows the full line.
    app.Add(log_lines[i]).WithDescription(log_lines[i]);
    count++;
  }
  if (count == 0) app.Add("The log is empty.");
}

void LoadProblemsPage(MainApplication& app, void* args) {
  using core::Problems;
  app.AddSection("Problems Of The Start");
  const u32 count = Problems::GetCount();
  const u32 shown = count < Problems::kMaxProblems ? count
                                                   : Problems::kMaxProblems;
  for (u32 i = 0; i < shown; i++) {
    ToUtf8(Problems::Get(i), problem_lines[i], kLogLineLength);
    app.Add(problem_lines[i]).WithDescription(problem_lines[i]);
  }
  if (count > shown) {
    app.Add("More problems: see the log.")
       .WithDescription("The list keeps the first problems. The log of the "
                        "plugin has all of them.");
  }
  if (count == 0) app.Add("No problem.");
}

void LoadSystemPage(MainApplication& app, void* args) {
  auto& link = net::StudioLink::GetInstance();
  static c8 link_state[48];
  static c8 link_address[48];
  static c8 link_code[24];
  c8 address[24];
  link.FormatAddress(address, sizeof(address));
  snprintf(link_state, sizeof(link_state), "State: %s", link.GetStateText());
  snprintf(link_address, sizeof(link_address), "Address: %s", address);
  static c8 link_error[128];
  link.FormatError(link_error, sizeof(link_error));
  if (link.GetState() != net::StudioLink::State::kFailed && link.GetState() != net::StudioLink::State::kNoNetwork) link_error[0] = '\0';
  snprintf(link_code, sizeof(link_code), "Code: %06u", (unsigned)link.GetCode());
  app.AddSection("Sango Studio Link (Wi-Fi)")
     .Add("Studio Link", link.is_enabled)
     .WithDescription("Lets Sango Studio on your computer send its changes "
                      "to this console over Wi-Fi. Switch it on, then give "
                      "the address and the code below to the page Home of "
                      "Sango Studio. Use it on your own network only.")
     .Add("Read Again", [](void*) { MainApplication::GetInstance().Refresh(); })
     .WithDescription("Shows the state, the address and the code again.")
     .Add(link_state).WithDescription(link_state)
     .Add(link_address).WithDescription(link_address)
     .Add(link_code).WithDescription(link_code)
     .Add(link_error[0] ? link_error : "No error").WithDescription(link_error)
     .AddSection("Developer")
     .Add("Performance Overlay",
          PerformanceOverlay::GetInstance().is_enabled)
     .WithDescription("Shows the frames per second and the free memory at "
                      "the bottom of the top screen, when the menu is closed.")
     .Add("Flag Watcher", FlagWatcher::GetInstance().is_enabled)
     .WithDescription("Shows at the top-left of the top screen the event "
                      "flags and the script variables that change, for "
                      "about five seconds. Use it to see what a script "
                      "does.")
     .Add("Script Log", ScriptLog::GetInstance().is_enabled)
     .WithDescription("Shows at the top-right of the top screen the scripts "
                      "that start, with their number and their zone. When "
                      "the game stops on a script that does not exist, the "
                      "last line is its number.")
     .Add("Tile Info", TileInfo::GetInstance().is_enabled)
     .WithDescription("Shows at the bottom-left of the top screen the zone, "
                      "the tile, the event and the weather under the "
                      "player. Use it to work on the maps.")
     .Add("Studio Change Message",
          core::StudioFiles::GetInstance().show_change_message)
     .WithDescription("After a change in Sango Studio, the top screen shows "
                      "what the plugin read again.")
     .Add("Reload The Changed Map",
          overworld::StudioMap::GetInstance().is_enabled)
     .WithDescription("After a change of the current map in Sango Studio, the "
                      "map loads again at your next step.")
     .Add("Freeze The Game In The Menu",
          core::GameSpeed::GetInstance().freeze_in_menu)
     .WithDescription("The game stops while the menu is open (not in walk "
                      "mode). The menu then has all the time of the frame.")
     .Add("Free Keyboard", KeyboardPatch::GetInstance().is_enabled)
     .WithDescription("L and R turn the pages of all the characters in the "
                      "keyboard of the game, and it takes every word. It "
                      "applies the next time the keyboard opens.")
     .Add("Black Box (frame_trace.txt)", core::FrameTrace::is_enabled)
     .WithDescription("Writes the state of the menu and of the GPU to the SD "
                      "card three times each second, to find a crash. It can "
                      "make the game stutter: keep it off.")
     .Add("Crash Report (crash_report.txt)", core::CrashReport::is_enabled)
     .WithDescription("Keeps on the SD card the last scripts that started, "
                      "the zone, the process and the event. After a crash "
                      "or a freeze, read the file to see where it stopped.")
     .AddSection("Game Time");
  LoadGameTimePage(app, args);
}
} // namespace ui
