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
 * @file process.h
 * @brief The battle process.
 */

#pragma once

#include "common.h"
#include "core/native/process_manager.h"
#include "battle/address.h"

namespace core {
class ProcessManager;
}

namespace battle {
class Manager;
struct Config;

/// The process of a battle.
class Process {
  SINGLETON(Process)
public:

  STATIC_INLINE Process& GetInstance() {
    auto* current = core::ProcessManager::GetInstance().GetCurrentProcess();
    if (current != nullptr && (uptr)current->vtable == address::kVtable) {
      return *(Process*)current;
    }
    return *(Process*)(address::kMainProcess);
  }

  INLINE Manager& GetManager() { return *manager_; }
  /// false during the first frames of a battle.
  INLINE bool HasManager() const { return manager_ != nullptr; }

private:
  void* vtable_;
  u32 _0[6];

  core::ProcessManager* game_process_manager_;
  void* heaps_[6];

  Config* config_;
  Manager* manager_;

  u32 _1[2];
};
} // namespace battle