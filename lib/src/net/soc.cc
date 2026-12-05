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
 * @file soc.cc
 * @brief The network service of the console, shared by the online mode and the Studio link.
 *
 * The declarations are in net/soc.h.
 */

#include "net/soc.h"

#include <3ds/result.h>
#include <3ds/services/soc.h>
#include <3ds/srv.h>
#include <3ds/svc.h>

#include "core/game_function.h"
#include "system/address.h"

namespace net {
namespace {
constexpr int kHeapIdNetwork = 13;
// The homebrew programs of the console give 1 MB. 0x20000 is enough for the service to start, but a socket can then fail.
constexpr u32 kSocketBufferSize = 0x80000;

void* socket_buffer = nullptr;
volatile s32 is_opening = 0;
volatile bool is_open = false;
s32 open_result = 0;
} // namespace

bool PrepareSoc() {
  if (socket_buffer != nullptr) return true;
  void* heap = core::GameFunction<void*(int)>::Call(
      sys::address::kGetHeapById, kHeapIdNetwork);
  void* raw = heap ? core::GameFunction<void*(void*, u32, u32)>::Call(
      sys::address::kHeapAlloc, heap, kSocketBufferSize + 0x1000, 4)
                   : nullptr;
  if (raw == nullptr) return false;
  socket_buffer = (void*)(((uptr)raw + 0xFFF) & ~(uptr)0xFFF);
  return true;
}

s32 OpenSoc() {
  // One thread opens the service, the other one waits for it.
  while (__sync_lock_test_and_set(&is_opening, 1)) svcSleepThread(1000000);
  if (!is_open) {
    if (socket_buffer == nullptr) {
      open_result = -1;
    } else {
      srvInit();
      const Result result = socInit((u32*)socket_buffer, kSocketBufferSize);
      open_result = R_FAILED(result) ? (s32)result : 0;
      is_open = open_result == 0;
    }
  }
  const s32 result = open_result;
  __sync_lock_release(&is_opening);
  return result;
}

} // namespace net
