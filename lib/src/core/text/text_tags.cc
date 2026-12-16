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
 * @file text_tags.cc
 * @brief Adds colors and sizes to the texts of the game.
 *
 * A tag of a text is `0x0010`, the number of the next values, the code of
 * the tag, then its parameters. The code of the game skips a tag of the
 * group 0xBD that it does not know, so a text with these tags shows
 * correctly without the plugin (without the effect). Sango Studio writes
 * them (`[color #FF8000]`, `[size 150]`).
 *
 * | Code   | Parameters                         | Effect on the next letters  |
 * | ------ | ---------------------------------- | --------------------------- |
 * | 0xBD10 | red, green, blue (0 to 255)        | This color.                |
 * | 0xBD12 | the size in percent                | This size.                  |
 * | 0xBD13 |                                    | The normal size again.      |
 *
 * The tag of the game 0xBD01 (`[/color]`) also ends 0xBD10.
 *
 * A color of the palette takes only one character, to save room in a text:
 * 0x0011 gives the color of the text box again, and 0x0012 to 0x001F are the
 * 14 colors of `kPalette` (`[red]`, `[green]`... then `[normal]` in Sango
 * Studio). The game draws no letter for a character under 0x0020, and no
 * text of the game uses these.
 *
 * The plugin hooks the function of the text boxes that does the tags and
 * the characters under 0x0020 while a text is drawn. It changes the colors with the same fields as the
 * color tags of the game, so that the game puts the color back at
 * 0xBD01.
 *
 * The plugin also hooks the function of the game that measures a text, so
 * that a color of the palette takes no room.
 *
 * Not tested in the game yet. The width that the game calculates for a line
 * (to put it in the middle or on the right) does not count the size. A word
 * that the game squeezes counts a color of the palette as one letter.
 */

#include "common.h"
#include "core/hook.h"
#include "system/address.h"

namespace core {
namespace {

/// The character that starts a tag.
constexpr u16 kTagStart = 0x0010;
/// The group of the general tags.
constexpr u16 kGeneralGroup = 0xBD;
constexpr u16 kRgb = 0x10;
constexpr u16 kSize = 0x12;
constexpr u16 kSizeEnd = 0x13;

/// The character that gives the color of the text box again. The colors of
/// the palette follow it.
constexpr u16 kNormalColor = 0x0011;

/// A color of a writer: red, green, blue, alpha.
constexpr u32 Rgb(u32 red, u32 green, u32 blue) {
  return red | green << 8 | blue << 16 | 0xFF000000u;
}

/// The colors of the palette, from the character 0x0012. The first nine are
/// the colors of the tag of the game. Sango Studio has the same list.
constexpr u32 kPalette[] = {
    Rgb(255, 0, 0),     Rgb(0, 192, 0),     Rgb(0, 140, 255),
    Rgb(255, 128, 0),   Rgb(255, 128, 255), Rgb(140, 0, 255),
    Rgb(80, 200, 228),  Rgb(255, 230, 80),  Rgb(100, 180, 255),
    Rgb(255, 255, 255), Rgb(0, 0, 0),       Rgb(128, 128, 128),
    Rgb(150, 90, 40),   Rgb(0, 150, 136),
};
constexpr u16 kLastColor = kNormalColor + sizeof(kPalette) / sizeof(u32);

/// The longest text that is measured without its colors.
constexpr u32 kMeasuredText = 512;

/// The value that the function returns for a tag that takes no space.
constexpr u32 kNoSpace = 1;
/// The value that the function returns for a character that changes nothing
/// to the space between the letters.
constexpr u32 kDefault = 0;

bool IsColorCharacter(u16 character) {
  return character >= kNormalColor && character <= kLastColor;
}

// The fields of a text writer.
constexpr u32 kWriterTopColor = 0x18;    ///< u32: red, green, blue, alpha.
constexpr u32 kWriterBottomColor = 0x1C; ///< u32: red, green, blue, alpha.
constexpr u32 kWriterScaleX = 0x24;      ///< f32.
constexpr u32 kWriterScaleY = 0x28;      ///< f32.

// The fields of the object of a text box that the color tags of the game use.
constexpr u32 kBoxSavedTop = 0x04;     ///< u32: the color before the tag.
constexpr u32 kBoxSavedBottom = 0x08;  ///< u32: the color before the tag.
constexpr u32 kBoxTop = 0x0C;          ///< u32: the color of the tag.
constexpr u32 kBoxBottom = 0x10;       ///< u32: the color of the tag.
constexpr u32 kBoxColorChanged = 0x1C; ///< u8: 1 when a tag changed the color.
constexpr u32 kBoxLastText = 0x24;     ///< The furthest character that was done.

/// The state of the drawing of a text: the first field is the text writer,
/// the second the next character.
struct DrawState {
  u8* writer;
  const u16* text;
};

/// What the plugin changed in a text writer, to put it back.
struct WriterChange {
  u8* writer = nullptr;
  float scale_x = 1.0f;
  float scale_y = 1.0f;
  bool has_scale = false;
};

WriterChange change;

template <typename T> T& Field(u8* object, u32 offset) {
  return *reinterpret_cast<T*>(object + offset);
}

/// A color of the writer from the parameters red, green, blue.
u32 Color(const u16* values) {
  return (values[0] & 0xFF) | (values[1] & 0xFF) << 8 |
         (values[2] & 0xFF) << 16 | 0xFF000000u;
}

void UpdateColors(u8* writer) {
  reinterpret_cast<void (*)(u8*)>(sys::address::kTextWriterUpdateColors)(
      writer);
}

/// Gives a color to the writer, like the color tags of the game do.
void SetColor(u8* box, u8* writer, u32 color) {
  if (Field<u8>(box, kBoxColorChanged) == 0) {
    Field<u32>(box, kBoxSavedTop) = Field<u32>(writer, kWriterTopColor);
    Field<u32>(box, kBoxSavedBottom) = Field<u32>(writer, kWriterBottomColor);
  }
  Field<u32>(box, kBoxTop) = color;
  Field<u32>(box, kBoxBottom) = color;
  Field<u32>(writer, kWriterTopColor) = color;
  Field<u32>(writer, kWriterBottomColor) = color;
  UpdateColors(writer);
  Field<u8>(box, kBoxColorChanged) = 1;
}

/// Puts back the color that the text had before the first color.
void ResetColor(u8* box, u8* writer) {
  if (Field<u8>(box, kBoxColorChanged) == 0) return;
  Field<u32>(writer, kWriterTopColor) = Field<u32>(box, kBoxSavedTop);
  Field<u32>(writer, kWriterBottomColor) = Field<u32>(box, kBoxSavedBottom);
  UpdateColors(writer);
  Field<u8>(box, kBoxColorChanged) = 0;
}

/// Changes the size of the next letters, in percent of the size before the
/// first size tag.
void SetSize(u8* writer, u16 percent) {
  if (!change.has_scale || change.writer != writer) {
    change.writer = writer;
    change.scale_x = Field<float>(writer, kWriterScaleX);
    change.scale_y = Field<float>(writer, kWriterScaleY);
    change.has_scale = true;
  }
  float ratio = static_cast<float>(percent) / 100.0f;
  Field<float>(writer, kWriterScaleX) = change.scale_x * ratio;
  Field<float>(writer, kWriterScaleY) = change.scale_y * ratio;
}

void EndSize(u8* writer) {
  if (!change.has_scale || change.writer != writer) return;
  Field<float>(writer, kWriterScaleX) = change.scale_x;
  Field<float>(writer, kWriterScaleY) = change.scale_y;
  change.has_scale = false;
}

} // namespace

HOOK(u32, DoTextTag, (u8* box, u16 code, DrawState* state),
     sys::address::kDoTextTag) {
  const u16* tag = state->text - 1;
  if (IsColorCharacter(*tag)) {
    if (*tag == kNormalColor) {
      ResetColor(box, state->writer);
    } else {
      SetColor(box, state->writer, kPalette[*tag - kNormalColor - 1]);
    }
    return kDefault;
  }
  if (*tag != kTagStart) return original(box, code, state);
  u16 count = tag[1];
  u16 tag_code = tag[2];
  if ((tag_code >> 8) != kGeneralGroup) return original(box, code, state);
  u16 index = tag_code & 0xFF;
  const u16* params = tag + 3;
  u16 param_count = count > 0 ? count - 1 : 0;
  u8* writer = state->writer;

  if (index != kRgb && index != kSize && index != kSizeEnd) {
    return original(box, code, state);
  }

  if (index == kRgb && param_count >= 3) {
    SetColor(box, writer, Color(params));
  } else if (index == kSize && param_count >= 1) {
    SetSize(writer, params[0]);
  } else if (index == kSizeEnd) {
    EndSize(writer);
  }

  // Like the game: keep the furthest character, then go after the tag.
  const u16*& last = Field<const u16*>(box, kBoxLastText);
  if (last < state->text) last = state->text;
  state->text = reinterpret_cast<const u16* (*)(const u16*)>(
      sys::address::kTextSkipTag)(tag);
  return kNoSpace;
}

/// The width of a text, which the game measures to place it or to squeeze it:
/// the colors of the palette are taken out first.
HOOK(int, GetTextWidth,
     (const u16* text, void* font, int* lines, float font_width),
     sys::address::kGetTextWidth) {
  static u16 plain[kMeasuredText];
  u32 length = 0;
  bool has_color = false;
  const u16* at = text;
  while (*at != 0) {
    // A tag is copied whole: its values can be any number.
    u32 size = *at == kTagStart ? at[1] + 2u : 1u;
    if (IsColorCharacter(*at)) {
      has_color = true;
    } else if (length + size < kMeasuredText) {
      for (u32 i = 0; i < size; i++) plain[length++] = at[i];
    } else {
      return original(text, font, lines, font_width);
    }
    at += size;
  }
  if (!has_color) return original(text, font, lines, font_width);
  plain[length] = 0;
  return original(plain, font, lines, font_width);
}

} // namespace core
