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
 * @file text_markers.cc
 * @brief The readable form of the texts of the game.
 *
 * The declarations are in core/text/text_markers.h.
 */

#include "core/text/text_markers.h"
#include "core/text/utf8.h"

namespace core {

namespace {
// The codes of the tags that have a name. A tag is the code
// 0x0010, the number of the next codes (the code of the tag and its
// parameters), the code of the tag, then the parameters.
constexpr c16 kTagStart = 0x0010;
constexpr u32 kMaxTagParams = 15;
constexpr u32 kMaxTagText = 40;
constexpr u32 kTagColor = 0xBD00;
constexpr u32 kTagColorEnd = 0xBD01;
constexpr u32 kTagLine = 0xBE00;
constexpr u32 kTagPage = 0xBE01;
constexpr u32 kTagWait = 0xBE02;
constexpr c16 kNewLine = 0x000A;

// The colors of the tag 0xBD00, in the order of the game.
constexpr u32 kColorCount = 9;
const c8* const kColorNames[kColorCount] = {
    "red", "green", "blue", "orange", "pink", "purple", "cyan", "yellow", "sky"};

bool Equals(const c16* text, u32 length, const c8* literal) {
  u32 i = 0;
  for (; i < length; i++) {
    if (literal[i] == '\0' || text[i] != static_cast<u8>(literal[i])) return false;
  }
  return literal[i] == '\0';
}

bool StartsWith(const c16* text, u32 length, const c8* literal) {
  u32 i = 0;
  for (; literal[i] != '\0'; i++) {
    if (i >= length || text[i] != static_cast<u8>(literal[i])) return false;
  }
  return true;
}

// A number of 1 to 5 digits, 65535 at most.
bool ParseDecimal(const c16* text, u32 length, u32& value) {
  if (length == 0 || length > 5) return false;
  u32 result = 0;
  for (u32 i = 0; i < length; i++) {
    if (text[i] < u'0' || text[i] > u'9') return false;
    result = result * 10 + (text[i] - u'0');
  }
  if (result > 0xFFFF) return false;
  value = result;
  return true;
}

// Exactly 4 hexadecimal digits.
bool ParseHex4(const c16* text, u32 length, u32& value) {
  if (length != 4) return false;
  u32 result = 0;
  for (u32 i = 0; i < 4; i++) {
    const c16 c = text[i];
    u32 digit;
    if (c >= u'0' && c <= u'9') {
      digit = c - u'0';
    } else if (c >= u'A' && c <= u'F') {
      digit = c - u'A' + 10;
    } else if (c >= u'a' && c <= u'f') {
      digit = c - u'a' + 10;
    } else {
      return false;
    }
    result = result * 16 + digit;
  }
  value = result;
  return true;
}

// Adds a tag to the codes. `capacity` has the end character.
bool AddTag(c16* raw, u32& position, u32 capacity, u32 code, const u32* params,
            u32 param_count) {
  if (param_count > kMaxTagParams) return false;
  if (position + 3 + param_count + 1 > capacity) return false;
  raw[position++] = kTagStart;
  raw[position++] = static_cast<c16>(1 + param_count);
  raw[position++] = static_cast<c16>(code);
  for (u32 i = 0; i < param_count; i++) raw[position++] = static_cast<c16>(params[i]);
  return true;
}

// Reads the body of a marker (the text between the brackets) and adds the
// codes. Returns false, with a sentence in `error`, when the marker is wrong.
bool DecodeMarker(const c16* body, u32 length, c16* raw, u32& position,
                  u32 capacity, const c8** error) {
  const c8* too_long = "The text is too long.";
  auto put = [&](c16 c) {
    if (position + 1 >= capacity) return false;
    raw[position++] = c;
    return true;
  };

  if (Equals(body, length, "nl")) {
    if (!put(kNewLine)) { *error = too_long; return false; }
    return true;
  }
  if (Equals(body, length, "lb")) {
    if (!put(u'[')) { *error = too_long; return false; }
    return true;
  }
  if (Equals(body, length, "rb")) {
    if (!put(u']')) { *error = too_long; return false; }
    return true;
  }

  u32 params[kMaxTagParams];
  u32 param_count = 0;
  u32 code = 0;
  bool is_tag = false;

  for (u32 color = 0; color < kColorCount && !is_tag; color++) {
    if (Equals(body, length, kColorNames[color])) {
      code = kTagColor;
      params[param_count++] = color;
      is_tag = true;
    }
  }
  if (!is_tag) {
    if (Equals(body, length, "/color")) {
      code = kTagColorEnd;
    } else if (Equals(body, length, "line")) {
      code = kTagLine;
    } else if (Equals(body, length, "page")) {
      code = kTagPage;
    } else if (StartsWith(body, length, "wait:")) {
      u32 frames;
      if (!ParseDecimal(body + 5, length - 5, frames)) {
        *error = "[wait:N] needs a number of frames.";
        return false;
      }
      code = kTagWait;
      params[param_count++] = frames;
    } else if (StartsWith(body, length, "x:")) {
      u32 value;
      if (!ParseHex4(body + 2, length - 2, value)) {
        *error = "[x:HHHH] needs 4 hexadecimal digits.";
        return false;
      }
      if (!put(static_cast<c16>(value))) { *error = too_long; return false; }
      return true;
    } else if (StartsWith(body, length, "tag:")) {
      if (length < 8 || !ParseHex4(body + 4, 4, code)) {
        *error = "[tag:HHHH] needs 4 hexadecimal digits.";
        return false;
      }
      u32 i = 8;
      while (i < length) {
        if (body[i] != u':') {
          *error = "Write the parameters of a tag as :N.";
          return false;
        }
        u32 end = i + 1;
        while (end < length && body[end] != u':') end++;
        u32 value;
        if (param_count >= kMaxTagParams ||
            !ParseDecimal(body + i + 1, end - i - 1, value)) {
          *error = "A parameter of a tag must be a number.";
          return false;
        }
        params[param_count++] = value;
        i = end;
      }
    } else {
      *error = "Unknown marker.";
      return false;
    }
  }
  if (!AddTag(raw, position, capacity, code, params, param_count)) {
    *error = too_long;
    return false;
  }
  return true;
}

// UTF-8 for the file.
u32 ToUtf8(c16 c, c8* out) {
  if (c < 0x80) {
    out[0] = static_cast<c8>(c);
    return 1;
  }
  if (c < 0x800) {
    out[0] = static_cast<c8>(0xC0 | (c >> 6));
    out[1] = static_cast<c8>(0x80 | (c & 0x3F));
    return 2;
  }
  out[0] = static_cast<c8>(0xE0 | (c >> 12));
  out[1] = static_cast<c8>(0x80 | ((c >> 6) & 0x3F));
  out[2] = static_cast<c8>(0x80 | (c & 0x3F));
  return 3;
}

} // namespace

bool TextMarkers::Decode(const c16* marked, c16* raw, u32 capacity, u32& length,
                        const c8** error) {
  u32 position = 0;
  u32 i = 0;
  while (marked[i] != 0) {
    const c16 c = marked[i];
    if (c != u'[') {
      if (position + 1 >= capacity) {
        *error = "The text is too long.";
        return false;
      }
      raw[position++] = c;
      i++;
      continue;
    }
    u32 end = i + 1;
    while (marked[end] != 0 && marked[end] != u']' && end - i <= kMaxTagText) {
      end++;
    }
    if (marked[end] != u']') {
      *error = "A marker is not closed: add ].";
      return false;
    }
    if (!DecodeMarker(marked + i + 1, end - i - 1, raw, position, capacity,
                      error)) {
      return false;
    }
    i = end + 1;
  }
  raw[position] = 0;
  length = position;
  return true;
}

u32 TextMarkers::ToUtf8(const c16* text, c8* out, u32 capacity) {
  u32 length = 0;
  for (u32 i = 0; text[i] != 0 && length + 4 < capacity; i++) {
    length += ::core::ToUtf8(text[i], out + length);
  }
  if (capacity != 0) out[length] = '\0';
  return length;
}

u32 TextMarkers::FromUtf8(const c8* in, u32 length, c16* out, u32 capacity) {
  return Utf8ToUtf16(in, length, out, capacity);
}

} // namespace core
