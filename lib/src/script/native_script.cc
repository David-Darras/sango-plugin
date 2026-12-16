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
 * @file native_script.cc
 * @brief Runs C++ functions as overworld scripts.
 *
 * The declarations are in script/patch/native_script.h.
 */

#include "script/patch/native_script.h"

#include "core/hook.h"
#include "core/address.h"
#include "core/debug/crash_report.h"
#include "ui/script_log.h"

Coroutine* Coroutine::self_ = nullptr;

namespace script {
namespace {
core::Hook<void(ScriptDescriptor*, u16, s32, void*)> descriptor_setup_hook;
core::Hook<void(void*, const void*, u32, const c8*)> load_hook;

// The game loads a script: a C++ script can give its program in its place.
void LoadHook(void* self, const void* buffer, u32 size, const c8* name) {
  NativeScript::OnLoad(self, buffer, size);
  load_hook(self, buffer, size, name);
}
} // namespace

void NativeScript::Initialize() {
  load_hook.Install(core::address::kScriptPawnBaseLoad, LoadHook);
  GetInstance().BuildStub();
  descriptor_setup_hook.Install(core::address::kScriptDescriptorSetup,
                                DescriptorSetupHook);
}

void NativeScript::DescriptorSetupHook(ScriptDescriptor* descriptor,
                                       u16 zone_id, s32 script_id,
                                       void* zone_data) {
  // Note the start before the game checks the number.
  ui::ScriptLog::Record(zone_id, script_id);
  core::CrashReport::OnScriptStart();
  const bool custom = IsRegistered((ScriptId)script_id);
  descriptor_setup_hook(descriptor, zone_id,
                        custom ? kBorrowedScriptId : script_id, zone_data);
  if (custom) descriptor->script_id = script_id;
}
} // namespace script

asm(R"(
  .text
  .align 2
  .global CoroutineSwitch
  .type CoroutineSwitch, %function
CoroutineSwitch:
  push  {r4-r11, lr}
  vpush {d8-d15}
  str   sp, [r0]
  mov   sp, r1
  vpop  {d8-d15}
  pop   {r4-r11, pc}
  .size CoroutineSwitch, .-CoroutineSwitch
)");
