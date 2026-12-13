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
 * @file text_markers.h
 * @brief The readable form of the texts of the game.
 */

#pragma once

#include "common.h"

namespace core {

/**
 * @brief Converts the texts of the files of the plugin.
 *
 * A text is the codes of the game, and the tags between them: a tag is
 * `0x0010`, the number of the next codes, the code of the tag, then its
 * parameters. The tags change the color of the text, wait, change the page...
 * A file has a readable form of the text, with markers between brackets:
 * `[red]`, `[/color]`, `[line]`, `[page]`, `[wait:30]`, `[tag:0100:0]`.
 */
class TextMarkers {
public:
  /// The longest text, without the end character.
  static constexpr u32 kMaxLength = 160;
  /// The size of the buffer of the readable form, with the end character.
  static constexpr u32 kMaxMarked = 255;

  /// Converts the readable form into the codes of the game. `capacity` is the
  /// size of `raw` with the end character. Returns false, with a sentence in
  /// `error`, when a marker is wrong or the text is too long.
  static bool Decode(const c16* marked, c16* raw, u32 capacity, u32& length,
                     const c8** error);

  /// Converts a UTF-16 text to UTF-8 (the characters over 0xFFFF are not
  /// supported). Returns the number of bytes, without the end byte.
  static u32 ToUtf8(const c16* text, c8* out, u32 capacity);

  /// Converts a UTF-8 text of `length` bytes to UTF-16. Returns the number of
  /// characters, without the end character.
  static u32 FromUtf8(const c8* in, u32 length, c16* out, u32 capacity);
};

} // namespace core
