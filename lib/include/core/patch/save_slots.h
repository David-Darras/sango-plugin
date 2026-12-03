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
 * @file save_slots.h
 * @brief Eight save slots on the SD card. The player saves in a slot or loads
 *        a slot from the menu.
 */

#pragma once

#include "common.h"

namespace core {

/**
 * @brief Keeps eight save files on the SD card next to the save file of the
 * game.
 *
 * Slot 0 is the save file of the game. Slots 1 to 8 are files of the SD card:
 * `sdmc:/sango-studio/saves/<slot>/main`, with the date of the last save in
 * `sdmc:/sango-studio/saves/<slot>/date`. A slot file has the layout of the
 * save file of the game, so the page Save of Sango Studio opens it.
 *
 * - Save(): writes the save in memory in a slot.
 * - Load(): reads a slot in the save in memory as soon as the player walks
 *   freely in the world, and puts the player where the slot saved. The game
 *   does not restart. The slot becomes the active slot. The progress that the
 *   player did not save is lost.
 *
 * The game reads and writes its save in two functions. While a slot above 0
 * is active, they read and write the slot file, and the save file of the game
 * does not change. While slot 0 is active (the default), they run as usual
 * and the plugin writes nothing.
 *
 * Alpha Sapphire only: the other games do nothing.
 */
class SaveSlots {
  MAKE_SINGLETON(SaveSlots)

public:
  /// The number of slots, with slot 0.
  static constexpr u32 kSlotCount = 9;
  /// The size of the text of a date, with the end character.
  static constexpr u32 kDateSize = 20;

  /// Installs the hooks.
  static void Initialize();

  /// Returns the slot that the game uses (0: the save file of the game). The
  /// game starts with slot 0: Load() changes it until the game stops.
  u32 GetActive();

  /// Returns true when the slot holds a save. With `date`, gives the date of
  /// the last save of the slot as a text like "2026-12-03 18:42", or an
  /// empty text when the slot has no date. Slot 0 always holds a save.
  static bool Read(u32 slot, c8* date);

  /// Returns true when Save() can work: the player walks freely in the world.
  static bool CanSave();

  /// Writes the save in memory in a slot above 0, with the date of now and the
  /// place of the player now. Returns false when CanSave() is false or the SD
  /// card refuses.
  static bool Save(u32 slot);

  /// Asks to load a slot. The game takes it as soon as the player walks
  /// freely in the world. Returns false when the slot is empty.
  static bool Load(u32 slot);

private:
  /// Each block of the save file starts at a multiple of this number of
  /// bytes.
  static constexpr u32 kAlignment = 0x200;

  /// Takes the slot that Load() waits for, when the game can take it.
  static void Update();

  static u32 LoadHook(uptr control, uptr file, uptr total, uptr heap);
  static u32 SaveHook(uptr control, uptr file, uptr total, uptr heap);

  /// Reads a slot file in the save in memory. The file is checked before the
  /// first byte of the save changes.
  static bool ReadSlot(u32 slot);
  /// Writes the save in memory in a slot file and writes the date. With
  /// `from_menu`, the file also gets the place of the player now.
  static bool WriteSlot(u32 slot, bool from_menu);

  u32 active_ = 0;
  /// The slot that waits for the game, or 0.
  u32 pending_ = 0;
};

} // namespace core
