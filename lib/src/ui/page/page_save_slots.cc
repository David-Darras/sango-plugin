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
 * @file page_save_slots.cc
 * @brief The menu page of the save slots.
 */

#include <cstdio>

#include "core/patch/save_slots.h"
#include "ui/main_application.h"
#include "ui/page/pages.h"

namespace ui {
namespace {
constexpr u32 kLabelLength = 48;

c8 labels[core::SaveSlots::kSlotCount][kLabelLength];
/// The slot of the page that is open.
u32 current_slot = 0;

/// The argument of a page: the slot plus one (a null argument means none).
void* ToArgument(u32 slot) {
  return reinterpret_cast<void*>(static_cast<uptr>(slot + 1));
}

void SaveInSlot(void*) {
  auto& app = MainApplication::GetInstance();
  if (!core::SaveSlots::CanSave()) {
    app.ShowToast("Walk in the world first.");
    return;
  }
  app.ShowToast(core::SaveSlots::Save(current_slot)
                    ? "Saved."
                    : "The SD card refused.");
}

void LoadFromSlot(void*) {
  auto& app = MainApplication::GetInstance();
  if (core::SaveSlots::Load(current_slot)) {
    // The game takes the slot when the player walks in the world.
    app.ShowToast("Close the menu: the slot loads.");
  } else {
    app.ShowToast("This slot is empty.");
  }
}

/// The page of one slot: Save and Load.
void LoadSlotPage(MainApplication& app, void* args) {
  if (args != nullptr) {
    current_slot = static_cast<u32>(reinterpret_cast<uptr>(args)) - 1;
  }
  app.Add("Save", SaveInSlot)
      .WithDescription("Writes the game that you play now in this slot. "
                       "It replaces what the slot holds.")
      .Add("Load", LoadFromSlot)
      .WithDescription("Loads this slot in the game that you play now. The "
                       "progress that you did not save is lost. Close the "
                       "menu and walk in the world.");
}
} // namespace

void LoadSaveSlotsPage(MainApplication& app, void* args) {
  for (u32 i = 1; i < core::SaveSlots::kSlotCount; i++) {
    c8 date[core::SaveSlots::kDateSize];
    const bool has_save = core::SaveSlots::Read(i, date);
    if (!has_save) {
      snprintf(labels[i], kLabelLength, "Slot %lu   Empty", (unsigned long)i);
    } else {
      snprintf(labels[i], kLabelLength, "Slot %lu   %s", (unsigned long)i,
               date[0] != '\0' ? date : "Saved");
    }
    app.Add(labels[i], LoadSlotPage, ToArgument(i))
        .WithDescription("Press {A} to save in this slot or to load it.");
  }
}
} // namespace ui
