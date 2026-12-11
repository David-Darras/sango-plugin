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
 * @file arm.h
 * @brief Makes the word of an ARM instruction.
 *
 * A register is its number (0 to 15). A function gives an instruction that
 * always runs; WithCondition() gives it a condition.
 *
 * An immediate number must be a number of 8 bits, rotated by an even number of
 * bits (0 to 255, 256, 1024...). Another number gives a wrong instruction.
 */

#pragma once

#include "core/types.h"

namespace core {
namespace arm {

/// The condition of an instruction.
enum Condition : u32 { kEqual = 0x0, kNotEqual = 0x1, kAlways = 0xE };

/// "nop"
constexpr u32 kNop = 0xE1A00000;
/// "bx lr"
constexpr u32 kReturn = 0xE12FFF1E;
/// "ldr pc, [pc, #-4]": jumps to the address in the next word.
constexpr u32 kJump = 0xE51FF004;

constexpr u32 WithCondition(Condition condition, u32 word) {
  return (word & 0x0FFFFFFF) | (static_cast<u32>(condition) << 28);
}

/// The field of an immediate number.
constexpr u32 Immediate(u32 value, u32 rotation = 0) {
  return value <= 0xFF || rotation == 15
             ? (rotation << 8) | (value & 0xFF)
             : Immediate((value << 2) | (value >> 30), rotation + 1);
}

/// "mov rd, #value"
constexpr u32 Mov(u32 rd, u32 value) {
  return 0xE3A00000 | (rd << 12) | Immediate(value);
}

/// "add rd, rn, #value"
constexpr u32 Add(u32 rd, u32 rn, u32 value) {
  return 0xE2800000 | (rn << 16) | (rd << 12) | Immediate(value);
}

/// "cmp rn, #value"
constexpr u32 Cmp(u32 rn, u32 value) {
  return 0xE3500000 | (rn << 16) | Immediate(value);
}

/// "cmp rn, rm"
constexpr u32 CmpRegister(u32 rn, u32 rm) {
  return 0xE1500000 | (rn << 16) | rm;
}

/// "cmn rn, #value"
constexpr u32 Cmn(u32 rn, u32 value) {
  return 0xE3700000 | (rn << 16) | Immediate(value);
}

/// "mul rd, rm, rs"
constexpr u32 Mul(u32 rd, u32 rm, u32 rs) {
  return 0xE0000090 | (rd << 16) | (rs << 8) | rm;
}

/// "ldr rd, [rn, #offset]"
constexpr u32 Ldr(u32 rd, u32 rn, u32 offset) {
  return 0xE5900000 | (rn << 16) | (rd << 12) | offset;
}

/// "str rd, [rn, #offset]"
constexpr u32 Str(u32 rd, u32 rn, u32 offset) {
  return 0xE5800000 | (rn << 16) | (rd << 12) | offset;
}

/// "strb rd, [rn, #offset]"
constexpr u32 Strb(u32 rd, u32 rn, u32 offset) {
  return 0xE5C00000 | (rn << 16) | (rd << 12) | offset;
}

/// "b": jumps to the address of the instruction + 8 + 4 * `words`.
constexpr u32 B(s32 words) {
  return 0xEA000000 | (static_cast<u32>(words) & 0x00FFFFFF);
}

} // namespace arm
} // namespace core
