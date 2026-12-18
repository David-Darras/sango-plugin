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
 * @file title_screen.cc
 * @brief Changes the title screen.
 *
 * The declarations are in ui/patch/title_screen.h.
 */

#include "ui/patch/title_screen.h"

#include "core/game_function.h"
#include "core/hook.h"
#include "core/address.h"
#include "system/address.h"

namespace ui {

namespace {
core::Hook<void(uptr)> sequence_sync_hook;

// The fields of the title event.
constexpr uptr kOffsetState = 0x18;
constexpr uptr kOffsetMenuResult = 0x1D; ///< 0: Continue.
constexpr uptr kOffsetMenuCancel = 0x1E;
constexpr uptr kOffsetSaveManager = 0x1C; ///< In the manager.
constexpr u32 kStateOpenMenu = 2;
constexpr u32 kStateMenuResult = 3;
/// strb r8, [r4, #78]: r8 is 0 here, so the event does not go back.
constexpr u32 kStoreZeroBackFlag = core::arm::Strb(8, 4, 78);
/// strb r9, [r4, #78]: the instruction of the game.
constexpr u32 kStoreBackFlag = core::arm::Strb(9, 4, 78);

// The game opens the title menu in the state 2 and reads its choice in the
// state 3. With a save, the choice is made here: Continue.
HOOK(s32, TitleEventUpdate, (u8* title_event, u8* manager),
     core::address::kTitleEventUpdate) {
  if (TitleScreen::GetInstance().skip_screen &&
      READ32(title_event + kOffsetState) == kStateOpenMenu &&
      core::GameFunction<s32(u32)>::Call(
          core::address::kIsSaveLoaded,
          READ32(manager + kOffsetSaveManager)) != 0) {
    title_event[kOffsetMenuResult] = 0;
    title_event[kOffsetMenuCancel] = 0;
    WRITE32(title_event + kOffsetState, kStateMenuResult);
    return 0;
  }
  return original(title_event, manager);
}

} // namespace

void TitleScreen::ApplySkipScreen() {
  const uptr address = core::address::kTitleEventBackFlag;
  if (address == 0 || !GetInstance().skip_screen) return;
  if (READ32(address) != kStoreBackFlag) return; // Not the code that we know.
  MEMORY_SCOPE(address, sizeof(u32));
  WRITE32(address, kStoreZeroBackFlag);
}

void TitleScreen::Initialize() {
  sequence_sync_hook.Install(core::address::kTitleScreenSequenceSync,
                             SequenceSyncHook,
                             core::address::kTitleScreenVtable);
}

bool TitleScreen::IsChanged() {
  const TitleScreenSettings game;
  const auto& title = GetInstance();
  return title.no_delay != game.no_delay ||
         title.no_shadow != game.no_shadow ||
         title.top_video != game.top_video ||
         title.bottom_video != game.bottom_video ||
         title.pokemon_cry_species != game.pokemon_cry_species ||
         title.pokemon_cry_volume != game.pokemon_cry_volume ||
         title.skip_to_frame != game.skip_to_frame;
}

void TitleScreen::PatchLoad() {
  auto& title = GetInstance();
  if (!IsChanged() || core::address::kTitleScreenTopVideoId == 0) return;

  MEMORY_SCOPE(sys::address::kMemoryRegionTitleScreen, 0x1E000);
  title.skipped_ = false;
  ARM_MOV(core::address::kTitleScreenTopVideoId, 2,
          static_cast<u8>(title.top_video));
  ARM_MOV(core::address::kTitleScreenBottomVideoId, 2,
          static_cast<u8>(title.bottom_video));
  WRITE32(core::address::kTitleScreenPokemonCrySpecies,
          static_cast<u16>(title.pokemon_cry_species));
  WRITEF(core::address::kTitleScreenPokemonCryVolume, title.pokemon_cry_volume);
  if (title.no_delay)
    ARM_NOP(core::address::kTitleScreenDelay);
  if (title.no_shadow)
    ARM_NOP(core::address::kTitleScreenShadow);
}

void TitleScreen::SequenceSyncHook(uptr display) {
  auto& title = GetInstance();
  // The offsets of the frames are the ones of the title screen of ORAS.
  const bool is_active = core::address::kTitleScreenTopVideoId != 0;
  if (is_active && title.skip_to_frame != 0 && !title.skipped_ &&
      READ32(display + kTopFrameOffset) > 0) {
    title.skipped_ = true;
    WRITE32(display + kTopFrameOffset,
            READ32(display + kTopFrameOffset) + title.skip_to_frame);
    WRITE32(display + kBottomFrameOffset,
            READ32(display + kBottomFrameOffset) + title.skip_to_frame);
  }
  sequence_sync_hook(display);
}

} // namespace ui
