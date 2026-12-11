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
 * @file memory.h
 * @brief Reads and writes the memory of the game.
 *
 * - READ32(), WRITE32()... read and write a value at an address.
 * - ARM_NOP(), ARM_RET()... replace an instruction of the game code.
 * - MEMORY_SCOPE() makes a read-only zone (the code of a CRO) writable.
 *
 * @see docs/concepts/hooks-and-addresses.md
 */

#pragma once

#include <3ds.h>
#include "core/arm.h"
#include "core/types.h"
#include "core/singleton.h"

extern "C" s32 svcInvalidateEntireInstructionCache();

namespace core {

/// Changes the access rights of the memory of the game.
class MemoryManager {
  MAKE_SINGLETON(MemoryManager);

public:
  /**
   * @brief Makes the memory zone of an address writable, or read-only again.
   * @param address An address in the zone.
   * @param on true: read, write and execute. false: read and execute.
   * @return false when the system refuses the change.
   */
  static bool ToggleProtection(u32 address, bool on) {
    u32 pID;
    if (R_FAILED(svcGetProcessId(&pID, CUR_PROCESS_HANDLE))) {
      return false;
    }

    Handle processHandle;
    if (R_FAILED(svcOpenProcess(&processHandle, pID))) {
      return false;
    }

    MemInfo mInfo;
    PageInfo pInfo;
    if (R_FAILED(svcQueryMemory(&mInfo, &pInfo, address))) {
      svcCloseHandle(processHandle);
      return false;
    }

    MemPerm perm = on
                     ? MemPerm(MEMPERM_READ | MEMPERM_EXECUTE | MEMPERM_WRITE)
                     : MemPerm(MEMPERM_READ | MEMPERM_EXECUTE);

    Result res = svcControlProcessMemory(processHandle, mInfo.base_addr, 0,
                                         mInfo.size, MemOp(MEMOP_PROT), perm);

    svcCloseHandle(processHandle);
    return R_SUCCEEDED(res);
  }

  /// Makes the zone of `address` writable. `size` is not used: the system
  /// changes the full zone.
  static bool Unprotect(u32 address, u32 size) {
    return ToggleProtection(address, true);
  }

  /// Makes the zone of `address` read-only again.
  static bool Protect(u32 address, u32 size) {
    return ToggleProtection(address, false);
  }
};

/**
 * @brief Makes a memory zone writable until the object is destroyed.
 *
 * Use the macro MEMORY_SCOPE() instead of this class.
 */
class MemoryRange {
public:
  MemoryRange(u32 address, u32 size) : address_(address), size_(size) {
    MemoryManager::Unprotect(address, size);
  }

  ~MemoryRange() {
    MemoryManager::Protect(address_, size_);
  }

  MemoryRange(const MemoryRange&) = delete;
  MemoryRange& operator=(const MemoryRange&) = delete;

private:
  u32 address_;
  u32 size_;
};

/// Reads a value of type T at an address.
template <typename T>
INLINE T Read(u32 address) {
  return *reinterpret_cast<volatile T*>(address);
}

/// Writes a value of type T at an address.
template <typename T>
INLINE void Write(u32 address, T value) {
  *reinterpret_cast<volatile T*>(address) = value;
}

/// Makes the zone writable, writes the value, then makes the zone read-only.
template <typename T>
INLINE void SafeWrite(u32 address, T value) {
  MemoryManager::ToggleProtection(address, true);
  *reinterpret_cast<volatile T*>(address) = value;
  MemoryManager::ToggleProtection(address, false);
}

/// Makes the zone readable, reads the value, then protects the zone again.
template <typename T>
INLINE T SafeRead(u32 address) {
  MemoryManager::ToggleProtection(address, true);
  T val = *reinterpret_cast<volatile T*>(address);
  MemoryManager::ToggleProtection(address, false);
  return val;
}

/// Replaces the ARM instruction at `address` with "do nothing" (nop).
INLINE void ArmNop(u32 address) {
  Write<u32>(address, arm::kNop);
}

/// Replaces the ARM instruction at `address` with "return" (bx lr).
INLINE void ArmReturn(u32 address) {
  Write<u32>(address, arm::kReturn);
}

/// Replaces two ARM instructions with "return true".
INLINE void ArmReturnTrue(u32 address) {
  Write<u32>(address, arm::Mov(0, 1));
  Write<u32>(address + 4, arm::kReturn);
}

/// Removes the condition of the ARM instruction at `address`: the
/// instruction always runs.
INLINE void ArmNoCond(u32 address) {
  Write<u32>(address, (Read<u32>(address) & 0x0FFFFFFF) | 0xE0000000);
}

} // namespace core

using MemoryManager = core::MemoryManager;
using MemoryRange = core::MemoryRange;

#define CONCAT_IMPL(x, y) x##y
#define CONCAT(x, y) CONCAT_IMPL(x, y)
/**
 * @brief Makes a memory zone writable until the end of the current block.
 *
 * @code
 * void PatchLoad() {
 *   MEMORY_SCOPE(sys::address::kMemoryRegionCro, 0xF1000);
 *   ARM_NOP(address::kSomeInstruction);
 * } // The zone is read-only again here.
 * @endcode
 */
#define MEMORY_SCOPE(addr, size) ::core::MemoryRange CONCAT(mem_scope_, __COUNTER__)(addr, size)

/// Makes the zone of an address writable.
#define UNPROTECT(address) ::core::MemoryManager::ToggleProtection((address), true)
/// Makes the zone of an address read-only again.
#define PROTECT(address)   ::core::MemoryManager::ToggleProtection((address), false)

/// @name Write a value at an address
/// @{
#define WRITE64(address, value) *(vu64*)(address) = (value)
#define WRITE32(address, value) *(vu32*)(address) = (value)
#define WRITE16(address, value) *(vu16*)(address) = (value)
#define WRITE8(address, value)  *(vu8*)(address)  = (value)
#define WRITEF(address, value)  *(vf32*)(address) = (value)
#define WRITEB(address, value)  *(volatile bool*)(address) = (value)
/// @}

/// @name Read a value at an address
/// @{
#define READ(type, address)     *(type*)(address)
#define READ64(address)         *(vu64*)(address)
#define READ32(address)         *(vu32*)(address)
#define READ16(address)         *(vu16*)(address)
#define READ8(address)          *(vu8*)(address)
#define READF(address)          *(vf32*)(address)
#define READB(address)          *(volatile bool*)(address)
/// @}

/// @name Write a value in a read-only zone
/// @{
#define SAFE_WRITE64(address, value) ::core::SafeWrite<u64>(address, value)
#define SAFE_WRITE32(address, value) ::core::SafeWrite<u32>(address, value)
#define SAFE_WRITE16(address, value) ::core::SafeWrite<u16>(address, value)
#define SAFE_WRITE8(address, value)  ::core::SafeWrite<u8>(address, value)
#define SAFE_WRITEF(address, value)  ::core::SafeWrite<f32>(address, value)
#define SAFE_WRITEB(address, value)  ::core::SafeWrite<bool>(address, value)
/// @}

/// @name Read a value in a protected zone
/// @{
#define SAFE_READ64(address, result) do { (result) = ::core::SafeRead<u64>(address); } while(0)
#define SAFE_READ32(address, result) do { (result) = ::core::SafeRead<u32>(address); } while(0)
#define SAFE_READ16(address, result) do { (result) = ::core::SafeRead<u16>(address); } while(0)
#define SAFE_READ8(address, result)  do { (result) = ::core::SafeRead<u8>(address); } while(0)
#define SAFE_READF(address, result)  do { (result) = ::core::SafeRead<f32>(address); } while(0)
#define SAFE_READB(address, result)  do { (result) = ::core::SafeRead<bool>(address); } while(0)
/// @}

/// @name Replace instructions of the game code
/// @{
#define ARM_NOP(address)         ::core::ArmNop(address)
#define ARM_RETURN_TRUE(address) ::core::ArmReturnTrue(address)
#define SAFE_ARM_NOP(address)    ::core::SafeWrite<u32>(address, ::core::arm::kNop)
#define ARM_RET(address)         ::core::ArmReturn(address)
#define ARM_NO_COND(address)     ::core::ArmNoCond(address)
/// "mov rd, #value"
#define ARM_MOV(address, rd, value) \
  ::core::Write<u32>(address, ::core::arm::Mov(rd, value))
/// "cmp rn, #value"
#define ARM_CMP(address, rn, value) \
  ::core::Write<u32>(address, ::core::arm::Cmp(rn, value))
/// "cmp rn, rm"
#define ARM_CMP_REG(address, rn, rm) \
  ::core::Write<u32>(address, ::core::arm::CmpRegister(rn, rm))
/// "cmn rn, #value"
#define ARM_CMN(address, rn, value) \
  ::core::Write<u32>(address, ::core::arm::Cmn(rn, value))
/// "beq": see core::arm::B() for `words`.
#define ARM_BEQ(address, words)                                     \
  ::core::Write<u32>(address, ::core::arm::WithCondition(           \
                                  ::core::arm::kEqual,              \
                                  ::core::arm::B(words)))
/// @}
