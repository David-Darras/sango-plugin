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
 * @file menu_state.cc
 * @brief What the library knows of the menu (see menu_state.h).
 */

#include "ui/menu_state.h"

namespace ui {
namespace {
MenuHooks g_hooks = {};
} // namespace

void MenuState::Register(const MenuHooks& hooks) { g_hooks = hooks; }

bool MenuState::IsOpened() {
  return g_hooks.is_opened != nullptr && g_hooks.is_opened();
}

bool MenuState::IsWalking() {
  return g_hooks.is_walking != nullptr && g_hooks.is_walking();
}

bool MenuState::CoversTopScreen() {
  return g_hooks.covers_top_screen != nullptr && g_hooks.covers_top_screen();
}

void MenuState::ForceClose() {
  if (g_hooks.force_close != nullptr) g_hooks.force_close();
}

bool MenuState::CheckProcess(uptr vtable) {
  return g_hooks.check_process != nullptr && g_hooks.check_process(vtable);
}

void MenuState::ForgetNames() {
  if (g_hooks.forget_names != nullptr) g_hooks.forget_names();
}

void MenuState::DescribeState(c8* out, u32 size) {
  if (size == 0) return;
  out[0] = '\0';
  if (g_hooks.describe_state != nullptr) g_hooks.describe_state(out, size);
}
} // namespace ui
