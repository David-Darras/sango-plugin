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
 * @file script_log.cc
 * @brief Shows the overworld scripts that start, on the top screen.
 *
 * The declarations are in ui/script_log.h.
 */

#include "ui/script_log.h"

#include "core/utils.h"
#include "system/native/graphics.h"
#include "ui/main_application.h"

namespace ui {
namespace {
constexpr u32 kLineHeight = 13;

/// The kind of a script, from its number: 0 plain, 1 zone, 2 AI, 3 trainer.
u32 KindOf(s32 script_id) {
  if (script_id >= 60000) return 1;
  if (script_id >= 20000) return 2;
  if (script_id >= 3000 && script_id < 4000) return 3;
  return 0;
}
} // namespace

void ScriptLog::Record(u16 zone_id, s32 script_id) {
  ScriptLog& log = GetInstance();
  if (log.line_count_ > 0) {
    Line& last = log.lines_[log.line_count_ - 1];
    if (last.zone_id == zone_id && last.script_id == script_id) {
      last.count++;
      last.frame = log.frame_;
      return;
    }
  }
  if (log.line_count_ == kMaxLines) {
    for (u32 i = 1; i < kMaxLines; i++) log.lines_[i - 1] = log.lines_[i];
    log.line_count_--;
  }
  log.lines_[log.line_count_++] = {zone_id, script_id, 1, log.frame_};
}

bool ScriptLog::GetRecent(u32 back, u16* zone_id, s32* script_id) {
  const ScriptLog& log = GetInstance();
  if (back >= log.line_count_) return false;
  const Line& line = log.lines_[log.line_count_ - 1 - back];
  *zone_id = line.zone_id;
  *script_id = line.script_id;
  return true;
}

void ScriptLog::DrawTop() {
  ScriptLog& log = GetInstance();
  log.frame_++;
  if (!log.is_enabled) return;
  // The old lines go away, but the last one stays for the crash report.
  u32 kept = 0;
  for (u32 i = 0; i < log.line_count_; i++) {
    if (log.frame_ - log.lines_[i].frame < kLifeFrames ||
        i + 1 == log.line_count_) {
      log.lines_[kept++] = log.lines_[i];
    }
  }
  log.line_count_ = kept;
  if (log.line_count_ == 0 || MainApplication::GetInstance().IsOpened()) {
    return;
  }
  sys::Graphics::DrawRect(200, 0, 200, kLineHeight * log.line_count_ + 3,
                          Color(0, 0, 0, 0.6f));
  sys::Graphics::SetTextScale(0.45f, 0.45f);
  for (u32 i = 0; i < log.line_count_; i++) {
    const Line& line = log.lines_[i];
    c16 text[64];
    static const char16_t* const kFormats[4] = {
        u"Script %ld  zone %lu", u"Script %ld  zone %lu  zone script",
        u"Script %ld  zone %lu  AI", u"Script %ld  zone %lu  trainer"};
    core::Utils::Format(text, kFormats[KindOf(line.script_id)],
                        (long)line.script_id, (unsigned long)line.zone_id);
    if (line.count > 1) {
      core::Utils::Format(text, u"Script %ld  zone %lu  x%lu",
                          (long)line.script_id, (unsigned long)line.zone_id,
                          (unsigned long)line.count);
    }
    sys::Graphics::DrawText(200 * 32 / 25 + 5, 2 + kLineHeight * i, text,
                            Color(0.6f, 0.85f, 1, 1));
  }
}
} // namespace ui
