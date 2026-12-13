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
 * @file script_skips.cc
 * @brief The cheats that skip parts of the game scripts.
 *
 * The declarations are in core/patch/script_skips.h.
 */

#include "core/patch/script_skips.h"
#include "core/address.h"
#include "core/hook.h"

namespace core {

void ScriptSkips::PatchLoad() {
  auto& ctx = GetInstance();
  if (ctx.no_key_press) {
    ARM_RETURN_TRUE(address::kScriptWaitKeyPress0);
    ARM_RETURN_TRUE(address::kScriptWaitKeyPress1);
    ARM_RETURN_TRUE(address::kScriptWaitKeyPress2);
    ARM_RETURN_TRUE(address::kScriptWaitKeyPress3);
  }
  if (ctx.no_cutscene) {
    ARM_RETURN_TRUE(address::kScriptPlayCutscene);
  }
}

} // namespace core
