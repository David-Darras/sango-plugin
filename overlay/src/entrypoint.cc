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
 * @file entrypoint.cc
 * @brief The overlay: all the pages of the library in one menu.
 *
 * Use the overlay to explore and to change the game while it runs.
 */

#include "plugin.h"
#include "core/native/process_manager.h"
#include "ui/main_application.h"
#include "ui/menu_state.h"
#include "ui/name_list.h"
#include "ui/page/pages.h"
#include "ui/painter.h"

static void EveryFrame() {
  plugin::UpdateFrame();
  plugin::DrawFrame();
}

// What the library asks of the menu (see ui/menu_state.h).
static void RegisterMenu() {
  ui::MenuHooks hooks = {};
  hooks.is_opened = [] { return ui::MainApplication::GetInstance().IsOpened(); };
  hooks.is_walking = [] { return ui::MainApplication::GetInstance().IsWalking(); };
  hooks.covers_top_screen = [] {
    return ui::MainApplication::GetInstance().CoversTopScreen();
  };
  hooks.force_close = [] { ui::MainApplication::GetInstance().ForceClose(); };
  hooks.check_process = [](uptr vtable) {
    return ui::MainApplication::GetInstance().CheckProcess(vtable);
  };
  hooks.forget_names = [] { ui::NameList::ForgetNames(); };
  hooks.describe_state = [](c8* out, u32 size) {
    ui::MainApplication::GetInstance().DescribeState(out, size);
  };
  ui::MenuState::Register(hooks);
}

void Initialize() {
  plugin::InitializeEngine();
  RegisterMenu();

  auto& menu = ui::MainApplication::GetInstance();
  menu.SetPainter(ui::MainAppPainter::GetInstance());
  menu.Open(ui::LoadTopPage);
  plugin::OpenApplication(menu);
  plugin::Start(EveryFrame);
}
