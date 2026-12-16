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
 * @file main_application.cc
 * @brief The menu of the plugin. See ui/main_application.h.
 *
 * The quick access, the search and the radial menu are in
 * menu_shortcuts.cc. The settings file is in menu_settings.cc.
 */

#include "ui/main_application.h"
#include "ui/rom_info.h"
#include "core/data_folder.h"

#include <cstdio>
#include <cstring>

#include "core/native/event_manager.h"
#include "core/native/process_manager.h"
#include "battle/address.h"
#include "core/patch/device_patch.h"
#include "overworld/address.h"
#include "overworld/native/map_manager.h"
#include "core/utils.h"
#include "system/native/controller.h"
#include "system/native/graphics.h"
#include "system/native/sound.h"
#include "system/native/touch_screen.h"
#include "system/native/stick.h"
#include "ui/widget/pill.h"
#include <cmath>
#include "ui/logo.h"
#include "ui/theme.h"
#include "ui/menu_layout.h"
#include "ui/page/page_common.h"
#include "ui/widget/image.h"

#ifndef BUFFER_SIZE
#define BUFFER_SIZE 1024
#endif

namespace ui {
using namespace layout;

namespace {

// The name, the version and the author of the plugin. The first page shows it.
// The start screen has the date of the build.
const c8* const kCredit = PLUGIN_NAME " Plugin " PLUGIN_VERSION " by " PLUGIN_CREATOR;

// Each DrawText() adds many commands to the command list of the GPU, and
// the list has a fixed size: about 100 texts in one frame make the game
// crash (see sys::Graphics::kTextLimit). So the menu draws few texts: one
// text for each row of keys. Then the shadows of the texts fit.

// The background images of the menu (see Theme::background_image).
Image& GetTopImage() {
  static Image image(SANGO_DATA_PATH(u"menu_top.tga"));
  return image;
}

Image& GetBottomImage() {
  static Image image(SANGO_DATA_PATH(u"menu_bottom.tga"));
  return image;
}

// Returns the number of bytes of `text` (UTF-8) that fit in `max_width` pixels
// at the current text scale. A text that is too long is cut after its last
// space, when there is one.
u32 FitLength(const c8* text, s32 max_width) {
  u32 total = strlen(text);
  if (total > kWrapLength) total = kWrapLength;
  auto fits = [&](u32 length) {
    c8 part[kWrapLength + 1];
    memcpy(part, text, length);
    part[length] = '\0';
    c16 buffer[kWrapLength + 1];
    core::Utils::Format(buffer, u"%s", part);
    return sys::Graphics::GetTextWidth(buffer) <= max_width;
  };
  if (fits(total)) return total;
  // The largest length that fits.
  u32 low = 1;
  u32 high = total;
  while (low < high) {
    const u32 middle = (low + high + 1) / 2;
    if (fits(middle)) {
      low = middle;
    } else {
      high = middle - 1;
    }
  }
  u32 length = low;
  for (u32 i = length; i > length / 2; i--) {
    if (text[i] == ' ') {
      length = i;
      break;
    }
  }
  // Do not cut a character of several bytes.
  while (length > 1 && (static_cast<u8>(text[length]) & 0xC0) == 0x80) {
    length--;
  }
  return length;
}

// Draws a text (UTF-8) at the position, as long as it fits in `max_width`
// pixels. Returns the number of bytes that it drew.
u32 DrawPart(s32 x, s32 y, const c8* text, s32 max_width, Color color) {
  const u32 length = FitLength(text, max_width);
  c8 part[kWrapLength + 1];
  memcpy(part, text, length);
  part[length] = '\0';
  c16 buffer[kWrapLength + 1];
  core::Utils::Format(buffer, u"%s", part);
  DrawMenuText(x, y, buffer, color);
  return length;
}

// Draws a text on two lines at most. A line stops before the right edge of
// the bottom screen (320 pixels).
void DrawWrapped(s32 x, s32 y, const c8* text, Color color) {
  const s32 max_width = 314 - x;
  sys::Graphics::SetTextScale(0.45f, 0.45f);
  const u32 first = DrawPart(x, y, text, max_width, color);
  const c8* rest = text + first;
  while (*rest == ' ') rest++;
  if (*rest != '\0') {
    sys::Graphics::SetTextScale(0.45f, 0.45f);
    DrawPart(x, y + 12, rest, max_width, color);
  }
}

// The help line of an entry without a description.
const c8* GetHint(u8 type, bool has_texts) {
  switch (type) {
    case kTypeMenu:
      return "Press A or touch the button to open the page.";
    case kTypeIdle:
      return "Press A or touch the button to run the action.";
    case kTypeBoolean:
    case kTypeCheatCode:
      return "Press A, Left / Right, or touch On / Off.";
    case kTypeUnicode:
      return "Type the text on the keyboard, then touch OK.";
    case kTypeSeparator:
      return "";
    default:
      return has_texts ? "Press Left / Right, or touch a value."
                       : "Press Left / Right, type a number, or touch a step.";
  }
}

// Returns the number of characters of a UTF-16 text.
u32 GetLength(const c16* text) {
  u32 length = 0;
  while (text[length] != 0) length++;
  return length;
}

} // namespace

MainApplication MainApplication::instance_ = MainApplication();

void MainApplication::DrawTop(sys::Graphics& graphics) {
  if (!IsOpened()) return;

  // Read the background images (one file in each frame), and the icons.
  if (theme_.background_image && !GetTopImage().Prepare()) {
    GetBottomImage().Prepare();
  }
  IconPool::GetInstance().Prepare();

  // Everything is on the bottom screen: the top screen shows the game. Only
  // the filter shows its results here.
  if (painter_->ShowBottom() && !is_filtering_) return;

  painter_->DrawPageBackground(*this);
  painter_->DrawPageItems(*this);
}

void MainApplication::InitializeTouch() {
  // The navigation bar: five large buttons at the bottom edge.
  // Pin is small: it is the least used button.
  static const s16 kNavX[kNavCount] = {4, 70, 136, 180, 252};
  static const s16 kNavWidth[kNavCount] = {64, 64, 40, 70, 64};
  for (u32 i = 0; i < kNavCount; i++) {
    touch_[kTouchSectionUp + i].Initialize(kNavX[i], kNavY, kNavWidth[i],
                                           kNavHeight);
  }
  // The help: the top-right corner. Undo and Reset: on its left, easy to
  // reach with the stylus.
  // The buttons stay on the first line: the name of the entry is under them.
  touch_[kTouchHelp].Initialize(294, 1, 22, 13);
  // Bottom right: "Game" gives the buttons to the game, "Plugin" takes them back.
  touch_[kTouchWalk].Initialize(258, 216, 62, 24);
  touch_[kTouchUndo].Initialize(268, 0, 52, 22);
  touch_[kTouchOff].Initialize(10, kEditorY + 10, 145, 50);
  touch_[kTouchOn].Initialize(165, kEditorY + 10, 145, 50);
  touch_[kTouchRun].Initialize(10, kEditorY + 10, 300, 50);
  // The step buttons, on the right of the keys of the numpad: -1 and +1 on
  // the first row, -10 and +10 on the second row.
  const s32 step_x = 10 + Numpad::kKeysWidth + 6;
  const s32 step_width = (300 - Numpad::kKeysWidth - 6 - 2) / 2;
  const s32 step_y = kEditorY + 24;
  touch_[kTouchMinus1].Initialize(step_x, step_y, step_width, 25);
  touch_[kTouchPlus1].Initialize(step_x + step_width + 2, step_y, step_width,
                                 25);
  touch_[kTouchMinus10].Initialize(step_x, step_y + Numpad::kRowHeight,
                                   step_width, 25);
  touch_[kTouchPlus10].Initialize(step_x + step_width + 2,
                                  step_y + Numpad::kRowHeight, step_width, 25);
  // The radial menu: one button in each direction, from Up, clockwise.
  // The center is (160, 121): the title is above and the credit below.
  // The positions follow the drawing of the screens (19 cm for 320 px).
  static const s16 kRadial[8][2] = {{114, 36}, {212, 66}, {220, 107},
                                    {211, 148}, {114, 179}, {16, 148},
                                    {8, 107},   {16, 66}};
  for (u32 i = 0; i < 8; i++) {
    touch_[kTouchRadial0 + i].Initialize(kRadial[i][0], kRadial[i][1], 93, 25);
  }
  // A grid of 3 columns and 4 rows for the texts of an entry.
  for (u32 i = 0; i < kMaxChoices; i++) {
    touch_[kTouchChoice0 + i].Initialize(10 + (i % 3) * 101,
                                         kEditorY + (i / 3) * 32, 98, 29);
  }
  // The grid of values, then its bar: <, the views, the filter, >.
  for (u32 i = 0; i < kPickerCells; i++) {
    touch_[kTouchPicker0 + i].Initialize(
        kPickerX + (i % kPickerColumns) * kPickerCellWidth,
        kEditorY + (i / kPickerColumns) * kPickerCellHeight, kPickerCellWidth,
        kPickerCellHeight);
  }
  touch_[kTouchPagePrevious].Initialize(10, kPickerBarY, 40,
                                        kPickerBarHeight);
  touch_[kTouchPickerView].Initialize(54, kPickerBarY, 128, kPickerBarHeight);
  touch_[kTouchPickerFilter].Initialize(186, kPickerBarY, 80,
                                        kPickerBarHeight);
  touch_[kTouchPageNext].Initialize(270, kPickerBarY, 40, kPickerBarHeight);
  touch_[kTouchReset].Initialize(212, 0, 52, 22);
  // The buttons of the title bar touch the corners of the screen: easy to hit.
  touch_[kTouchPageBack].Initialize(0, 0, 40, 22);
  touch_[kTouchNoteClose].Initialize(280, 0, 40, 22);
  touch_[kTouchMinimize].Initialize(276, 0, 22, 22);
  touch_[kTouchNote].Initialize(0, 218, 22, 22);
  touch_[kTouchCloseMenu].Initialize(298, 0, 22, 22);
  // Min, Max and Hex: on the right of the bar of the numpad.
  const s32 tool_x = 10 + Numpad::kKeysWidth + 6;
  const s32 tool_width = (300 - Numpad::kKeysWidth - 6 - 4) / 3;
  touch_[kTouchToMin].Initialize(tool_x, kEditorY, tool_width, 20);
  touch_[kTouchToMax].Initialize(tool_x + tool_width + 2, kEditorY,
                                 tool_width, 20);
  touch_[kTouchHex].Initialize(tool_x + 2 * (tool_width + 2), kEditorY,
                               tool_width, 20);
  touch_[kTouchColorKeys].Initialize(
      ColorPicker::kSwitchX, ColorPicker::kSwitchY, ColorPicker::kSwitchWidth,
      ColorPicker::kSwitchHeight);
  numpad_.Initialize(10, kEditorY);
  keyboard_.Initialize(10, kEditorY);
}

void MainApplication::PrepareEditor(const PageItem& entry) {
  switch (GetEditor(entry)) {
    case Editor::kNumber: {
      // The hexadecimal mode stays for the next entries, but only for the
      // whole numbers. It shows the bytes of the value.
      if (!entry.IsInteger()) numpad_.SetHex(false);
      // The field starts empty: the player types the new number.
      numpad_.SetInput(u"", entry.IsSigned(), entry.IsDecimal());
      is_sliding_ = false;
      break;
    }
    case Editor::kText:
      // The field starts empty: the player types the new text.
      keyboard_.SetInput(u"", entry.GetTextCapacity());
      break;
    case Editor::kPicker:
      PreparePicker(entry, GetSelectedIndex());
      break;
    case Editor::kColor: {
      void* color;
      bool is_byte;
      if (GetColorTarget(entry, color, is_byte)) {
        color_picker_.Sync(ReadColor(color, is_byte));
      }
      color_picker_.ResetTouch();
      break;
    }
    default:
      break;
  }
}

bool MainApplication::GetColorTarget(const PageItem& entry, void*& color,
                                     bool& is_byte) const {
  if (contexts_count_ == 0) return false;
  const MenuContext& ctx = contexts_[contexts_count_ - 1];
  if (ctx.args == nullptr) return false;
  uptr size;
  if (ctx.load_menu == LoadColorPage) {
    is_byte = false;
    size = sizeof(Color);
  } else if (ctx.load_menu == LoadColor8Page) {
    is_byte = true;
    size = sizeof(Color8);
  } else {
    return false;
  }
  // The four values of the color are the entries of the page.
  const uptr offset = (uptr)entry.GetAddress() - (uptr)ctx.args;
  if (offset >= size) return false;
  color = ctx.args;
  return true;
}

Color MainApplication::ReadColor(const void* color, bool is_byte) {
  if (!is_byte) return *static_cast<const Color*>(color);
  const Color8& bytes = *static_cast<const Color8*>(color);
  return Color(bytes.r / 255.0f, bytes.g / 255.0f, bytes.b / 255.0f,
               bytes.a / 255.0f);
}

void MainApplication::WriteColor(void* color, bool is_byte,
                                 const Color& value) {
  if (!is_byte) {
    *static_cast<Color*>(color) = value;
    return;
  }
  Color8& bytes = *static_cast<Color8*>(color);
  bytes.r = (u8)(value.r * 255.0f + 0.5f);
  bytes.g = (u8)(value.g * 255.0f + 0.5f);
  bytes.b = (u8)(value.b * 255.0f + 0.5f);
  bytes.a = (u8)(value.a * 255.0f + 0.5f);
}

void MainApplication::SaveColorUndo(const PageItem& entry, u32 index) {
  void* color;
  bool is_byte;
  if (!GetColorTarget(entry, color, is_byte)) return;
  PushUndo(entry, index, color, is_byte ? sizeof(Color8) : sizeof(Color));
}

bool MainApplication::HasValueAction(const PageItem& entry, Editor editor) {
  return entry.HasCallback() && !entry.IsReadOnly() && entry.HasValue() &&
         (editor == Editor::kPicker || editor == Editor::kChoices ||
          editor == Editor::kNumber || editor == Editor::kText);
}

MainApplication::Editor MainApplication::GetEditor(
    const PageItem& entry) const {
  if (entry.IsReadOnly() && entry.GetType() != kTypeMenu) {
    return entry.HasCallback() ? Editor::kRun : Editor::kNone;
  }
  switch (entry.GetType()) {
    case kTypeSeparator:
      return Editor::kNone;
    case kTypeUnicode:
      return Editor::kText;
    case kTypeMenu:
      return Editor::kRun;
    case kTypeIdle:
      return entry.HasCallback() ? Editor::kRun : Editor::kNone;
    case kTypeBoolean:
    case kTypeCheatCode:
      return Editor::kSwitch;
    default:
      break;
  }
  if (!is_color_numpad_) {
    void* color;
    bool is_byte;
    if (GetColorTarget(entry, color, is_byte)) return Editor::kColor;
  }
  if (UsesPicker(entry)) return Editor::kPicker;
  const u32 size = entry.GetArraySize();
  if (size != 0 && size <= kMaxChoices) return Editor::kChoices;
  return entry.HasValue() ? Editor::kNumber : Editor::kNone;
}

void MainApplication::DrawLabel(s32 x, s32 y, const c16* text,
                                Color color) const {
  color.a *= fade_;
  DrawMenuText(x, y, text, color);
}

void MainApplication::DrawTouch(TouchId id, const c16* label, bool is_active,
                                bool is_enabled) const {
  const Button& button = touch_[id];
  const s32 x = button.GetX() + draw_dx_;
  const s32 y = button.GetY() + draw_dy_;
  const s32 width = button.GetWidth();
  const s32 height = button.GetHeight();
  const bool is_down = is_enabled && button.IsDown();

  // One rectangle for each button. A pressed button sinks by one pixel.
  Color fill = is_active || is_down ? theme_.selected_text_color
                                    : theme_.unselected_text_color;
  // As in Sango Studio: a chosen button is blue with a white text.
  fill.a = (is_down ? 0.8f : (is_active ? 1.0f : 0.12f)) * fade_;
  const s32 inset = is_down ? 1 : 0;
  DrawPill(x + inset, y + inset, width - 2 * inset, height - 2 * inset, fill);
  // The label is in the center of the button.
  c16 expanded[96];
  label = ExpandButtons(label, expanded, SIZE(expanded));
  sys::Graphics::SetTextScale(0.5f, 0.5f);
  // A long label gets smaller to stay inside its button.
  const s32 full_width = sys::Graphics::GetTextWidth(label);
  if (full_width > width - 10) {
    const f32 scale = 0.5f * (width - 10) / full_width;
    sys::Graphics::SetTextScale(scale, scale);
  }
  s32 label_x = x + (width - sys::Graphics::GetTextWidth(label)) / 2;
  if (label_x < x + 2) label_x = x + 2;
  Color text = is_active || is_down ? Color(1, 1, 1, 1)
                                    : theme_.unselected_text_color;
  if (!is_enabled) text.a *= 0.35f;
  // The glyphs sit low in their box: lift the text to center it.
  DrawLabel(label_x, y + (height - 12) / 2 - 2, label, text);
}

void MainApplication::DrawBottom(sys::Graphics& graphics) {
  DrawBottomPage(graphics);
  if (!IsOpened() && is_minimized_ && sys::Graphics::CanDraw()) DrawIcon();
  // The message is over everything, even when the page has no entry.
  if (IsOpened() && !IsWalking() && painter_->ShowBottom() &&
      toast_frames_ != 0) {
    DrawToast();
  }
}

void MainApplication::DrawToast() const {
  // A box in the middle of the screen, in the color of the selection. The last
  // frames fade out.
  const f32 fade = toast_frames_ < 30 ? toast_frames_ / 30.0f : 1.0f;
  Color box = theme_.selected_text_color;
  box.a = 0.92f * fade;
  // At the very bottom of the screen.
  sys::Graphics::DrawRect(8, 196, 304, 40, box);
  Color text = Color(1, 1, 1, fade);
  sys::Graphics::SetTextScale(0.55f, 0.55f);
  const s32 x = 160 - sys::Graphics::GetTextWidth(toast_) / 2;
  DrawLabel(x < 14 ? 14 : x, 208, toast_, text);
}

void MainApplication::DrawBottomPage(sys::Graphics& graphics) {
  painter_->DrawBottomOverlay(graphics);

  if (!IsOpened() || !painter_->ShowBottom()) return;

  // The opening and the closing fade the screen: 100 % transparent at the
  // first frame.
  fade_ = (anim_fades_ && theme_.animations) ? AnimProgress() : 1.0f;
  // The image of the theme, then the color of the theme over it.
  if (theme_.background_image) {
    GetBottomImage().DrawCentered(
        320, 240, Color(1, 1, 1, theme_.background_image_opacity * fade_));
  }
  Color background = theme_.background_color;
  background.a *= fade_;
  sys::Graphics::FillScreen(background);
  if (is_radial_open_) {
    DrawRadial();
    return;
  }
  if (entries_count_ == 0) return;

  const u32 index = GetSelectedIndex();
  const PageItem& entry = entries_[index];
  const Editor editor = GetEditor(entry);
  if (is_filtering_) {
    DrawFilterKeyboard(entry);
    return;
  }
  if (is_note_open_) {
    DrawNote();
    return;
  }
  if (is_help_open_) {
    DrawHelp(editor);
    return;
  }

  // A list or a circle fills the screen: no title, no buttons, no footer.
  if (UsesList() && !is_context_open_) {
    if (is_pie_) {
      DrawPie(is_picked_ ? index : 0xFFFF);
    } else {
      DrawList(is_picked_ ? index : 0xFFFF);
    }
    DrawPageBack();
    draw_dx_ = SlideOffset(kTouchMinimize);
    DrawTouch(kTouchMinimize, u"-", false);
    draw_dx_ = 0;
    DrawCloseCross(kTouchCloseMenu);
    DrawTouch(kTouchWalk, IsWalking() ? u"Plugin" : u"Game", IsWalking());
    if (HasNote()) {
      draw_dx_ = SlideOffset(kTouchNote);
      DrawTouch(kTouchNote, u"?", false);
      draw_dx_ = 0;
    }
    DrawScreenFrame();
    return;
  }

  c16 buffer[BUFFER_SIZE];

  // The title bar: the name of the entry (the value under the stylus in a
  // list of values), and Undo and Reset when they can work.
  const bool has_reset = IsChanged(index) && entry.CanWriteValue();
  if (undo_count_ != 0) {
    core::Utils::Format(buffer, u"Undo %u", undo_count_);
    DrawTouch(kTouchUndo, buffer, false);
  }
  if (has_reset) DrawTouch(kTouchReset, u"Reset", false);
  c16 title[96];
  if (editor == Editor::kPicker && picker_hover_ >= 0) {
    c16 name[48];
    NameList::GetName(entry, picker_hover_, name, SIZE(name));
    core::Utils::Format(title, u"%ls (%d)", name, picker_hover_);
  } else {
    core::Utils::Format(title, u"%s", entry.GetName());
  }

  // The editor of the value, or the menu of the entry.
  const s32 value_index = entry.HasValue() ? entry.GetIndex() : -1;
  switch (is_context_open_ ? Editor::kNone : editor) {
    case Editor::kRun: {
      const bool needs_confirm = entry.NeedsConfirm();
      DrawTouch(kTouchRun,
                entry.GetType() == kTypeMenu
                    ? u"Open the page   {A}"
                    : (needs_confirm ? u"Hold to run   (hold {X})"
                                     : u"Run   {X}"),
                false);
      // The progress of the long press.
      if (needs_confirm && confirm_frames_ != 0 && confirm_index_ == index) {
        const Button& run = touch_[kTouchRun];
        Color fill = theme_.selected_text_color;
        fill.a = 0.5f;
        sys::Graphics::DrawRect(
            run.GetX(), run.GetY() + run.GetHeight() - 6,
            run.GetWidth() * confirm_frames_ / kConfirmFrames, 6, fill);
      }
      break;
    }
    case Editor::kSwitch: {
      const bool has_texts = entry.GetArraySize() == 2;
      core::Utils::Format(buffer, u"%s", has_texts ? entry.GetArray()[0] : "Off");
      DrawTouch(kTouchOff, buffer, value_index == 0);
      core::Utils::Format(buffer, u"%s", has_texts ? entry.GetArray()[1] : "On");
      DrawTouch(kTouchOn, buffer, value_index != 0);
      break;
    }
    case Editor::kChoices: {
      const u32 size = entry.GetArraySize();
      for (u32 i = 0; i < size; i++) {
        core::Utils::Format(buffer, u"%s", entry.GetArray()[i]);
        DrawTouch((TouchId)(kTouchChoice0 + i), buffer,
                  (u32)value_index % size == i);
      }
      break;
    }
    case Editor::kNumber: {
      numpad_.Draw();
      DrawTouch(kTouchMinus1, u"-1", false);
      DrawTouch(kTouchPlus1, u"+1", false);
      DrawTouch(kTouchMinus10, u"-10", false);
      DrawTouch(kTouchPlus10, u"+10", false);
      const bool is_integer = entry.IsInteger();
      void* color;
      bool is_byte;
      // On a page of colors, the Hex key goes back to the color picker.
      const bool is_color = GetColorTarget(entry, color, is_byte);
      DrawTouch(kTouchToMin, u"Min", false, is_integer);
      DrawTouch(kTouchToMax, u"Max", false, is_integer);
      if (is_color) {
        DrawTouch(kTouchHex, u"Picker", false);
      } else {
        DrawTouch(kTouchHex, u"Hex", numpad_.IsHex(), is_integer);
      }
      // The slider: the bar of the numpad fills to the place of the value.
      s64 min;
      s64 max;
      const Button& bar = numpad_.GetBar();
      if (HasSlider(entry) && entry.GetRange(min, max) && max > min) {
        s64 value = is_sliding_ ? slide_value_ : entry.ReadNumber();
        if (value < min) value = min;
        if (value > max) value = max;
        Color fill = theme_.selected_text_color;
        fill.a = is_sliding_ ? 0.45f : 0.25f;
        sys::Graphics::DrawRect(
            bar.GetX(), bar.GetY() + bar.GetHeight() - 4,
            (s32)(bar.GetWidth() * (value - min) / (max - min)), 4, fill);
      }
      // The limits of the value, at the right of the bar.
      s32 limit_min;
      s32 limit_max;
      const bool has_min = entry.GetMin(limit_min);
      const bool has_max = entry.GetMax(limit_max);
      if (has_min && has_max) {
        core::Utils::Format(buffer, u"%d-%d", limit_min, limit_max);
      } else if (has_min) {
        core::Utils::Format(buffer, u"%d+", limit_min);
      } else if (has_max) {
        core::Utils::Format(buffer, u"<= %d", limit_max);
      }
      if (has_min || has_max) {
        sys::Graphics::SetTextScale(0.4f, 0.4f);
        sys::Graphics::DrawText(
            bar.GetX() + bar.GetWidth() - 4 -
                sys::Graphics::GetTextWidth(buffer),
            bar.GetY() + 5, buffer, theme_.unselected_text_color);
      }
      break;
    }
    case Editor::kText:
      keyboard_.Draw();
      break;
    case Editor::kPicker:
      DrawPicker(entry, value_index);
      break;
    case Editor::kColor:
      color_picker_.Draw();
      DrawTouch(kTouchColorKeys, u"Type the values", false);
      break;
    default:
      break;
  }
  if (is_context_open_) DrawContext(entry);

  DrawPageBack();
  DrawScreenFrame(title);
}

void MainApplication::DescribeState(c8* out, u32 size) const {
  if (size == 0) return;
  out[0] = '\0';
  strncat(out, "Menu", size - 1);
  for (u32 i = 1; i < contexts_count_; i++) {
    const c8* title = contexts_[i].title;
    if (title == nullptr) continue;
    strncat(out, " > ", size - strlen(out) - 1);
    strncat(out, title, size - strlen(out) - 1);
  }
  if (entries_count_ == 0) return;
  const MenuContext& ctx = contexts_[contexts_count_ > 0 ? contexts_count_ - 1
                                                         : 0];
  const u32 index = ctx.cursor + ctx.offset;
  if (index >= entries_count_) return;
  const PageItem& entry = entries_[index];
  const c8* name = entry.GetName();
  const u32 used = strlen(out);
  snprintf(out + used, size - used, " | entry %u/%u \"%s\" | editor %u",
           (unsigned)index, (unsigned)entries_count_,
           name != nullptr ? name : "", (unsigned)GetEditor(entry));
}

void MainApplication::DrawFooter() const {
  c16 buffer[160];
  // The state of the game, for the developers. Unmangle() returns the same
  // buffer each time: copy the name of the process before the next call.
  uptr vtable = 0;
  c8 process_name[64];
  strncpy(process_name,
          core::Utils::Unmangle(
              core::ProcessManager::GetInstance().GetCurrentProcessName(
                  vtable)),
          sizeof(process_name) - 1);
  process_name[sizeof(process_name) - 1] = '\0';
  const char* event_name = core::Utils::Unmangle(
      core::EventManager::GetInstance().GetCurrentEventName(vtable));
  core::Utils::Format(
      buffer, u"Process: %s  |  Event: %s",
      process_name[0] != '\0' ? process_name : "None",
      event_name != nullptr && event_name[0] != '\0' ? event_name : "None");
  sys::Graphics::SetTextScale(0.4f, 0.4f);
  Color dim = theme_.unselected_text_color;
  dim.a *= 0.5f;
  sys::Graphics::DrawText(6, kFooterY, buffer, dim);
}

void MainApplication::DrawNavigation(bool is_pinned) const {
  // The navigation bar. Each button also shows its key.
  // On the grid of values, L and R turn the pages of the grid.
  const bool is_grid = editor_ == Editor::kPicker;
  DrawTouch(kTouchSectionUp, is_grid ? u"{L} Page <" : u"{L} Prev.", false);
  DrawTouch(kTouchSectionDown, is_grid ? u"{R} Page >" : u"{R} Next", false);
  DrawTouch(kTouchPin, is_pinned ? u"Unpin" : u"Pin", is_pinned);
  DrawTouch(kTouchSearch, u"Search", is_search_page_);
  DrawTouch(kTouchBack, u"{B} Back", false);
}

namespace {
constexpr u32 kMaxClosedCallbacks = 4;
MainApplication::page_closed_callback_t
    page_closed_callbacks[kMaxClosedCallbacks] = {};

void NotifyPageClosed(menu_callback_t page) {
  for (auto callback : page_closed_callbacks) {
    if (callback != nullptr) callback(page);
  }
}
} // namespace

void MainApplication::SetPageClosedCallback(page_closed_callback_t callback) {
  for (auto& slot : page_closed_callbacks) {
    if (slot == callback) return;
  }
  for (auto& slot : page_closed_callbacks) {
    if (slot == nullptr) {
      slot = callback;
      return;
    }
  }
}

void MainApplication::ForceClose() {
  if (is_opened_) {
    for (u32 i = contexts_count_; i > 0; i--) {
      NotifyPageClosed(contexts_[i - 1].load_menu);
    }
  }
  theme_.Play(IsOpened() ? theme_.close_sound : theme_.open_sound);
  if (IsOpened()) SaveSettings();
  is_opened_ = false;
  is_walking_ = 0;
  is_radial_open_ = 0;
  core::DevicePatch::GetInstance().use_redirection = is_opened_;
}

bool MainApplication::RefreshIfPlaceChanged() {
  const bool is_overworld = core::ProcessManager::IsOverworldActive();
  const u32 key =
      is_overworld ? overworld::MapManager::GetInstance().GetMapId() : 0xFFFFFFFE;
  if (key == place_key_) return false;
  const bool is_first = place_key_ == 0xFFFFFFFF;
  place_key_ = key;
  // The first call (the menu opens) always builds the page again.
  (void)is_first;
  Refresh();
  return true;
}

void MainApplication::SetWalking(bool is_walking) {
  if (is_walking == static_cast<bool>(is_walking_)) return;
  is_walking_ = is_walking;
  is_radial_open_ = 0;
  is_context_open_ = false;
  is_help_open_ = false;
  // The game sees the buttons only in walk mode.
  core::DevicePatch::GetInstance().use_redirection = !is_walking;
  theme_.Play(is_walking ? theme_.open_sound : theme_.close_sound);
  for (u32 i = 0; i < kTouchMax; i++) touch_[i].Reset();
}

void MainApplication::ReadTouch(const PageItem& entry, Input& input) {
  if (!painter_->ShowBottom()) return;

  const Editor editor = GetEditor(entry);
  const u8 index = GetSelectedIndex();
  if (editor != editor_ || index != touch_index_) {
    // A touch that started on a different entry does not count.
    for (u32 i = 0; i < kTouchMax; i++) touch_[i].Reset();
    editor_ = editor;
    touch_index_ = index;
  }

  // The only fixed button is the small one for Back (and Undo / Reset in
  // the title bar of an editor).
  if (contexts_count_ > 1) {
    touch_[kTouchPageBack].Update();
    if (touch_[kTouchPageBack].IsReleased()) input.back = true;
  }
  if (UsesList()) {
    touch_[kTouchMinimize].Update();
    touch_[kTouchCloseMenu].Update();
    touch_[kTouchWalk].Update();
    // Like the close button: it works even when no line is selected.
    if (touch_[kTouchWalk].IsReleased()) {
      SetWalking(true);
      return;
    }
    if (HasNote()) {
      touch_[kTouchNote].Update();
      if (touch_[kTouchNote].IsReleased()) OpenNote();
    }
    if (touch_[kTouchMinimize].IsReleased()) CloseMenu(true);
    if (touch_[kTouchCloseMenu].IsReleased()) CloseMenu(false);
    return;
  }
  if (undo_count_ != 0) {
    touch_[kTouchUndo].Update();
    if (touch_[kTouchUndo].IsReleased()) input.undo = true;
  }
  if (IsChanged(index) && entry.CanWriteValue()) {
    touch_[kTouchReset].Update();
    if (touch_[kTouchReset].IsReleased()) input.reset = true;
  }

  // The list uses the whole bottom screen: no editor buttons.
  if (UsesList()) return;
  switch (editor) {
    case Editor::kRun:
      touch_[kTouchRun].Update();
      if (touch_[kTouchRun].IsReleased()) input.run = true;
      break;
    case Editor::kSwitch:
      touch_[kTouchOff].Update();
      touch_[kTouchOn].Update();
      if (touch_[kTouchOff].IsReleased()) input.choice = 0;
      if (touch_[kTouchOn].IsReleased()) input.choice = 1;
      break;
    case Editor::kChoices:
      for (u32 i = 0; i < entry.GetArraySize(); i++) {
        touch_[kTouchChoice0 + i].Update();
        if (touch_[kTouchChoice0 + i].IsReleased()) input.choice = i;
      }
      break;
    case Editor::kPicker:
      ReadPickerTouch(entry, input);
      break;
    case Editor::kColor:
      touch_[kTouchColorKeys].Update();
      if (touch_[kTouchColorKeys].IsReleased()) {
        theme_.Play(theme_.next_sound);
        is_color_numpad_ = true;
        needs_prepare_ = true;
      }
      break;
    case Editor::kNumber: {
      static const s32 kSteps[] = {-10, -1, 1, 10};
      for (u32 i = 0; i < 4; i++) {
        touch_[kTouchMinus10 + i].Update();
        if (touch_[kTouchMinus10 + i].IsReleased()) input.step = kSteps[i];
      }
      ReadNumberTouch(entry, input);
      break;
    }
    default:
      break;
  }
}

void MainApplication::ReadNumberTouch(const PageItem& entry, Input& input) {
  // On a page of colors, the Hex key goes back to the color picker.
  touch_[kTouchHex].Update();
  void* color;
  bool is_byte;
  if (touch_[kTouchHex].IsReleased() && GetColorTarget(entry, color, is_byte)) {
    theme_.Play(theme_.next_sound);
    is_color_numpad_ = false;
    needs_prepare_ = true;
    return;
  }
  s64 min;
  s64 max;
  if (!entry.GetRange(min, max)) return;
  touch_[kTouchToMin].Update();
  touch_[kTouchToMax].Update();
  if (touch_[kTouchToMin].IsReleased()) {
    input.has_number = true;
    input.number = min;
  }
  if (touch_[kTouchToMax].IsReleased()) {
    input.has_number = true;
    input.number = max;
  }
  if (touch_[kTouchHex].IsReleased()) {
    theme_.Play(theme_.next_sound);
    numpad_.SetHex(!numpad_.IsHex());
    needs_prepare_ = true;
  }

  // The slider: the stylus moves on the bar, and the value applies when the
  // stylus leaves the screen. The bar shows the value under the stylus.
  sys::TouchScreen& touch_screen = sys::TouchScreen::GetInstance();
  const bool is_down = touch_screen.IsDown();
  const Button& bar = numpad_.GetBar();
  if (!HasSlider(entry) || max <= min) {
    slider_was_down_ = is_down;
    return;
  }
  if (is_down) {
    const s32 x = touch_screen.GetX();
    const s32 y = touch_screen.GetY();
    if (!slider_was_down_) {
      is_sliding_ = x >= (s32)bar.GetX() &&
                    x <= (s32)(bar.GetX() + bar.GetWidth()) &&
                    y >= (s32)bar.GetY() &&
                    y <= (s32)(bar.GetY() + bar.GetHeight());
    }
    if (is_sliding_) {
      s32 position = x - (s32)bar.GetX();
      if (position < 0) position = 0;
      if (position > (s32)bar.GetWidth()) position = bar.GetWidth();
      const s64 value = min + (max - min) * position / (s32)bar.GetWidth();
      if (value != slide_value_ || !slider_was_down_) {
        slide_value_ = value;
        c16 text[32];
        core::Utils::Format(text, u"%lld", value);
        numpad_.SetInput(text, entry.IsSigned(), entry.IsDecimal());
      }
    }
  } else if (slider_was_down_ && is_sliding_) {
    is_sliding_ = false;
    input.has_number = true;
    input.number = slide_value_;
  }
  slider_was_down_ = is_down;
}

bool MainApplication::HasSlider(const PageItem& entry) {
  s64 min;
  s64 max;
  // A wide range moves too fast under the stylus: the numpad is better.
  return entry.GetRange(min, max) && max - min <= 0xFFFF && !entry.IsReadOnly();
}

// The settings, the open and close button, and the walk mode. Returns true
// when the frame of the menu ends here.
bool MainApplication::UpdateOpenState(sys::Controller& controller) {
  // The settings file gives the theme and the buttons of the menu: read it
  // before the first frame of the menu.
  if (!are_settings_loaded_) {
    LoadSettings();
    // The first page loaded before the settings: build it again with the
    // pins and the theme.
    if (entries_count_ != 0) Refresh();
  }

  // The maker of the ROM turned the menu off: the buttons go to the game.
  if (RomInfo::IsMenuDisabled()) return true;

  // The menu cannot draw in this part of the game (for example the menu of
  // the Pokemon): it stays closed, and the buttons go to the game.
  if (!sys::Graphics::CanDraw()) {
    if (IsOpened()) {
      SaveSettings();
      is_opened_ = 0;
      is_walking_ = 0;
      is_radial_open_ = 0;
      is_closing_ = false;
      anim_dir_ = 0;
      core::DevicePatch::GetInstance().use_redirection = false;
    } else if (AreKeysReleased(controller)) {
      theme_.Play(theme_.error_sound);
    }
    return true;
  }

  bool wants_toggle = AreKeysReleased(controller);
  // A tap on the icon opens the menu again.
  if (!IsOpened() && is_minimized_ && UpdateIcon()) wants_toggle = true;
  if (wants_toggle) {
    if (IsOpened()) {
      RequestClose(false);
      return true;
    }
    theme_.Play(theme_.open_sound);
    is_opened_ = 1;
    is_minimized_ = false;
    StartAnim(true);
    is_walking_ = 0;
    is_radial_open_ = 0;
    // The map can change while the menu is closed: the entries of the page
    // point to data that is gone. Build the page again.
    if (contexts_count_ > 0) {
      place_key_ = 0xFFFFFFFF;
      RefreshIfPlaceChanged();
    }
    core::DevicePatch::GetInstance().use_redirection = is_opened_;
    return true;
  }

  if (!IsOpened()) return true;
  StepAnimations();
  // The animation of the page, of the opening and of the closing.
  if (anim_dir_ > 0) {
    if (++anim_ >= kPieAnimFrames) {
      anim_ = kPieAnimFrames;
      anim_dir_ = 0;
      anim_fades_ = false;
    }
  } else if (anim_dir_ < 0) {
    if (anim_ > 0) anim_--;
    if (anim_ == 0) {
      if (is_closing_) {
        FinishClose(close_minimizing_);
        return true;
      }
      anim_dir_ = 0;
    }
  }
  // The menu does not read the keys while it closes.
  if (is_closing_) return true;
  ItemCategories::Step();

  return false;
}

// The help of the controls: B, A or a touch closes it.
void MainApplication::CloseMenu(bool is_minimizing) {
  RequestClose(is_minimizing);
}

void MainApplication::RequestClose(bool is_minimizing) {
  if (is_closing_) return;
  theme_.Play(theme_.close_sound);
  if (!theme_.animations) {
    FinishClose(is_minimizing);
    return;
  }
  // The same animation as the opening, backwards.
  is_closing_ = true;
  close_minimizing_ = is_minimizing;
  anim_dir_ = -1;
  anim_fades_ = true;
}

void MainApplication::FinishClose(bool is_minimizing) {
  SaveSettings();
  is_opened_ = 0;
  is_walking_ = 0;
  is_radial_open_ = 0;
  is_closing_ = false;
  anim_ = kPieAnimFrames;
  anim_dir_ = 0;
  anim_fades_ = false;
  is_minimized_ = is_minimizing;
  is_icon_touch_ = false;
  core::DevicePatch::GetInstance().use_redirection = false;
}

s16 MainApplication::SlideOffset(TouchId id) const {
  const Button& button = touch_[id];
  return static_cast<s16>(-(1.0f - AnimEase()) *
                          (button.GetX() + button.GetWidth()));
}

bool MainApplication::UpdateIcon() {
  constexpr s32 kIconSize = 28;
  sys::TouchScreen& touch = sys::TouchScreen::GetInstance();
  const bool is_down = touch.IsDown();
  const s32 x = touch.GetX();
  const s32 y = touch.GetY();
  if (is_down && !is_icon_touch_) {
    if (x >= icon_x_ && x < icon_x_ + kIconSize && y >= icon_y_ &&
        y < icon_y_ + kIconSize) {
      is_icon_touch_ = true;
      is_icon_moved_ = false;
      icon_grab_x_ = static_cast<s16>(x - icon_x_);
      icon_grab_y_ = static_cast<s16>(y - icon_y_);
    }
    return false;
  }
  if (is_down && is_icon_touch_) {
    s32 new_x = x - icon_grab_x_;
    s32 new_y = y - icon_grab_y_;
    if (new_x < 0) new_x = 0;
    if (new_y < 0) new_y = 0;
    if (new_x > 320 - kIconSize) new_x = 320 - kIconSize;
    if (new_y > 240 - kIconSize) new_y = 240 - kIconSize;
    const s32 dx = new_x - icon_x_;
    const s32 dy = new_y - icon_y_;
    if (dx > 3 || dx < -3 || dy > 3 || dy < -3) is_icon_moved_ = true;
    if (is_icon_moved_) {
      icon_x_ = static_cast<s16>(new_x);
      icon_y_ = static_cast<s16>(new_y);
    }
    return false;
  }
  if (!is_down && is_icon_touch_) {
    is_icon_touch_ = false;
    return !is_icon_moved_;
  }
  return false;
}

void MainApplication::DrawIcon() const {
  DrawLogo(icon_x_, icon_y_, 28, is_icon_touch_ ? 1.0f : 0.85f);
}

bool MainApplication::HasNote() const {
  if (!is_picked_ || is_note_open_ || is_context_open_) return false;
  const MenuContext& ctx = contexts_[contexts_count_ - 1];
  const u32 index = ctx.cursor + ctx.offset;
  return index < entries_count_ && entries_[index].GetDescription() != nullptr;
}

void MainApplication::OpenNote() {
  const PageItem& entry = GetSelectedEntry();
  if (!is_picked_ || entry.GetDescription() == nullptr) return;
  theme_.Play(theme_.confirm_sound);
  is_note_open_ = true;
  for (u32 i = 0; i < kTouchMax; i++) touch_[i].Reset();
}

void MainApplication::UpdateNote(sys::Controller& controller) {
  touch_[kTouchNoteClose].Update();
  if (touch_[kTouchNoteClose].IsReleased() ||
      controller.IsKeyReleased(Key::kB) || controller.IsKeyReleased(Key::kA) ||
      controller.IsKeyReleased(Key::kY) || controller.IsKeyReleased(Key::kX)) {
    theme_.Play(theme_.close_sound);
    is_note_open_ = false;
    for (u32 i = 0; i < kTouchMax; i++) touch_[i].Reset();
  }
}

void MainApplication::DrawNote() const {
  const MenuContext& ctx = contexts_[contexts_count_ - 1];
  const PageItem& entry = entries_[ctx.cursor + ctx.offset];
  const c8* text = entry.GetDescription();
  Color ink = theme_.unselected_text_color;
  s32 y = 50;
  while (text != nullptr && *text != '\0' && y < 196) {
    sys::Graphics::SetTextScale(0.55f, 0.55f);
    const u32 length = DrawPart(14, y, text, 292, ink);
    if (length == 0) break;
    text += length;
    while (*text == ' ') text++;
    y += 16;
  }
  DrawCloseCross(kTouchNoteClose);
  c16 title[96];
  core::Utils::Format(title, u"%s", entry.GetName());
  DrawScreenFrame(title);
}

void MainApplication::UpdateHelp(sys::Controller& controller) {
  sys::TouchScreen& touch_screen = sys::TouchScreen::GetInstance();
  static bool was_down = false;
  const bool is_down = touch_screen.IsDown();
  if (controller.IsKeyReleased(Key::kB) ||
      controller.IsKeyReleased(Key::kA) || (was_down && !is_down)) {
    theme_.Play(theme_.close_sound);
    is_help_open_ = false;
    for (u32 i = 0; i < kTouchMax; i++) touch_[i].Reset();
  }
  was_down = is_down;
}

// The numpad, the keyboard or the color picker of the bottom screen. Returns
// true when the search built the page again: the frame ends here.
bool MainApplication::UpdateBottomEditor(PageItem& entry, Editor editor,
                                         u8 index) {
  if (painter_->ShowBottom()) {
    if (editor == Editor::kText) {
      keyboard_.Update();
      // The search shows its results while the player types.
      if (is_search_page_ && index == 0) {
        const c16* typed = keyboard_.GetInput();
        u32 i = 0;
        while (i + 1 < kQueryLength && typed[i] == search_query_[i] &&
               typed[i] != 0) {
          i++;
        }
        if (typed[i] != search_query_[i]) {
          memset(search_query_, 0, sizeof(search_query_));
          for (i = 0; i + 1 < kQueryLength && typed[i] != 0; i++) {
            search_query_[i] = typed[i];
          }
          Refresh();
          return true;
        }
      }
    } else if (editor == Editor::kNumber) {
      numpad_.Update();
    } else if (editor == Editor::kColor) {
      void* color;
      bool is_byte;
      if (GetColorTarget(entry, color, is_byte)) {
        color_picker_.Sync(ReadColor(color, is_byte));
        if (color_picker_.Update()) {
          // One Undo cancels the whole touch of the stylus.
          if (color_picker_.IsStarted()) SaveColorUndo(entry, index);
          WriteColor(color, is_byte, color_picker_.GetColor());
          RunOnChange(index);
        }
      }
    }
  }

  return false;
}

// Reads the buttons and the touch screen into `input`. Returns true when a
// long press of Y or X opened a menu: the frame ends here.
bool MainApplication::ReadInput(sys::Controller& controller,
                                const PageItem& entry, Editor editor,
                                Input& input) {
  // Read the buttons and the touch screen.
  if (controller.IsKeyDown(Key::kUp) || controller.IsKeyDown(Key::kDown)) {
    hold_frames_++;
  } else {
    hold_frames_ = 0;
  }
  if (controller.IsKeyDown(Key::kLeft) || controller.IsKeyDown(Key::kRight)) {
    hold_step_frames_++;
  } else {
    hold_step_frames_ = 0;
  }
  const s32 speed = hold_frames_ > theme_.fast_delay ? 3 : 1;
  // A held Left / Right changes a number faster. A list of texts stays slow.
  const s32 step = (hold_step_frames_ > theme_.fast_delay &&
                    editor == Editor::kNumber)
                     ? 10
                     : 1;
  // The numpad and the keyboard exist only in the editor view: in a list or a
  // circle, X and OK must not write their old text into the entry.
  const bool is_typing =
      !UsesList() && (editor == Editor::kNumber || editor == Editor::kText);
  if (controller.IsKeyRepeated(Key::kDown)) input.move = speed;
  if (controller.IsKeyRepeated(Key::kUp)) input.move = -speed;
  if (controller.IsKeyRepeated(Key::kL)) input.section = -1;
  if (controller.IsKeyRepeated(Key::kR)) input.section = 1;
  if (controller.IsKeyRepeated(Key::kRight)) input.step = step;
  if (controller.IsKeyRepeated(Key::kLeft)) input.step = -step;
  // The Circle Pad does what the D-pad does: it moves the selection (and the
  // pie reads it by itself). The first push counts at once, a held push
  // repeats like a held key.
  if (!is_pie_) {
    f32 stick_x = 0.0f;
    f32 stick_y = 0.0f;
    sys::Stick::Read(&stick_x, &stick_y);
    s32 direction = -1;
    if (std::fabs(stick_y) > 0.6f && std::fabs(stick_y) >= std::fabs(stick_x)) {
      direction = stick_y > 0 ? 0 : 2;
    } else if (std::fabs(stick_x) > 0.6f) {
      direction = stick_x > 0 ? 1 : 3;
    }
    if (direction != stick_direction_) {
      stick_direction_ = static_cast<s8>(direction);
      stick_hold_ = 0;
    } else if (stick_hold_ < 255) {
      stick_hold_++;
    }
    if (direction >= 0) {
      const bool fires = stick_hold_ == 0 ||
                         (stick_hold_ > 18 && (stick_hold_ - 18) % 4 == 0);
      if (fires) {
        if (direction == 0) input.move = -1;
        if (direction == 2) input.move = 1;
        if (direction == 1) input.step = 1;
        if (direction == 3) input.step = -1;
      }
    }
  }
  // Right opened a folder: the page that opens ignores Right until it is
  // released, so the held key does not go on into the folder.
  if (right_wait_release_) {
    if (controller.IsKeyDown(Key::kRight) || stick_direction_ == 1) {
      input.step = 0;
    } else {
      right_wait_release_ = false;
    }
  }
  if (controller.IsKeyReleased(Key::kB)) input.back = true;
  if (controller.IsKeyReleased(Key::kA)) input.run = true;
  // An entry with a value and an action: A opens the editor of the value, X runs the action. (A tap of the stylus runs the action,
  // a long touch opens the editor.)
  if (HasValueAction(entry, editor)) {
    if (controller.IsKeyReleased(Key::kA)) {
      input.run = false;
      input.edit = true;
    }
    if (controller.IsKeyReleased(Key::kX)) input.run = true;
  } else if (editor == Editor::kRun && entry.GetType() != kTypeMenu &&
             controller.IsKeyReleased(Key::kX)) {
    input.run = true;
  }
  if (touch_long_ >= 0) {
    input.edit = true;
    touch_long_ = -1;
  }
  if (controller.IsKeyDown(Key::kY)) {
    if (++y_hold_frames_ == kLongPressFrames) {
      OpenContext();
      return true;
    }
  } else {
    if (controller.IsKeyReleased(Key::kY) &&
        y_hold_frames_ < kLongPressFrames) {
      input.filter = true;
    }
    y_hold_frames_ = 0;
  }
  if ((controller.IsKeyReleased(Key::kX) && is_typing) ||
      (is_typing && editor == Editor::kNumber &&
       numpad_.IsButtonOkReleased()) ||
      (is_typing && editor == Editor::kText &&
       keyboard_.IsButtonOkReleased())) {
    input.apply = true;
  }
  ReadTouch(entry, input);

  return false;
}

// The actions of WithConfirm() need a long press, and L / R turn the pages of
// the grid of values.
void MainApplication::ApplyConfirm(sys::Controller& controller,
                                   const PageItem& entry, Editor editor,
                                   u8 index, Input& input) {
  // An action of WithConfirm() runs after a long press of A (or of the
  // button): the release does not run it.
  if (editor == Editor::kRun && entry.NeedsConfirm()) {
    if (index != confirm_index_) {
      confirm_index_ = index;
      confirm_frames_ = 0;
      is_confirm_done_ = false;
    }
    const bool is_held =
        controller.IsKeyDown(Key::kA) || controller.IsKeyDown(Key::kX) ||
        touch_[kTouchRun].IsDown();
    input.run = false;
    if (!is_held) {
      if (confirm_frames_ != 0 && !is_confirm_done_) {
        ShowToast("Hold X (or the button) for one second to run it.");
      }
      confirm_frames_ = 0;
      is_confirm_done_ = false;
    } else if (!is_confirm_done_ && ++confirm_frames_ >= kConfirmFrames) {
      is_confirm_done_ = true;
      input.run = true;
    }
  }

  // On the grid of values, L and R turn the pages of the grid. Everywhere
  // else, they jump from section to section.
  if (editor == Editor::kPicker && input.section != 0) {
    input.page = input.section;
    input.section = 0;
  }

}

// The actions that do not change the value: help, walk, menu, back, pin,
// filter, undo, search, reset, and the values of the grid and the numpad.
// Returns true when an action ran.
bool MainApplication::RunAction(Input& input, PageItem& entry,
                                const PageItem& selected, Editor editor,
                                u8 index) {
  // Do the actions.
  if (input.help) {
    theme_.Play(theme_.next_sound);
    is_help_open_ = true;
    return true;
  }
  if (input.walk) {
    SetWalking(true);
    return true;
  }
  if (input.context) {
    OpenContext();
    return true;
  }
  if (input.back) {
    // In an editor, Back goes to the list of the page.
    if (!UsesList() && painter_->ShowBottom()) {
      theme_.Play(theme_.next_sound);
      is_list_view_ = true;
      list_seen_ = 0xFFFF;
      return true;
    }
    Close();
    return true;
  }
  if (input.pin) {
    TogglePin(index);
    return true;
  }
  if (input.filter) {
    // Y: the note of the entry in a list or a circle, the filter in the
    // editor of a grid of values.
    if (UsesList()) {
      OpenNote();
    } else if (editor == Editor::kPicker) {
      OpenFilter(selected);
    }
    return true;
  }
  if (input.undo) {
    Undo();
    return true;
  }
  if (input.search) {
    if (!is_search_page_) {
      theme_.Play(theme_.confirm_sound);
      Open(LoadSearchPage, nullptr, "Search");
    }
    return true;
  }

  // The grid, Reset, Min, Max and the slider write the value at once.
  if (input.reset) {
    ResetEntry(index);
    return true;
  }
  if (input.has_number) {
    s64 min;
    s64 max;
    if (entry.GetRange(min, max)) {
      if (input.number < min) input.number = min;
      if (input.number > max) input.number = max;
      ApplyValue(index, (u64)input.number, false);
    }
    return true;
  }
  if (editor == Editor::kPicker && input.choice >= 0) {
    ApplyValue(index, (u32)input.choice, true);
    return true;
  }

  return false;
}

// Changes the value of the entry, or runs its action. Returns true when the
// action opened a page or ran a function: the frame ends here.
bool MainApplication::ChangeEntry(const Input& input, PageItem& entry,
                                  const PageItem& selected, Editor editor,
                                  u8 index) {
  bool is_changed = false;
  const u8 type = entry.GetType();
  const bool is_switch = type == kTypeBoolean || type == kTypeCheatCode;
  const bool can_change = entry.HasValue() && !entry.IsReadOnly();
  if (can_change &&
      (input.step != 0 || input.choice >= 0 || input.apply ||
       (input.run && is_switch && !entry.HasCallback()))) {
    SaveUndo(entry, index);
  }
  // Right on a folder of a list opens it, like A. A circle uses Right to move.
  const bool is_open =
      input.run || (input.step > 0 && type == kTypeMenu && !is_pie_);
  if (is_open) {
    if (is_switch && !entry.HasCallback()) {
      if (can_change) {
        theme_.Play(theme_.confirm_sound);
        entry.Increment();
        is_changed = true;
      } else {
        theme_.Play(theme_.error_sound);
      }
    } else if (type == kTypeMenu || entry.HasCallback()) {
      theme_.Play(theme_.confirm_sound);
      if (!input.run) right_wait_release_ = true;
      const Shortcut* shortcut = GetShortcut(index);
      if (type == kTypeMenu && shortcut != nullptr) {
        // A pinned page opens with the pages before it.
        OpenPageShortcut(*shortcut);
        return true;
      }
      entry.Execute(*this);
      return true;
    }
  } else if (input.step != 0 && can_change) {
    theme_.Play(theme_.next_sound);
    if (input.step > 0) {
      entry.Increment(input.step);
    } else {
      entry.Decrement(-input.step);
    }
    // The grid shows the page of the new value.
    if (editor == Editor::kPicker) picker_view_ = kViewAll;
    is_changed = true;
  } else if (input.choice >= 0 && can_change) {
    theme_.Play(theme_.confirm_sound);
    const s32 delta = input.choice - entry.GetIndex();
    if (is_switch) {
      if (delta != 0) entry.Increment();
    } else if (delta > 0) {
      entry.Increment(delta);
    } else if (delta < 0) {
      entry.Decrement(-delta);
    }
    is_changed = true;
  } else if (input.apply && can_change) {
    theme_.Play(theme_.confirm_sound);
    if (type == kTypeUnicode) {
      entry.Edit(keyboard_.GetInput());
    } else if (numpad_.GetInput()[0] != 0) {
      entry.EditNumber(numpad_.GetInput());
    } else {
      // Nothing typed: the value stays and the player is back in the list.
      is_list_view_ = true;
      return false;
    }
    is_changed = true;
  }

  if (is_changed && (input.apply ||
                     (editor == Editor::kChoices && input.choice >= 0))) {
    // The value is set: the player is back in the list.
    is_list_view_ = true;
    list_seen_ = 0xFFFF;
  }
  if (is_changed) {
    flash_index_ = index;
    flash_frames_ = kFlashFrames;
    // First write the data back (OnChange), then build the page again: the
    // page reads the data when it loads.
    RunOnChange(index);
    if (selected.NeedsRefresh()) Refresh();
    needs_prepare_ = true;
  }

  return false;
}

void MainApplication::ShowSelectedInList() {
  const u32 index = GetSelectedIndex();
  u32 offset = list_offset_;
  if (index < offset) offset = index;
  if (index >= offset + kListRows) offset = index - kListRows + 1;
  // The title of the section of the entry shows with it.
  if (index > 0 && index - 1 < offset && !entries_[index - 1].IsSelectable()) {
    offset = index - 1;
  }
  list_offset_ = static_cast<u16>(offset);
}

s32 MainApplication::ReadListTouch() {
  sys::TouchScreen& touch = sys::TouchScreen::GetInstance();
  const u32 max_offset =
      entries_count_ > kListRows ? entries_count_ - kListRows : 0;
  if (touch.IsDown()) {
    const s32 y = touch.GetY();
    const s32 track = (s32)kListRows * kListRowHeight;
    if (is_thumb_touch_) {
      // The bar of the list follows the stylus: the list goes to its place.
      s32 place = y - kListTop;
      if (place < 0) place = 0;
      if (place > track) place = track;
      list_offset_ = static_cast<u16>(place * (s32)max_offset / track);
      return -1;
    }
    if (!is_list_touch_) {
      // The stylus that held a line already opened its editor: it does nothing more until it leaves the screen.
      if (touch_hold_frames_ > kLongPressFrames) return -1;
      // A touch that starts on a button of the screen is not for the list.
      if (y >= kListTop && y < kListTop + track && touch.GetX() >= 300 &&
          max_offset != 0) {
        is_thumb_touch_ = true;
        return -1;
      }
      if (y >= kListTop && y < kListTop + track && touch.GetX() < 300) {
        is_list_touch_ = true;
        touch_hold_frames_ = 0;
        is_list_dragged_ = false;
        list_touch_start_ = static_cast<s16>(y);
        list_touch_last_ = static_cast<s16>(y);
        list_scroll_ = 0;
      }
      return -1;
    }
    // A stylus held on a line, without a drag: the line opens its editor (an entry with a value and an action).
    if (!is_list_dragged_ && ++touch_hold_frames_ == kLongPressFrames) {
      const s32 held = list_offset_ + (list_touch_start_ - kListTop) / kListRowHeight;
      if (held < (s32)entries_count_ && entries_[held].IsSelectable()) {
        Select(held);
        is_picked_ = true;
        touch_long_ = held;
        touch_hold_frames_ = kLongPressFrames + 1;
        is_list_touch_ = false;
        return -1;
      }
    }
    // The list follows the stylus: a drag up shows the lines below.
    list_scroll_ = static_cast<s16>(list_scroll_ + list_touch_last_ - y);
    list_touch_last_ = static_cast<s16>(y);
    if (y - list_touch_start_ > 6 || list_touch_start_ - y > 6) {
      is_list_dragged_ = true;
    }
    while (list_scroll_ >= kListRowHeight && list_offset_ < max_offset) {
      list_offset_++;
      list_scroll_ = static_cast<s16>(list_scroll_ - kListRowHeight);
    }
    while (list_scroll_ <= -kListRowHeight && list_offset_ > 0) {
      list_offset_--;
      list_scroll_ = static_cast<s16>(list_scroll_ + kListRowHeight);
    }
    if (list_offset_ == 0 && list_scroll_ < 0) list_scroll_ = 0;
    if (list_offset_ >= max_offset && list_scroll_ > 0) list_scroll_ = 0;
    // A scroll keeps the selected line where it is: it does not move.
    return -1;
  }
  is_thumb_touch_ = false;
  touch_hold_frames_ = 0;
  if (!is_list_touch_) return -1;
  is_list_touch_ = false;
  if (is_list_dragged_) return -1;
  const s32 row = (list_touch_start_ - kListTop) / kListRowHeight;
  const s32 index = list_offset_ + row;
  return index < (s32)entries_count_ ? index : -1;
}

void MainApplication::UpdateList(sys::Controller& controller) {
  const s32 tapped = ReadListTouch();
  const bool is_tap = tapped >= 0 && entries_[tapped].IsSelectable();
  if (is_tap) {
    Select(tapped);
    is_picked_ = true;
  }
  if (GetSelectedIndex() != list_seen_) {
    // Keys moved the selection (or a page opened): show it.
    if (!is_tap) ShowSelectedInList();
    list_seen_ = GetSelectedIndex();
  }
  const u32 max_offset =
      entries_count_ > kListRows ? entries_count_ - kListRows : 0;
  if (list_offset_ > max_offset) list_offset_ = static_cast<u16>(max_offset);

  PageItem& entry = GetSelectedEntry();
  const PageItem selected = entry;
  const Editor editor = GetEditor(entry);
  const u8 index = GetSelectedIndex();

  Input input;
  if (ReadInput(controller, entry, editor, input)) return;
  if (!is_picked_ && !input.back) {
    // Nothing is selected at first: the first key selects the first line
    // that shows.
    if (input.move != 0 || input.section != 0 || input.run) {
      for (u32 i = list_offset_; i < entries_count_; i++) {
        if (entries_[i].IsSelectable()) {
          Select(i);
          break;
        }
      }
      is_picked_ = true;
      list_seen_ = GetSelectedIndex();
    }
    return;
  }
  if (is_tap) {
    if (entry.NeedsConfirm()) {
      // The action needs a long press: its editor has the button.
      theme_.Play(theme_.next_sound);
      is_list_view_ = false;
      needs_prepare_ = true;
      return;
    }
    input.run = true;
  }
  const bool has_action = HasValueAction(entry, editor);
  if ((input.edit && has_action) ||
      (input.run && !has_action && editor != Editor::kRun &&
       editor != Editor::kSwitch && editor != Editor::kNone)) {
    theme_.Play(theme_.confirm_sound);
    if (editor == Editor::kPicker) {
      // A list of values: the filter and its keyboard open at once.
      OpenFilter(selected);
    } else {
      is_list_view_ = false;
      needs_prepare_ = true;
    }
    return;
  }
  ApplyConfirm(controller, entry, editor, index, input);
  if (RunAction(input, entry, selected, editor, index)) return;
  if (ChangeEntry(input, entry, selected, editor, index)) return;

  if (input.move != 0) {
    theme_.Play(theme_.next_sound);
    MoveCursor(input.move, hold_frames_ == 1);
  } else if (input.section != 0) {
    theme_.Play(theme_.next_sound);
    JumpSection(input.section);
  }
}

namespace {
// The button of a circle of `count` buttons that is the nearest to a
// direction (0 to 7, from up, clockwise). The buttons are the corners of a
// regular shape: any direction points at a button.
s32 PieButtonAt(u32 count, s32 direction) {
  s32 best = -1;
  f32 best_distance = 999.0f;
  for (u32 i = 0; i < count; i++) {
    f32 distance = 45.0f * direction - 360.0f * i / count;
    if (distance < 0) distance = -distance;
    if (distance > 180.0f) distance = 360.0f - distance;
    if (distance < best_distance - 0.01f) {
      best_distance = distance;
      best = static_cast<s32>(i);
    }
  }
  return best;
}
} // namespace

// Puts the buttons of a circle of `count` buttons at the corners of a regular
// shape: a triangle, a diamond, a pentagon... The first button is on top.
// 8 buttons keep the places that fit the screen.
void MainApplication::LayoutPie(u32 count) {
  if (count > 8) count = 8;
  if (pie_layout_ == count) return;
  pie_layout_ = static_cast<u8>(count);
  static const s16 kRadial[8][2] = {{114, 36}, {212, 66}, {220, 107},
                                    {211, 148}, {114, 179}, {16, 148},
                                    {8, 107},   {16, 66}};
  if (count == 8) {
    for (u32 i = 0; i < 8; i++) {
      touch_[kTouchRadial0 + i].Initialize(kRadial[i][0], kRadial[i][1], 93,
                                           25);
    }
    return;
  }
  // The center of the logo is (160, 119). The buttons are 93 x 25.
  const f32 radius_x = count == 7 ? 112.0f : 106.0f;
  const f32 radius_y = 71.0f;
  for (u32 i = 0; i < count; i++) {
    const f32 angle = 6.2831853f * i / count;
    const s32 x = 160 + static_cast<s32>(std::lround(radius_x * std::sin(angle)));
    const s32 y = 119 - static_cast<s32>(std::lround(radius_y * std::cos(angle)));
    touch_[kTouchRadial0 + i].Initialize(x - 46, y - 12, 93, 25);
  }
}

u32 MainApplication::PieCount() const {
  u32 count = 0;
  for (u32 i = 0; i < entries_count_; i++) {
    if (entries_[i].IsSelectable()) count++;
  }
  return count;
}

s32 MainApplication::PieEntry(u32 n) const {
  for (u32 i = 0; i < entries_count_; i++) {
    if (!entries_[i].IsSelectable()) continue;
    if (n == 0) return i;
    n--;
  }
  return -1;
}

void MainApplication::UpdatePie(sys::Controller& controller) {
  const u32 total = PieCount();
  const u32 pages = (total + 7) / 8;
  if (pie_page_ >= pages) pie_page_ = 0;
  const u32 first = pie_page_ * 8;
  const u32 count = total - first < 8 ? total - first : 8;
  LayoutPie(count);
  s32 tapped = -1;
  s32 held = -1;
  for (u32 i = 0; i < count; i++) {
    Button& button = touch_[kTouchRadial0 + i];
    button.Update();
    if (button.IsReleased()) tapped = i;
    if (button.IsDown()) held = i;
  }
  if (held >= 0) {
    // A button held: it opens the editor of its entry (an entry with a value and an action).
    if (++touch_hold_frames_ == kLongPressFrames) {
      touch_long_ = PieEntry(first + held);
      Select(touch_long_);
      is_picked_ = true;
    }
  } else {
    // The release that ends a long press is not a tap.
    if (touch_hold_frames_ >= kLongPressFrames) tapped = -1;
    touch_hold_frames_ = 0;
  }
  if (tapped >= 0) {
    Select(PieEntry(first + tapped));
    is_picked_ = true;
  }

  PageItem& entry = GetSelectedEntry();
  const PageItem selected = entry;
  const Editor editor = GetEditor(entry);
  const u8 index = GetSelectedIndex();

  Input input;
  if (ReadInput(controller, entry, editor, input)) return;
  if (tapped >= 0) input.run = true;

  // The Circle Pad and the D-pad point at a button; letting go opens it. The
  // buttons are 8, one for each direction (the first on top, then clockwise).
  f32 x = 0.0f;
  f32 y = 0.0f;
  sys::Stick::Read(&x, &y);
  if (controller.IsKeyDown(Key::kLeft)) x -= 1.0f;
  if (controller.IsKeyDown(Key::kRight)) x += 1.0f;
  if (controller.IsKeyDown(Key::kUp)) y += 1.0f;
  if (controller.IsKeyDown(Key::kDown)) y -= 1.0f;
  s32 direction = -1;
  if (x * x + y * y > 0.25f) {
    const f32 angle = std::atan2(x, y);
    direction = (static_cast<s32>(std::floor(angle / 0.7853982f + 0.5f)) + 8) % 8;
  }
  if (direction != pie_candidate_) {
    pie_candidate_ = static_cast<s8>(direction);
    pie_frames_ = 0;
  } else if (pie_frames_ < 255) {
    pie_frames_++;
  }
  if (direction >= 0) {
    // The button lights up at once. A diagonal is two keys that never go
    // down (or up) on the same frame: the button that opens is the one that
    // the arrows held for a few frames.
    const s32 target_button = PieButtonAt(count, direction);
    if (target_button >= 0) {
      if (pie_frames_ >= kPieStableFrames) {
        pie_stable_ = static_cast<s8>(target_button);
      }
      if (pie_armed_ != target_button) {
        theme_.Play(theme_.next_sound);
        pie_armed_ = static_cast<s8>(target_button);
        is_picked_ = true;
        Select(PieEntry(first + target_button));
      }
    }
  } else if (pie_armed_ >= 0) {
    // Let go: the button that was held opens.
    const s32 target = pie_stable_ >= 0 ? pie_stable_ : pie_armed_;
    Select(PieEntry(first + target));
    pie_armed_ = -1;
    pie_stable_ = -1;
    input.run = true;
  }
  if (input.section != 0) {
    theme_.Play(theme_.next_sound);
    if (pages > 1) {
      // L and R turn the circle.
      pie_page_ = static_cast<u8>((pie_page_ + pages + input.section) % pages);
      StartAnim(false);
      is_picked_ = false;
      pie_armed_ = -1;
      pie_stable_ = -1;
    } else {
      s32 slot = 0;
      for (u32 i = 0; i < count; i++) {
        if (PieEntry(first + i) == index) slot = i;
      }
      Select(PieEntry(first + (is_picked_ ? (slot + count + input.section) % count : 0)));
      is_picked_ = true;
    }
    return;
  }
  if (!is_picked_ && !input.back) return;
  PageItem& chosen = GetSelectedEntry();
  const PageItem chosen_copy = chosen;
  const u8 chosen_index = GetSelectedIndex();
  const Editor chosen_editor = GetEditor(chosen);
  const bool chosen_action = HasValueAction(chosen, chosen_editor);
  if ((input.edit && chosen_action) ||
      (input.run && !chosen_action && chosen_editor != Editor::kRun &&
       chosen_editor != Editor::kSwitch && chosen_editor != Editor::kNone)) {
    // A value to choose or to type: its editor opens (the filter of a list).
    theme_.Play(theme_.confirm_sound);
    if (chosen_editor == Editor::kPicker) {
      OpenFilter(chosen_copy);
    } else {
      is_list_view_ = false;
      needs_prepare_ = true;
    }
    return;
  }
  ApplyConfirm(controller, chosen, GetEditor(chosen), chosen_index, input);
  if (RunAction(input, chosen, chosen_copy, GetEditor(chosen), chosen_index)) {
    return;
  }
  ChangeEntry(input, chosen, chosen_copy, GetEditor(chosen), chosen_index);
}

void MainApplication::DrawScreenFrame(const c16* title_text) const {
  Color dim = theme_.unselected_text_color;
  dim.a *= 0.7f;
  sys::Graphics::SetTextScale(kListTitleScale100 / 100.0f,
                              kListTitleScale100 / 100.0f);
  // The title is in the middle of the top, the credit in the middle of the
  // bottom.
  const c8* title = "Home";
  if (contexts_count_ > 1 && contexts_[contexts_count_ - 1].title != nullptr) {
    title = contexts_[contexts_count_ - 1].title;
  }
  c16 text[96];
  if (title_text != nullptr) {
    core::Utils::Format(text, u"%ls", title_text);
  } else {
    core::Utils::Format(text, u"%s", title);
  }
  // They slide in from the left of the screen to the middle.
  const f32 slide = 1.0f - AnimEase();
  s32 width = sys::Graphics::GetTextWidth(text);
  DrawLabel((320 - width) / 2 - static_cast<s32>(slide * ((320 + width) / 2)),
            13, text, theme_.selected_text_color);
  sys::Graphics::SetTextScale(kListTextScale100 / 100.0f,
                              kListTextScale100 / 100.0f);
  core::Utils::Format(text, u"%s", kCredit);
  width = sys::Graphics::GetTextWidth(text);
  DrawLabel((320 - width) / 2 - static_cast<s32>(slide * ((320 + width) / 2)),
            216, text, dim);
}

void MainApplication::DrawCloseCross(TouchId id) const {
  // The cross is blue (the color of the selection) with a white X.
  const Button& button = touch_[id];
  Color fill = theme_.selected_text_color;
  fill.a = (button.IsDown() ? 0.75f : 1.0f) * fade_;
  const s32 slide = SlideOffset(id);
  DrawPill(button.GetX() + slide, button.GetY(), button.GetWidth(),
           button.GetHeight(), fill);
  sys::Graphics::SetTextScale(0.5f, 0.5f);
  const s32 width = sys::Graphics::GetTextWidth(u"X");
  DrawLabel(button.GetX() + slide + (button.GetWidth() - width) / 2,
            button.GetY() + (button.GetHeight() - 12) / 2 - 2, u"X",
            Color(1, 1, 1, 1));
}

void MainApplication::DrawPageBack() const {
  if (contexts_count_ <= 1) return;
  draw_dx_ = SlideOffset(kTouchPageBack);
  DrawTouch(kTouchPageBack, u"<", false);
  draw_dx_ = 0;
}

void MainApplication::DrawPie(u32 selected) const {
  const u32 total = PieCount();
  const u32 first = (pie_page_ * 8 < total ? pie_page_ : 0) * 8;
  const u32 count = total - first < 8 ? total - first : 8;
  const_cast<MainApplication*>(this)->LayoutPie(count);
  // The logo is first: a rectangle changes the scale of the texts.
  // The logo grows with a small bounce and fades in while the buttons turn.
  f32 logo_size = 84.0f;
  f32 logo_opacity = 1.0f;
  if (anim_ < kPieAnimFrames && theme_.animations) {
    const f32 p = AnimProgress();
    const f32 bounce = std::sin(p * 3.14159f) * 0.12f;
    logo_size = 84.0f * (0.35f + 0.65f * p + bounce);
    logo_opacity = 0.3f + 0.7f * p;
  }
  DrawLogo(160 - static_cast<s32>(logo_size / 2),
           119 - static_cast<s32>(logo_size / 2), static_cast<s32>(logo_size),
           logo_opacity * fade_);
  c16 name[64];
  for (u32 i = 0; i < count; i++) {
    const s32 entry = PieEntry(first + i);
    if (entry < 0) break;
    entries_[entry].GetNameText(name);
    // An entry with a value shows it after the name (On, Off, a filter).
    if (entries_[entry].GetType() != kTypeMenu &&
        entries_[entry].HasValue()) {
      c16 value[64];
      entries_[entry].GetValueText(value);
      if (value[0] != 0) {
        core::Utils::Format(name, u"%ls: %ls", name, value);
      }
    }
    // The buttons turn around the logo and come to their places.
    if (anim_ < kPieAnimFrames && theme_.animations) {
      const f32 p = AnimProgress();
      const f32 e = 1.0f - (1.0f - p) * (1.0f - p);
      const f32 angle = (1.0f - e) * -2.4f;
      const f32 scale = 0.2f + 0.8f * e;
      const Button& button = touch_[kTouchRadial0 + i];
      const f32 rx = button.GetX() + button.GetWidth() / 2 - 160.0f;
      const f32 ry = button.GetY() + button.GetHeight() / 2 - 119.0f;
      const f32 c = std::cos(angle);
      const f32 s = std::sin(angle);
      draw_dx_ = static_cast<s16>((rx * c - ry * s) * scale - rx);
      draw_dy_ = static_cast<s16>((rx * s + ry * c) * scale - ry);
    }
    DrawTouch((TouchId)(kTouchRadial0 + i), name,
              (u32)entry == selected);
    draw_dx_ = 0;
    draw_dy_ = 0;
  }
  if (total > 8) {
    // The number of the circle, at the top right.
    sys::Graphics::SetTextScale(0.45f, 0.45f);
    core::Utils::Format(name, u"{L} %u/%u {R}", (first / 8) + 1,
                        (total + 7) / 8);
    Color dim = theme_.unselected_text_color;
    dim.a *= 0.7f;
    // In the bottom-right corner, apart from the credit.
    DrawLabel(316 - sys::Graphics::GetTextWidth(name), 226, name, dim);
  }
}

void MainApplication::DrawList(u32 selected) const {
  c16 name[256];
  c16 value[256];
  const s32 left = 8;
  const s32 right = 300;
  for (u32 row = 0; row < kListRows; row++) {
    const u32 index = list_offset_ + row;
    if (index >= entries_count_) break;
    const PageItem& entry = entries_[index];
    const s32 y = kListTop + (s32)row * kListRowHeight;
    sys::Graphics::SetTextScale(kListTextScale100 / 100.0f,
                                kListTextScale100 / 100.0f);
    if (entry.GetType() == kTypeSeparator) {
      const c8* title = entry.GetName();
      if (title == nullptr || title[0] == '\0') continue;
      Color accent = theme_.selected_text_color;
      sys::Graphics::DrawRect(left, y + 3, 3, 12, accent);
      // A rectangle resets the scale of the texts: set it again.
      sys::Graphics::SetTextScale(kListTitleScale100 / 100.0f,
                                  kListTitleScale100 / 100.0f);
      core::Utils::Format(name, u"%s", title);
      DrawLabel(left + 8, y + 3, name, accent);
      continue;
    }
    const bool is_selected = index == selected;
    // The line under the stylus lights up at once: the player sees it before
    // lifting the stylus.
    const bool is_pressed =
        is_list_touch_ && !is_list_dragged_ &&
        (list_touch_start_ - kListTop) / kListRowHeight ==
            static_cast<s32>(row);
    if (is_pressed || is_selected) {
      Color box = theme_.selected_text_color;
      box.a = (is_pressed ? 0.8f : 1.0f) * fade_;
      // The glyphs sit low in their box: the bar goes down to center on them.
      DrawPill(left, y + 3, right - left, kListRowHeight - 2, box);
    }
    // A chosen line: white text on the blue bar.
    Color color = is_selected || is_pressed ? Color(1, 1, 1, 1)
                                            : theme_.unselected_text_color;
    if (entry.IsReadOnly()) color.a *= 0.65f;
    if (IsChanged(index)) {
      sys::Graphics::DrawRect(left + 2, y + 7, 3, 4,
                              theme_.selected_text_color);
    }
    // A rectangle resets the scale of the texts: without this, the text of
    // the chosen line (the one with a bar) would be drawn bigger.
    sys::Graphics::SetTextScale(kListTextScale100 / 100.0f,
                                kListTextScale100 / 100.0f);
    entry.GetNameText(name);
    entry.GetValueText(value);
    const bool is_menu = entry.GetType() == kTypeMenu;
    if (is_menu) {
      DrawLabel(right - 10, y + 3, u">", color);
    }
    if (value[0] == 0 || entry.GetType() == kTypeIdle || is_menu) {
      DrawLabel(left + 8, y + 3, name, color);
      continue;
    }
    const s32 name_width = sys::Graphics::GetTextWidth(name);
    const s32 value_width = sys::Graphics::GetTextWidth(value);
    const s32 value_x = right - 8 - value_width;
    if (left + 8 + name_width + 8 > value_x) {
      // No space: the value follows the name on the same line.
      entry.GetDisplayValue(name);
      DrawLabel(left + 8, y + 3, name, color);
      continue;
    }
    DrawLabel(left + 8, y + 3, name, color);
    DrawLabel(value_x, y + 3, value, color);

    // The icon of the value (Pokemon, item, type...), at half size, on the
    // left of the value. It shows only when it fits after the name.
    const IconKind kind = entry.GetIconKind();
    if (kind == IconKind::kNone) continue;
    const s32 icon_x = value_x - kLineIconWidth - 2;
    if (icon_x < left + 8 + name_width + 4) continue;
    // While Up / Down stay pressed, only the icons that are ready show.
    const u32 icon = entry.GetIconId((u32)entry.GetIndex());
    IconPool& icons = IconPool::GetInstance();
    const s32 slot = icons.Acquire(IconPool::kFirstLineSlot,
                                   IconPool::kLineSlotCount, kind, icon,
                                   hold_frames_ < kHoldNoLoadFrames);
    if (slot < 0) continue;
    icons.Draw(slot, kind, icon, icon_x,
               y + 3 + (kListRowHeight - 2 - kLineIconHeight) / 2,
               kLineIconWidth, kLineIconHeight, Color(1, 1, 1, fade_));
    // The icon is a rectangle too: the next line sets its scale again.
  }
  // The bar of the list, on the right.
  if (entries_count_ > kListRows) {
    const s32 track = (s32)kListRows * kListRowHeight;
    s32 thumb = track * kListRows / (s32)entries_count_;
    if (thumb < 12) thumb = 12;
    const s32 max_offset = (s32)(entries_count_ - kListRows);
    const s32 thumb_y =
        kListTop + (track - thumb) * (s32)list_offset_ / max_offset;
    Color back = theme_.unselected_text_color;
    back.a = 0.2f;
    // The rail is a thin pill and the thumb a wider one: the ends are round.
    DrawVerticalPill(308, kListTop, 4, track, back);
    DrawVerticalPill(306, thumb_y, 8, thumb, theme_.selected_text_color);
  }
}

void MainApplication::Update(sys::Controller& controller) {
  if (UpdateOpenState(controller)) return;

  // Walk mode: the game gets the buttons, the page is frozen. Only the
  // button of the bottom right gives the buttons back to the menu.
  if (IsWalking()) {
    touch_[kTouchWalk].Update();
    if (touch_[kTouchWalk].IsReleased()) SetWalking(false);
    return;
  }

  if (is_radial_open_) {
    UpdateRadial(controller);
    return;
  }
  if (entries_count_ == 0) {
    if (controller.IsKeyReleased(Key::kB)) Close();
    return;
  }
  if (is_filtering_) {
    UpdateFilter(controller);
    return;
  }
  if (is_note_open_) {
    UpdateNote(controller);
    return;
  }
  if (is_help_open_) {
    UpdateHelp(controller);
    return;
  }
  if (is_context_open_) {
    UpdateContext(controller);
    return;
  }
  if (UsesList()) {
    if (is_pie_) {
      UpdatePie(controller);
    } else {
      UpdateList(controller);
    }
    return;
  }

  PageItem& entry = GetSelectedEntry();
  // A copy: an action can build the page again.
  const PageItem selected = entry;
  const Editor editor = GetEditor(entry);
  const u8 index = GetSelectedIndex();

  // The numpad and the keyboard start with the value of the entry.
  if (needs_prepare_ || index != prepared_index_) {
    PrepareEditor(entry);
    prepared_index_ = index;
    needs_prepare_ = false;
  }
  if (UpdateBottomEditor(entry, editor, index)) return;

  Input input;
  if (ReadInput(controller, entry, editor, input)) return;
  ApplyConfirm(controller, entry, editor, index, input);
  if (RunAction(input, entry, selected, editor, index)) return;
  if (ChangeEntry(input, entry, selected, editor, index)) return;

  if (input.move != 0) {
    theme_.Play(theme_.next_sound);
    // Wrap only for a new press: a held button stops at the end of the page.
    MoveCursor(input.move, hold_frames_ == 1);
  } else if (input.page != 0) {
    ChangePickerPage(selected, input.page);
  } else if (input.section != 0) {
    theme_.Play(theme_.next_sound);
    JumpSection(input.section);
  }
}

void MainApplication::RunOnChange(u32 index) {
  const callback_t* on_change = &on_change_;
  Shortcut* shortcut = GetShortcut(index);
  if (shortcut != nullptr) on_change = &shortcut->on_change;
  if (*on_change != nullptr) (*on_change)(nullptr);
}

void MainApplication::SaveUndo(const PageItem& entry, u32 index) {
  const u32 size = entry.GetValueSize();
  if (size == 0 || size > sizeof(undo_[0].bytes)) return;
  PushUndo(entry, index, entry.GetAddress(), size);
}

void MainApplication::PushUndo(const PageItem& entry, u32 index, void* data,
                               u32 size) {
  if (size == 0 || size > sizeof(undo_[0].bytes)) return;
  // A full list forgets the oldest change.
  if (undo_count_ == kMaxUndo) {
    for (u32 i = 0; i + 1 < kMaxUndo; i++) undo_[i] = undo_[i + 1];
    undo_count_--;
  }
  UndoState& state = undo_[undo_count_++];
  state.item = entry;
  // Undo writes the old bytes to the address of the item.
  state.item.SetAddress(data);
  state.index = index;
  state.size = size;
  memcpy(state.bytes, data, size);
}

void MainApplication::Undo() {
  if (undo_count_ == 0) {
    theme_.Play(theme_.error_sound);
    return;
  }
  theme_.Play(theme_.close_sound);
  // The last change first: the changes go back in the opposite order, so
  // each entry finds the data of its time (for example the same slot).
  UndoState& state = undo_[--undo_count_];
  PageItem& item = state.item;
  c16 message[256];
  core::Utils::Format(message, u"Undo: %s  (%u more)", item.GetName(),
                      undo_count_);
  ShowToastText(message);
  if (item.GetType() == kTypeCheatCode) {
    // A cheat code runs its code: switch it again.
    item.Increment();
  } else {
    memcpy(item.GetAddress(), state.bytes, state.size);
  }
  flash_index_ = state.index;
  flash_frames_ = kFlashFrames;
  RunOnChange(state.index);
  if (item.NeedsRefresh()) Refresh();
  needs_prepare_ = true;
}

void MainApplication::ApplyValue(u32 index, u64 value, bool is_choice) {
  if (index >= entries_count_) return;
  PageItem& entry = entries_[index];
  if (entry.IsReadOnly() || !entry.CanWriteValue()) {
    theme_.Play(theme_.error_sound);
    return;
  }
  // A copy: the page can load again.
  const PageItem selected = entry;
  SaveUndo(entry, index);
  entry.WriteValue(value);
  theme_.Play(theme_.confirm_sound);
  if (is_choice) AddValueRecent(selected, (u32)value);
  FinishChange(index, selected);
}

void MainApplication::FinishChange(u32 index, const PageItem& selected) {
  flash_index_ = index;
  flash_frames_ = kFlashFrames;
  // First write the data back (OnChange), then build the page again.
  RunOnChange(index);
  if (selected.NeedsRefresh()) Refresh();
  needs_prepare_ = true;
}

void MainApplication::ResetEntry(u32 index) {
  if (index >= snapshot_count_ || !IsChanged(index)) {
    theme_.Play(theme_.error_sound);
    return;
  }
  c16 message[256];
  core::Utils::Format(message, u"Reset: %s", entries_[index].GetName());
  ApplyValue(index, snapshot_[index], false);
  ShowToastText(message);
}

void MainApplication::TakeSnapshot() {
  snapshot_count_ = entries_count_;
  for (u32 i = 0; i < entries_count_; i++) {
    snapshot_[i] = entries_[i].ReadValue();
  }
}

bool MainApplication::IsChanged(u32 index) const {
  if (index >= snapshot_count_ || index >= entries_count_) return false;
  const PageItem& entry = entries_[index];
  // An entry that builds the page again selects the data of the page (a
  // slot, a box): it is not a change of the data.
  if (!entry.HasValue() || entry.IsReadOnly() || entry.NeedsRefresh()) {
    return false;
  }
  return entry.ReadValue() != snapshot_[index];
}

void MainApplication::Select(u32 index) {
  if (index >= entries_count_) return;
  MenuContext& ctx = GetContext();
  u32 offset = ctx.offset;
  if (index < offset) offset = index;
  if (index >= offset + ctx.display_count) {
    offset = index - ctx.display_count + 1;
  }
  // Show the title of the section of the entry.
  if (index > 0 && index - 1 < offset && !entries_[index - 1].IsSelectable()) {
    offset = index - 1;
  }
  ctx.offset = offset;
  ctx.cursor = index - offset;
}

void MainApplication::MoveCursor(s32 delta, bool wrap) {
  const s32 count = entries_count_;
  const s32 direction = delta > 0 ? 1 : -1;
  s32 index = GetSelectedIndex();
  for (s32 n = 0; n < delta * direction; n++) {
    s32 next = index + direction;
    while (next >= 0 && next < count && !entries_[next].IsSelectable()) {
      next += direction;
    }
    if (next < 0 || next >= count) {
      if (!wrap || n > 0) break;
      next = direction > 0 ? 0 : count - 1;
      while (next >= 0 && next < count && !entries_[next].IsSelectable()) {
        next += direction;
      }
      if (next < 0 || next >= count) break;
    }
    index = next;
  }
  Select(index);
}

void MainApplication::JumpSection(s32 direction) {
  const s32 count = entries_count_;
  bool has_sections = false;
  for (s32 i = 0; i < count; i++) {
    if (!entries_[i].IsSelectable()) has_sections = true;
  }
  // Without sections, L and R jump one screen.
  if (!has_sections) {
    MoveCursor(direction * (s32)GetContext().display_count, false);
    return;
  }

  const s32 index = GetSelectedIndex();
  if (direction > 0) {
    s32 i = index + 1;
    while (i < count && entries_[i].IsSelectable()) i++;
    while (i < count && !entries_[i].IsSelectable()) i++;
    if (i >= count) {
      // After the last section, go back to the first entry.
      i = 0;
      while (i < count && !entries_[i].IsSelectable()) i++;
    }
    Select(i);
    return;
  }

  // Go to the start of the section, then to the previous section.
  s32 start = index;
  while (start > 0 && entries_[start - 1].IsSelectable()) start--;
  if (start < index) {
    Select(start);
    return;
  }
  s32 i = start - 1;
  while (i >= 0 && !entries_[i].IsSelectable()) i--;
  if (i < 0) {
    // Before the first section, go to the last section.
    i = count - 1;
    while (i >= 0 && !entries_[i].IsSelectable()) i--;
    if (i < 0) return;
  }
  while (i > 0 && entries_[i - 1].IsSelectable()) i--;
  Select(i);
}

void MainApplication::BuildOpenPage() {
  fold_requested_ = false;
  fold_section_ = -1;
  GetContext().load_menu(*this, GetContext().args);
  ApplyFolds(GetContext().load_menu, GetContext().args);
  c8 path[RomInfo::kPathLength];
  GetOpenPagePath(path, sizeof(path));
  HideRomEntries(path);
  MakePieOfFolders();
}

void MainApplication::FinishLoad() {
  needs_prepare_ = true;
  is_filtering_ = false;
  picker_index_ = 0xFF;
  TakeSnapshot();
  MenuContext& ctx = GetContext();
  ctx.display_count =
      entries_count_ > kMaxDisplayCount ? kMaxDisplayCount : entries_count_;
  if (ctx.cursor + ctx.offset >= entries_count_) {
    ctx.cursor = 0;
    ctx.offset = 0;
  }
  if (entries_count_ == 0) return;
  const u32 index = ctx.cursor + ctx.offset;
  if (entries_[index].IsSelectable()) return;
  // The page starts with a title: select the first entry after it.
  for (u32 i = index; i < entries_count_; i++) {
    if (entries_[i].IsSelectable()) {
      Select(i);
      return;
    }
  }
}

void MainApplication::StartTransition(s32 direction) {
  if (!theme_.animations) return;
  transition_ = 1.0f;
  transition_direction_ = direction;
}

void MainApplication::StepAnimations() {
  // The selection bar goes 45 % of the way to the cursor at each frame: the
  // movement takes about 100 ms.
  const f32 target = 5.0f + (f32)(GetContext().cursor * kLineHeight);
  if (!theme_.animations || cursor_y_ < 0) {
    cursor_y_ = target;
  } else {
    cursor_y_ += (target - cursor_y_) * 0.45f;
    const f32 distance = target - cursor_y_;
    if (distance < 0.5f && distance > -0.5f) cursor_y_ = target;
  }

  if (theme_.animations && transition_ > 0.02f) {
    transition_ *= 0.6f;
  } else {
    transition_ = 0;
  }
  if (flash_frames_ > 0) flash_frames_--;
  if (toast_frames_ > 0) toast_frames_--;
}

void MainApplication::Open(menu_callback_t load_menu, void* args,
                           const c8* title) {
  if (contexts_count_ >= kMaxContexts) return;

  // The page that opens this one keeps its scroll for the way back.
  if (contexts_count_ > 0) GetContext().list_offset = list_offset_;
  contexts_[contexts_count_].Initialize(load_menu, args, title);
  contexts_count_++;
  is_context_open_ = false;
  is_help_open_ = false;
  is_note_open_ = false;
  StartAnim(false);
  is_list_view_ = true;
  list_offset_ = 0;
  list_scroll_ = 0;
  is_list_touch_ = false;
  list_seen_ = 0xFFFF;
  is_picked_ = false;
  pie_page_ = 0;

  entries_count_ = 0;
  is_quick_access_ = 0;
  is_pie_ = 0;
  is_search_page_ = 0;
  on_change_ = nullptr;
  process_vtable_ = 0;
  undo_count_ = 0;
  flash_frames_ = 0;
  is_color_numpad_ = false;
  BuildOpenPage();
  FinishLoad();
  // A list opens with its first line selected. A circle of buttons and the
  // search select nothing until a key moves.
  if (!is_pie_ && !is_search_page_ && entries_count_ > 0) {
    is_picked_ = true;
    ShowSelectedInList();
    list_seen_ = GetSelectedIndex();
  }
  StartTransition(1);
  // The old swatch of the color picker shows the color of the page opening.
  if (args != nullptr && (load_menu == LoadColorPage ||
                          load_menu == LoadColor8Page)) {
    color_picker_.Begin(ReadColor(args, load_menu == LoadColor8Page));
  }
}

void MainApplication::Close() {
  if (contexts_count_ <= 1) return;

  NotifyPageClosed(GetContext().load_menu);
  contexts_count_--;
  is_context_open_ = false;
  is_help_open_ = false;
  is_note_open_ = false;
  StartAnim(false);

  MenuContext& ctx = GetContext();
  is_list_view_ = true;
  list_offset_ = ctx.list_offset;
  list_scroll_ = 0;
  is_list_touch_ = false;
  list_seen_ = 0xFFFF;
  is_picked_ = false;
  pie_page_ = 0;

  entries_count_ = 0;
  is_quick_access_ = 0;
  is_pie_ = 0;
  is_search_page_ = 0;
  on_change_ = nullptr;
  process_vtable_ = 0;
  undo_count_ = 0;
  flash_frames_ = 0;
  BuildOpenPage();
  FinishLoad();
  // Back to a list: the line that opened the page is selected again, and
  // the list shows it. A circle of buttons selects nothing until a key moves.
  if (!is_pie_ && entries_count_ > 0) {
    is_picked_ = true;
    ShowSelectedInList();
    list_seen_ = GetSelectedIndex();
  }
  StartTransition(-1);
}

void MainApplication::Refresh() {
  MenuContext& ctx = GetContext();
  entries_count_ = 0;
  is_quick_access_ = 0;
  is_pie_ = 0;
  is_search_page_ = 0;
  on_change_ = nullptr;
  BuildOpenPage();
  FinishLoad();
}

bool MainApplication::CheckProcess(uptr vtable) {
  if (!core::ProcessManager::GetInstance().IsCurrentProcess(vtable)) {
    if (is_indexing_) {
      // The search and the quick access read the page without the screen:
      // only say that the page is not available.
      index_failed_ = 1;
      return true;
    }
    while (contexts_count_ > 1) {
      Close();
    }
    theme_.Play(theme_.error_sound);
    // The player must know why the page did not open.
    if (vtable == battle::address::kVtable) {
      ShowToast("This page works only during a battle.");
    } else if (vtable == overworld::address::kVtable) {
      ShowToast("This page works only in the overworld.");
    } else {
      ShowToast("This page needs a different part of the game.");
    }
    return true;
  }
  process_vtable_ = vtable;
  return false;
}

bool MainApplication::AreKeysReleased(sys::Controller& controller) {
  if (theme_.keys[0] == 0) {
    return controller.IsKeyReleased(Key::kStart);
  }

  bool res = true;
  for (u32 i = 0; i < SIZE(theme_.keys) && theme_.keys[i] != 0; i++) {
    u32 key = 1 << (theme_.keys[i] - 1);
    res &= controller.IsKeyReleased((Key)key);
  }
  return res;
}

u32 Painter::GetCursor(MainApplication& app) { return app.GetContext().cursor; }

u32 Painter::GetOffset(MainApplication& app) { return app.GetContext().offset; }

u32 Painter::GetDisplayCount(MainApplication& app) {
  return app.GetContext().display_count;
}

PageItem& Painter::GetEntry(MainApplication& app, u32 index) {
  return app.entries_[index];
}

// The logo behind the lines of the top screen (400 x 240).
static void DrawWatermark() {
  constexpr s32 kSide = 64;
  DrawLogo((400 - kSide) / 2, (240 - kSide) / 2, kSide, 0.8f);
}

void MainAppPainter::DrawPageBackground(MainApplication& app) {
  if (app.IsWalking()) {
    // The game stays visible behind the page.
    Color color = app.theme_.background_color;
    color.a *= app.theme_.walk_opacity;
    sys::Graphics::FillScreen(color);
    DrawWatermark();
    return;
  }
  if (app.theme_.background_image) {
    GetTopImage().DrawCentered(
        400, 240, Color(1, 1, 1, app.theme_.background_image_opacity));
  }
  sys::Graphics::FillScreen(app.theme_.background_color);
  DrawWatermark();
}

// Draws a text of a line of the page. Only the selected line has a shadow: a
// shadow costs as much as a text, and the first lines would use the whole
// budget of the GPU. All the other lines then look the same.
static void DrawRowText(s32 x, s32 y, const c16* text, Color color,
                        bool is_selected) {
  if (is_selected) {
    DrawMenuText(x, y, text, color);
  } else {
    sys::Graphics::DrawText(x, y, text, color);
  }
}

void MainAppPainter::DrawPageItems(MainApplication& app) {
  // The filter shows its results in place of the page.
  if (app.is_filtering_) {
    app.DrawFilterResults();
    return;
  }
  MainApplication::MenuContext& ctx = app.GetContext();
  const Theme& theme = app.theme_;
  const s32 line_height = MainApplication::kLineHeight;

  // A new page slides in from the side and fades in.
  const f32 transition = app.transition_;
  const s32 shift = (s32)(transition * 24.0f) * app.transition_direction_;
  const f32 fade = 1.0f - transition * 0.8f;

  // The selection bar follows the cursor smoothly.
  const s32 bar_y = app.cursor_y_ < 0
                      ? 5 + (s32)ctx.cursor * line_height
                      : (s32)app.cursor_y_;
  // A line of text is 15 pixels high (16 in the space of the texts).
  const s32 row_height = RectY(line_height);
  Color bar = theme.selected_text_color;
  bar.a = 0.18f * fade;
  sys::Graphics::DrawRect(16, RectY(bar_y) + 1, 372, row_height, bar);
  sys::Graphics::SetTextScale(0.6f, 0.6f);
  DrawMenuText(5 + shift, bar_y, u"", theme.selected_text_color);

  c16 name[256];
  c16 value[256];
  static_assert(IconPool::kLineSlotCount >= MainApplication::kMaxDisplayCount,
                "One icon slot for each line of the top screen");
  for (u32 i = 0; i < ctx.display_count; i++) {
    const u32 index = i + ctx.offset;
    const PageItem& entry = app.entries_[index];
    const s32 y = 5 + i * line_height;
    const s32 x = 25 + shift;

    Color accent = theme.selected_text_color;
    accent.a *= fade;
    if (entry.GetType() == kTypeSeparator) {
      const c8* title = entry.GetName();
      if (title != nullptr && title[0] != '\0') {
        // A section: a colored mark, then its name.
        sys::Graphics::DrawRect(RectX(x), RectY(y) + 3, 3, row_height - 3,
                                accent);
        core::Utils::Format(name, u"%s", title);
        sys::Graphics::SetTextScale(0.6f, 0.6f);
        DrawMenuText(x + 8, y, name, accent);
      } else {
        Color line = theme.unselected_text_color;
        line.a = 0.3f * fade;
        sys::Graphics::DrawRect(RectX(x), RectY(y) + row_height / 2, 360, 1,
                                line);
      }
      continue;
    }

    // The flash of an entry that changed.
    if (app.flash_frames_ != 0 && app.flash_index_ == index) {
      Color flash = theme.selected_text_color;
      flash.a = 0.4f * app.flash_frames_ / MainApplication::kFlashFrames;
      sys::Graphics::DrawRect(16, RectY(y) + 1, 372, row_height, flash);
    }

    Color color = ctx.cursor == i ? theme.selected_text_color
                                  : theme.unselected_text_color;
    color.a *= fade;
    if (entry.IsReadOnly()) color.a *= 0.65f;

    // A mark on the left of a value that changed since the page opened.
    if (app.IsChanged(index)) {
      sys::Graphics::DrawRect(RectX(x) - 7, RectY(y) + 5, 4, 5, accent);
    }

    sys::Graphics::SetTextScale(0.6f, 0.6f);
    entry.GetNameText(name);
    if (index == app.GetSelectedIndex() && index < app.snapshot_count_ &&
        app.touch_[MainApplication::kTouchReset].IsDown() &&
        app.IsChanged(index)) {
      // The stylus holds Reset: the line shows the value of the page opening.
      MainApplication::GetValueTextOf(entry, app.snapshot_[index], value);
      color = theme.selected_text_color;
    } else if (index == app.GetSelectedIndex() && app.numpad_.IsHex() &&
               entry.IsInteger() &&
               app.GetEditor(entry) == MainApplication::Editor::kNumber) {
      // The Hex key of the numpad is on: the value shows in hexadecimal.
      core::Utils::Format(value, u"0x%lX", (u32)entry.ReadValue());
    } else {
      entry.GetValueText(value);
    }
    if (value[0] == 0 || entry.GetType() == kTypeIdle) {
      DrawRowText(x, y, name, color, ctx.cursor == i);
      continue;
    }
    // The values are aligned on the right: the eyes find them faster.
    const s32 name_width = sys::Graphics::GetTextWidth(name);
    const s32 value_width = sys::Graphics::GetTextWidth(value);
    const s32 value_x = kValueRight - value_width + shift;
    if (x + name_width + kValueGap > value_x) {
      // No space: the value follows the name on the same line.
      entry.GetDisplayValue(name);
      DrawRowText(x, y, name, color, ctx.cursor == i);
      continue;
    }
    // Two texts: spaces between the name and the value would add the small
    // error of each space, and push the value out of the screen.
    DrawRowText(x, y, name, color, ctx.cursor == i);
    DrawRowText(value_x, y, value, color, ctx.cursor == i);

    // The icon of the value, at half size, on the left of the value.
    const IconKind kind = entry.GetIconKind();
    if (kind == IconKind::kNone) continue;
    const s32 icon_x = RectX(value_x) - kLineIconWidth - 2;
    if (icon_x < RectX(x + name_width)) continue;
    // While Up / Down stay pressed, only the icons that are ready show.
    const u32 icon = entry.GetIconId((u32)entry.GetIndex());
    IconPool& icons = IconPool::GetInstance();
    const s32 slot = icons.Acquire(IconPool::kFirstLineSlot,
                                   IconPool::kLineSlotCount, kind, icon,
                                   app.hold_frames_ < kHoldNoLoadFrames);
    if (slot < 0) continue;
    icons.Draw(slot, kind, icon, icon_x,
               RectY(y) + (row_height - kLineIconHeight) / 2, kLineIconWidth,
               kLineIconHeight, Color(1, 1, 1, fade));
  }

  // The scroll bar: where the visible entries are in the page.
  const u32 count = app.entries_count_;
  if (count > ctx.display_count && ctx.display_count != 0) {
    constexpr s32 kTrackY = 4;
    constexpr s32 kTrackHeight = 222;
    s32 thumb = kTrackHeight * ctx.display_count / count;
    if (thumb < 12) thumb = 12;
    const s32 y = kTrackY + (kTrackHeight - thumb) * ctx.offset /
                                (count - ctx.display_count);
    Color track = theme.unselected_text_color;
    track.a = 0.25f;
    sys::Graphics::DrawRect(394, kTrackY, 2, kTrackHeight, track);
    sys::Graphics::DrawRect(393, y, 4, thumb, theme.selected_text_color);
  }
}
} // namespace ui
