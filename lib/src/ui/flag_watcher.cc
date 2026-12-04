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
 * @file flag_watcher.cc
 * @brief Shows the event flags and the script variables that change, on the
 *        top screen.
 *
 * The declarations are in ui/flag_watcher.h.
 */

#include "ui/flag_watcher.h"

#include <cstring>

#include "core/utils.h"
#include "savedata/native/event_table.h"
#include "savedata/native/savedata.h"
#include "system/native/graphics.h"
#include "ui/main_application.h"

namespace ui {
namespace {
/// The block of the save data that holds the flags and the variables.
constexpr u32 kEventBlock = 19;
/// The script number of the first variable: the scripts write a variable as
/// this number plus its place.
constexpr u16 kFirstVariableNumber = 0x4000;
/// More changes than this in one frame are a load of the save, not a script.
constexpr u32 kLoadChangeCount = 40;
constexpr u32 kLineHeight = 13;
} // namespace

void FlagWatcher::Report(bool is_flag, u16 number, u16 old_value,
                         u16 new_value) {
  // The same flag or variable: update its line.
  for (u32 i = 0; i < line_count_; i++) {
    if (lines_[i].is_flag == is_flag && lines_[i].number == number) {
      // Keep the first value of the line: it shows from where it came.
      lines_[i].new_value = new_value;
      lines_[i].frame = frame_;
      return;
    }
  }
  if (line_count_ == kMaxLines) {
    // The oldest line goes away.
    for (u32 i = 1; i < kMaxLines; i++) lines_[i - 1] = lines_[i];
    line_count_--;
  }
  lines_[line_count_++] = {is_flag, number, old_value, new_value, frame_};
}

void FlagWatcher::Compare() {
#ifndef GAME_ORAS
  // The block and the layout are the ones of Omega Ruby and Alpha Sapphire.
  has_copy_ = false;
  return;
#endif
  auto& save = savedata::SaveData::GetInstance();
  u32 size = 0;
  if (save.GetSegmentData(kEventBlock, &size) == nullptr) {
    has_copy_ = false;
    return;
  }
  const auto& table = savedata::EventTable::GetInstance();
  if (!has_copy_) {
    std::memcpy(variables_, table.data, sizeof(variables_));
    std::memcpy(flags_, table.flag, sizeof(flags_));
    has_copy_ = true;
    return;
  }
  // Count the changes first: a load of the save changes all.
  u32 changes = 0;
  for (u32 i = 0; i < kVariableCount; i++) {
    if (variables_[i] != table.data[i]) changes++;
  }
  for (u32 i = 0; i < kFlagBytes; i++) {
    if (flags_[i] != table.flag[i]) changes++;
  }
  if (changes > kLoadChangeCount) {
    std::memcpy(variables_, table.data, sizeof(variables_));
    std::memcpy(flags_, table.flag, sizeof(flags_));
    line_count_ = 0;
    return;
  }
  if (changes == 0) return;
  for (u32 i = 0; i < kVariableCount; i++) {
    if (variables_[i] == table.data[i]) continue;
    Report(false, static_cast<u16>(kFirstVariableNumber + i), variables_[i],
           table.data[i]);
    variables_[i] = table.data[i];
  }
  for (u32 i = 0; i < kFlagBytes; i++) {
    const u8 difference = flags_[i] ^ table.flag[i];
    if (difference == 0) continue;
    for (u32 bit = 0; bit < 8; bit++) {
      if ((difference & (1u << bit)) == 0) continue;
      const u16 number = static_cast<u16>(i * 8 + bit);
      const bool is_on = (table.flag[i] & (1u << bit)) != 0;
      Report(true, number, is_on ? 0 : 1, is_on ? 1 : 0);
    }
    flags_[i] = table.flag[i];
  }
}

void FlagWatcher::DrawTop() {
  FlagWatcher& watcher = GetInstance();
  if (!watcher.is_enabled) {
    watcher.has_copy_ = false;
    watcher.line_count_ = 0;
    return;
  }
  watcher.frame_++;
  watcher.Compare();
  // The old lines go away.
  u32 kept = 0;
  for (u32 i = 0; i < watcher.line_count_; i++) {
    if (watcher.frame_ - watcher.lines_[i].frame < kLifeFrames) {
      watcher.lines_[kept++] = watcher.lines_[i];
    }
  }
  watcher.line_count_ = kept;
  if (watcher.line_count_ == 0 || MainApplication::GetInstance().IsOpened()) {
    return;
  }

  // A dark box at the top-left corner, then one text for each line.
  sys::Graphics::DrawRect(0, 0, 200, kLineHeight * watcher.line_count_ + 3,
                          Color(0, 0, 0, 0.6f));
  sys::Graphics::SetTextScale(0.45f, 0.45f);
  for (u32 i = 0; i < watcher.line_count_; i++) {
    const Line& line = watcher.lines_[i];
    c16 text[64];
    Color color(1, 1, 1, 1);
    if (line.is_flag) {
      const bool is_on = line.new_value != 0;
      if (is_on) {
        core::Utils::Format(text, u"Flag %lu  ON", (unsigned long)line.number);
      } else {
        core::Utils::Format(text, u"Flag %lu  OFF", (unsigned long)line.number);
      }
      color = is_on ? Color(0.5f, 1, 0.5f, 1) : Color(1, 0.5f, 0.4f, 1);
    } else {
      core::Utils::Format(text, u"Var %lu  %lu -> %lu",
                          (unsigned long)line.number,
                          (unsigned long)line.old_value,
                          (unsigned long)line.new_value);
      color = Color(1, 0.9f, 0.4f, 1);
    }
    sys::Graphics::DrawText(4, 13 + kLineHeight * i, text, color);
  }
}
} // namespace ui
