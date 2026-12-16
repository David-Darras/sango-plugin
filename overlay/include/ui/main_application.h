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
 * @file main_application.h
 * @brief The menu of the plugin.
 *
 * @see docs/concepts/menu.md
 * @see docs/tutorials/02-add-a-menu-page.md
 */

#pragma once

namespace ui {
class MainApplication;
}

/// A menu page: a function that adds the entries of the page.
typedef void (*menu_callback_t)(ui::MainApplication& app, void* args);

#include <type_traits>

#include "core/cheat_code_manager.h"
#include "system/native/controller.h"
#include "ui/application.h"
#include "ui/item_category.h"
#include "ui/name_list.h"
#include "ui/page_item.h"
#include "ui/painter.h"
#include "ui/theme.h"
#include "ui/widget/color_picker.h"
#include "ui/widget/keyboard.h"
#include "ui/widget/numpad.h"

namespace sys {
class Controller;
}

namespace ui {
struct Theme;

/**
 * Gives the names of the types for a list of the menu: the 18 types of the game,
 * "None" (the number 18) and the new types (the number 19 and more). The names
 * come from battle::GameExtension::AddType().
 * @param count Gets the number of names.
 */
const c8** GetTypeNames(u32* count);
/**
 * Gives the highest ability number that a list of the menu shows: 191 (the
 * last ability of the game), or more when a product or Sango Studio added
 * abilities (see battle::GameExtension::AddAbility()).
 */
u32 GetLastAbilityId();
/**
 * Gives the highest move number that a list of the menu shows: 622 (the last
 * move of the game), or more when a product or Sango Studio added moves (see
 * battle::GameExtension::AddMove()).
 */
u32 GetLastMoveId();
/**
 * @brief The menu of the plugin.
 *
 * The menu shows one page at a time. A page is a function that adds entries
 * with Add(). The With functions change the last entry.
 *
 * The controls: Up / Down select an entry (hold to go faster), L / R jump
 * to the previous / next section, Left / Right change the value (hold to go
 * faster), A runs the entry (or switches On / Off), Y pins the entry to the
 * quick access, a long press on Y opens the menu of the entry (copy, paste,
 * reset), X applies the numpad or the keyboard, B goes back. The bottom
 * screen shows the description of the entry and a touch editor for its
 * value. OnChange() writes the data back after each change.
 *
 * @code
 * void LoadMyPage(ui::MainApplication& app, void* args) {
 *   app.Add("Speed", speed).WithBounds(1, 4)
 *      .Add("Battle", ui::LoadBattlePage);
 * }
 * @endcode
 */
class MainApplication : public Application {
public:
  /// The frames of the animation of a page and of the opening and closing
  /// of the menu (the title, the buttons and the circle come in).
  static constexpr u8 kPieAnimFrames = 9;
  friend class Painter;
  friend class MainAppPainter;

  STATIC_INLINE MainApplication& GetInstance() { return instance_; }

  /// Draws the entries of the page on the top screen.
  void DrawTop(sys::Graphics& graphics) override;

  /// Draws the numpad or the keyboard on the bottom screen.
  void DrawBottom(sys::Graphics& graphics) override;

  /// Reads the buttons and updates the menu. Call it one time for each frame.
  void Update(sys::Controller& controller) override;

  /// Returns true when the menu is open.
  bool IsOpened() const { return is_opened_; };

  /// Returns true in walk mode: the menu stays on the top screen, and the
  /// game gets the buttons (L + R, or the Walk button, switches the mode).
  bool IsWalking() const { return is_opened_ && is_walking_; }

  /**
   * @brief Writes where the player is: the pages, the selected entry and its
   *        editor. core::FrameTrace writes it to the SD card.
   * @param out Receives the text (UTF-8).
   * @param size The size of `out`, in bytes.
   */
  void DescribeState(c8* out, u32 size) const;

  /// Closes the menu.
  void ForceClose();

  /**
   * @brief Opens a page over the current page (8 pages at most).
   * @param load_menu The page function.
   * @param args A value that the page function receives.
   * @param title The name of the page. The bottom screen shows it.
   */
  /// True when the open menu draws over the top screen (the old top list, or
  /// the results of a filter). A page on the bottom screen leaves the game.
  bool CoversTopScreen() const {
    return IsOpened() && !(painter_->ShowBottom() && !is_filtering_);
  }
  /// Walk mode: the game gets the buttons. L + R go back to the menu.
  void StartWalking() { SetWalking(true); }
  /// Opens the search page.
  void OpenSearch() { Open(LoadSearchPage, nullptr, "Search"); }

  void Open(menu_callback_t load_menu, void* args = nullptr,
            const c8* title = nullptr);

  /// Closes the current page and goes back to the previous page.
  void Close();

  /**
   * @brief Shows a short message on the bottom screen for two seconds, for
   *        example "Pokemon copied". Use it after an action that shows no
   *        change on the page.
   * @param message The message (UTF-8). The menu keeps a copy.
   */
  void ShowToast(const c8* message);

  /// Sets the object that draws the menu.
  void SetPainter(Painter& painter) {
    painter_ = &painter;
  }

  /**
   * @brief Shows a text for each value of the last entry (0 = first text).
   * @param array The texts.
   * @param array_size The number of texts.
   */
  MainApplication& WithArray(const c8* array[], u32 array_size) {
    entries_[entries_count_ - 1].WithArray(array, array_size);
    return *this;
  }

  /// Runs a function when the player changes or selects the last entry.
  MainApplication& WithCallback(callback_t callback) {
    entries_[entries_count_ - 1].WithCallback(callback);
    return *this;
  }

  /// Builds the page again when the value of the last entry changes.
  MainApplication& WithRefresh() {
    entries_[entries_count_ - 1].WithRefresh();
    return *this;
  }

  /// Sets the minimum value of the last entry.
  MainApplication& WithMin(s32 min) {
    entries_[entries_count_ - 1].WithMin(min);
    return *this;
  }

  /// Sets the maximum value of the last entry.
  MainApplication& WithMax(s32 max) {
    entries_[entries_count_ - 1].WithMax(max);
    return *this;
  }

  /// Sets the minimum and the maximum value of the last entry.
  MainApplication& WithBounds(u32 min, u32 max) {
    entries_[entries_count_ - 1].WithMin(min);
    entries_[entries_count_ - 1].WithMax(max);
    return *this;
  }

  /// Sets the step of a decimal value.
  MainApplication& WithFactor(f32 factor) {
    entries_[entries_count_ - 1].WithFactor(factor);
    return *this;
  }

  /// Sets the text that the bottom screen shows for the last entry. Use
  /// one or two short sentences.
  MainApplication& WithDescription(const c8* description) {
    if (entries_count_ > 0) {
      entries_[entries_count_ - 1].WithDescription(description);
    }
    return *this;
  }

  /// The player can see the value of the last entry, but cannot change it.
  MainApplication& WithReadOnly() {
    if (entries_count_ > 0) entries_[entries_count_ - 1].WithReadOnly();
    return *this;
  }

  /// Sets the function that gives the suggested values of the last entry
  /// (see PageItem::WithSuggestions()).
  MainApplication& WithSuggestions(suggest_t suggest) {
    if (entries_count_ > 0) {
      entries_[entries_count_ - 1].WithSuggestions(suggest);
    }
    return *this;
  }

  /// The player holds A for one second to run the last entry (see
  /// PageItem::WithConfirm()). Use it for an action that Undo cannot cancel.
  MainApplication& WithConfirm() {
    if (entries_count_ > 0) entries_[entries_count_ - 1].WithConfirm();
    return *this;
  }

  /// The menu shows the icons of the game for the value (see
  /// PageItem::WithIcons()).
  MainApplication& WithIcons(IconKind kind, const u16* ids = nullptr) {
    if (entries_count_ > 0) {
      entries_[entries_count_ - 1].WithIcons(kind, ids);
    }
    return *this;
  }

  /**
   * @brief Runs a function after each change of a value on this page.
   *
   * Use it when the entries change a copy of the game data: the function
   * writes the copy back at once (for example an encrypted Pokémon). The
   * player then never needs a "Save" entry.
   */
  MainApplication& OnChange(callback_t callback) {
    on_change_ = callback;
    return *this;
  }

  /**
     * @brief Checks that the game is in a process (for example the overworld).
     * @param vtable The vtable of the process, for example overworld::address::kVtable.
     * @return true when the game is in a different process. The page must
     *         then return at once: the menu closes it.
     */
  bool CheckProcess(uptr vtable);

  /// Builds the current page again. The page stays open.
  void Refresh();

  /// The type of a function that the menu calls when a page closes.
  typedef void (*page_closed_callback_t)(menu_callback_t page);

  /// Gives the menu a function to call when a page closes: the player goes
  /// back to the page before, or the menu closes. A page that reads a file
  /// into memory gives the memory back there. The menu keeps 4 functions at
  /// most; a function that it has already is not added again.
  static void SetPageClosedCallback(page_closed_callback_t callback);

  /// Adds an entry that enables or disables a cheat code.
  MainApplication& Add(const c8* name, CheatCodeId id) {
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_].Initialize(
          name, core::CheatCodeManager::GetInstance().Get(id), kTypeCheatCode);
      entries_count_++;
    }
    return *this;
  }

  /// Adds an entry that runs a function when the player presses A.
  MainApplication& Add(const c8* name, callback_t callback = nullptr) {
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_].Initialize(name, nullptr, kTypeIdle);
      entries_[entries_count_].WithCallback(callback);
      entries_count_++;
    }
    return *this;
  }

  MainApplication& Add(const c8* name, void* addr, u8 type) {
    if (entries_count_ < kMaxEntries)
      entries_[entries_count_++].Initialize(name, addr, type);
    return *this;
  }

  /// Adds an entry that opens a page.
  MainApplication& Add(const c8* name, menu_callback_t menu,
                       void* args = nullptr) {
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_].Initialize(name, (void*)menu, kTypeMenu);
      entries_[entries_count_].WithArgs(args);
      entries_count_++;
    }
    return *this;
  }

  MainApplication& Add(const c8* name, void*& addr) {
    if (entries_count_ < kMaxEntries)
      entries_[entries_count_++].Initialize(name, &addr, kTypePointer);
    return *this;
  }

  /// Adds an On/Off entry.
  MainApplication& Add(const c8* name, bool& addr) {
    if (entries_count_ < kMaxEntries)
      entries_[entries_count_++].Initialize(name, &addr, kTypeBoolean);
    return *this;
  }

  /// Adds an entry for some bits of a value.
  MainApplication& Add(const c8* name, void* addr, u32 offset, u32 size) {
    if (entries_count_ < kMaxEntries)
      entries_[entries_count_++].Initialize(name, addr, kTypeBits, offset,
                                            size);
    return *this;
  }

  /**
   * @brief Adds an entry for a text (UTF-16).
   * @param name The name of the entry.
   * @param addr The address of the text.
   * @param size The maximum number of characters.
   * @return The menu, to add more entries.
   */
  MainApplication& Add(const c8* name, c16* addr, u32 size) {
    if (entries_count_ < kMaxEntries)
      entries_[entries_count_++].Initialize(name, addr, kTypeUnicode, size);
    return *this;
  }

  /// Adds an entry that shows the name of a species.
  MainApplication& AddSpecies(const c8* name, u16& var) {
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_++].Initialize(name, (void*)&var, kTypeSpecies);
      WithBounds(0, static_cast<u32>(pokemon::SpeciesId::kCount)-1);
      WithIcons(IconKind::kPokemon);
    }
    return *this;
  }

  /// Adds an entry that shows the name of a type.
  MainApplication& AddType(const c8* name, u8& var) {
    u32 type_count = 0;
    const c8** types = GetTypeNames(&type_count);
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_++].Initialize(name, (void*)&var, kTypeU8);
      WithArray(types, type_count);
      WithIcons(IconKind::kType);
    }
    return *this;
  }

  /// Adds an entry that shows the name of an ability.
  MainApplication& AddAbility(const c8* name, u8& var) {
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_++].Initialize(name, (void*)&var, kTypeAbility);
      WithBounds(0, GetLastAbilityId());
    }
    return *this;
  }

  /// Adds an entry that shows the name of a move.
  MainApplication& AddMove(const c8* name, u16& var) {
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_++].Initialize(name, (void*)&var, kTypeMove);
      WithBounds(0, GetLastMoveId());
    }
    return *this;
  }

  /// Adds an entry that shows the name of an item.
  MainApplication& AddItem(const c8* name, u16& var) {
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_++].Initialize(name, (void*)&var, kTypeItem);
      WithBounds(0, GAME_CONSTANT(775, 1023));
      WithIcons(IconKind::kItem);
    }
    return *this;
  }

  /// Adds an empty line. L and R jump from one separator to the next.
  MainApplication& AddSeparator() {
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_++].Initialize("", nullptr, kTypeSeparator);
    }
    return *this;
  }

  /// Adds a section title. L and R jump from one section to the next.
  MainApplication& AddSection(const c8* name) {
    if (entries_count_ < kMaxEntries) {
      entries_[entries_count_++].Initialize(name, nullptr, kTypeSeparator);
    }
    return *this;
  }

  /**
   * @brief Puts the long sections of the page in folders.
   *
   * Call it first in the page. Each section of 4 entries or more becomes one
   * entry that opens a page with this section only. The short sections and
   * the entries before the first title stay in the page.
   */
  MainApplication& Folded() {
    fold_requested_ = true;
    return *this;
  }

  /// Adds the pinned entries. The player pins an
  /// entry with Y. Use it at the start of the first page.
  MainApplication& AddQuickAccess();

  /// Shows the page as a circle: the logo in the middle and one button for
  /// each entry (8 at most for each circle), the first one on top, then clockwise. Call it
  /// before the entries. Use it for the pages that only open other pages.
  /// More than 8 entries make several circles: L and R change the circle.
  MainApplication& AsPie() {
    if (!is_indexing_) is_pie_ = 1;
    return *this;
  }

#define ADD(type, type_id)                                      \
  MainApplication &Add(const c8 *name, type &var) {                  \
    if (entries_count_ < kMaxEntries)                           \
      entries_[entries_count_++].Initialize(name, (void *)&var, \
                                            kType##type_id);    \
    return *this;                                               \
  }

  ADD(u8, U8)
  ADD(u16, U16)
  ADD(u32, U32)
  ADD(u64, U64)
  ADD(s8, S8)
  ADD(s16, S16)
  ADD(s32, S32)
  ADD(s64, S64)
  ADD(f32, F32)
  ADD(f64, F64)

#undef ADD

  /// Adds an entry for an `enum class` value. The entry uses the integer type
  /// of the enum, with the same size.
  // The code uses `typename ...::type`: the `_t` aliases do not exist in
  // C++11.
  template <typename Enum,
            typename = typename std::enable_if<std::is_enum<Enum>::value>::type>
  MainApplication& Add(const c8* name, Enum& var) {
    return Add(
        name,
        reinterpret_cast<typename std::underlying_type<Enum>::type&>(var));
  }

  // The same method for the entries below. Different enums have the same size.
  // For example, `AddType` accepts `MoveType` and `TypeId`. One template for
  // each entry type replaces one function for each enum.
#define ADD_ENUM_ALIAS(method, raw)                                       \
  template <typename Enum, typename =                                     \
            typename std::enable_if<std::is_enum<Enum>::value>::type>     \
  MainApplication& method(const c8* name, Enum& var) {                    \
    static_assert(sizeof(Enum) == sizeof(raw),                            \
                  #method " requires an enum of the same width as " #raw);\
    return method(name, reinterpret_cast<raw&>(var));                     \
  }

  ADD_ENUM_ALIAS(AddSpecies, u16)
  ADD_ENUM_ALIAS(AddType, u8)
  ADD_ENUM_ALIAS(AddAbility, u8)
  ADD_ENUM_ALIAS(AddMove, u16)
  ADD_ENUM_ALIAS(AddItem, u16)

#undef ADD_ENUM_ALIAS

private:
  struct MenuContext {
    u8 cursor;
    u8 offset;
    u8 display_count;
    u16 list_offset = 0; ///< The first line that the list showed.
    menu_callback_t load_menu;
    void* args;
    const c8* title; ///< The name of the entry that opened the page.

    MenuContext()
      : cursor(0),
        offset(0),
        display_count(0),
        load_menu(nullptr),
        args(nullptr),
        title(nullptr) {
    }

    void Initialize(menu_callback_t menu, void* args, const c8* title) {
      cursor = 0;
      offset = 0;
      display_count = 0;
      list_offset = 0;
      this->load_menu = menu;
      this->args = args;
      this->title = title;
    }
  };

  /// A page in the way to an entry: the page function, its value and its
  /// name.
  struct Frame {
    menu_callback_t load;
    void* args;
    const c8* title;
  };

  /// A pinned entry. The menu keeps the way to the entry as a
  /// text ("Battle > Settings > [Display] Type Helper"), saves it in the
  /// settings file, and finds the entry again when the first page loads.
  struct Shortcut {
    PageItem item; ///< The entry, after the menu found it.
    callback_t on_change; ///< The OnChange() function of its page.
    c8 path[128]; ///< The pages, [the section], the name of the entry.
    c8 name[32]; ///< A copy of the name of the entry.
    bool is_available; ///< false: the page needs a different process.
  };

  /// One result of the search.
  struct SearchResult {
    Frame frames[8]; ///< The pages from the first page (kMaxContexts).
    u8 depth; ///< The number of pages after the first page.
    c8 section[24];
    c8 name[32];
    c8 where[64]; ///< The names of the pages, for the description.
  };

  /// A change, to cancel it.
  struct UndoState {
    PageItem item; ///< The entry that changed.
    u8 index; ///< Its index in the page.
    u8 size; ///< The size of the old value, in bytes.
    u8 bytes[128]; ///< The old value.
  };

  /// The touch buttons of the bottom screen.
  enum TouchId : u8 {
    kTouchSectionUp, ///< The five buttons of the navigation bar.
    kTouchSectionDown,
    kTouchPin,
    kTouchSearch,
    kTouchBack,
    kTouchUndo, ///< At the top-right corner, after a change.
    kTouchOff, ///< The two buttons of an On / Off entry.
    kTouchOn,
    kTouchRun, ///< The button of a page or of an action.
    kTouchMinus10,
    kTouchMinus1,
    kTouchPlus1,
    kTouchPlus10,
    kTouchRadial0, ///< The 8 buttons of the radial menu of the pins.
    kTouchChoice0 = kTouchRadial0 + 8, ///< The kMaxChoices buttons of a list.
    /// The kPickerCells cells of the grid of icons.
    kTouchPicker0 = kTouchChoice0 + 12,
    kTouchPagePrevious = kTouchPicker0 + IconPool::kGridSlotCount, ///< Pages.
    kTouchPageNext,
    kTouchPickerView, ///< Opens the list of the views of the grid.
    kTouchPickerFilter, ///< Opens the filter (the keyboard).
    kTouchReset, ///< Puts the value of the page opening back.
    kTouchHelp, ///< "?": the help of the controls.
    kTouchWalk, ///< Walk mode: the game gets the buttons.
    kTouchToMin, ///< The numpad: the smallest value.
    kTouchToMax, ///< The numpad: the largest value.
    kTouchHex, ///< The numpad: the hexadecimal keys.
    kTouchColorKeys, ///< The color picker: switch to the numpad.
    kTouchPageBack, ///< The small back button of a list or a circle.
    kTouchNoteClose, ///< The cross that closes a note.
    kTouchMinimize, ///< "-": the menu becomes a small icon.
    kTouchCloseMenu, ///< "X": the menu closes.
    kTouchNote, ///< "?": shows the note of the selected entry.
    kTouchMax,
  };

  /// The actions of the menu of an entry (a long press on Y).
  enum ContextAction : u8 {
    kContextCopy,
    kContextPaste,
    kContextReset,
    kContextPin,
    kContextUndo,
    kContextHelp,
    kContextCount,
  };

  /// The editor of the bottom screen for the selected entry.
  enum class Editor : u8 {
    kNone,
    kRun, ///< A page or an action.
    kSwitch, ///< On / Off.
    kChoices, ///< A short list of texts.
    kNumber, ///< The numpad and the step buttons.
    kText, ///< The keyboard.
    kPicker, ///< The grid of the values, with icons or names.
    kColor, ///< The color picker (a page of LoadColorPage()).
  };

  /// The views of the grid of values.
  enum PickerView : u8 {
    kViewQuick, ///< The recent values, then the suggested values.
    kViewAll, ///< All the values.
    kViewCategory, ///< The first category of items (+ ItemCategory).
    kViewCount = kViewCategory + (u8)ItemCategory::kCount,
  };

  /// The sets of values that keep their recent values.
  enum ValueKind : u8 {
    kValueSpecies,
    kValueItem,
    kValueMove,
    kValueAbility,
    kValueType,
    kValueBall,
    kValueKindCount,
    kValueNone = 0xFF,
  };

  MainApplication()
    : is_opened_(0),
      entries_count_(0),
      contexts_count_(0),
      is_walking_(0),
      is_quick_access_(0),
      is_pie_(0),
      is_indexing_(0),
      index_failed_(0),
      is_search_page_(0),
      are_settings_loaded_(0),
      is_radial_open_(0),
      is_radial_held_(0),
      process_vtable_(0),
      entries_(page_entries_),
      theme_(Theme::GetInstance()) {
    InitializeTouch();
  }

  MenuContext& GetContext() {
    return contexts_[contexts_count_ > 0 ? contexts_count_ - 1 : 0];
  }

  PageItem& GetSelectedEntry() {
    MenuContext& ctx = GetContext();
    return entries_[ctx.cursor + ctx.offset];
  }

  u32 GetSelectedIndex() {
    return GetContext().cursor + GetContext().offset;
  }

  bool AreKeysReleased(sys::Controller& ctrl);

  /// Selects the entry at `index` and scrolls to show it.
  void Select(u32 index);
  /// Moves the cursor by `delta` selectable entries.
  void MoveCursor(s32 delta, bool wrap);
  /// Moves the cursor to the next (1) or previous (-1) section.
  void JumpSection(s32 direction);
  /// Moves the cursor to a selectable entry after a page loads.
  void FinishLoad();
  /// Builds the page of the context that is on top, and hides the entries.
  void BuildOpenPage();
  /// Puts the sections of a page that called Folded() in folders. `load`
  /// and `args` are the page.
  void ApplyFolds(menu_callback_t load, void* args);
  /// The page of a folder: the page of `args` with one section.
  static void LoadFoldedPage(MainApplication& app, void* args);
  /// A page of 3 to 8 entries that are nearly all folders becomes a circle.
  void MakePieOfFolders();
  /// Places the buttons of a circle of `count` buttons.
  void LayoutPie(u32 count);
  /// Starts the animation of a new page: 1 for a deeper page, -1 back.
  void StartTransition(s32 direction);
  /// Moves the animations by one frame.
  void StepAnimations();

  // The quick access (menu_shortcuts.cc).

  /// Pins or unpins the entry at `index`.
  void TogglePin(u32 index);
  /// Returns the pin with this way, or -1.
  s32 FindPin(const c8* path) const;
  /// Opens the page of a pinned page, with the pages before it.
  void OpenPageShortcut(const Shortcut& shortcut);
  /// Adds the entries of a shortcut list to the page.
  void AddShortcuts(Shortcut* list, u32 count);
  /// Writes the way to the entry at `index`. Returns false when a page has
  /// no name.
  bool BuildPath(u32 index, c8* path, u32 size);
  /// Returns the shortcut at `index` of the quick access, or null.
  Shortcut* GetShortcut(u32 index);
  /// Removes a shortcut from a list.
  static void Remove(Shortcut* list, u8& count, u32 index);
  /// Reads the section (kSectionLength) and the name (kNameLength) of the
  /// entry at the end of a way.
  static void SplitPath(const c8* path, c8* section, c8* name);

  // The pages without the screen (menu_shortcuts.cc).

  /// Runs a page function into a second list of entries. The current page
  /// does not change. Returns false when the page needs a different process.
  bool LoadScratch(menu_callback_t load, void* args, const c8* page_path);
  /// Removes the entries that the maker of the ROM hides (ui::RomInfo) from
  /// the page that was just built. `page_path` is the way to the page, as
  /// BuildPath writes it (empty for the first page).
  void HideRomEntries(const c8* page_path);
  /// Writes the way to the page that the menu builds now.
  void GetOpenPagePath(c8* path, u32 size) const;
  /// Finds the entry of a shortcut way. Fills the pages of the way.
  bool Resolve(const c8* path, Frame* frames, u32& depth, PageItem* item,
               callback_t* on_change);
  /// Opens the pages of a way, then selects the entry.
  void NavigateTo(const Frame* frames, u32 depth, const c8* section,
                  const c8* name);
  /// Opens the page of a shortcut and selects its entry.
  void OpenShortcut(const Shortcut& shortcut);

  // The search (menu_shortcuts.cc).

  /// The page of the search: the text, then the results.
  static void LoadSearchPage(MainApplication& app, void* args);
  /// Looks for the text of the search in all the pages.
  void RunSearch();
  /// Opens the page of a result.
  void OpenSearchResult(u32 index);

  // The radial menu of the pins (menu_shortcuts.cc).

  /// Reads the buttons while the radial menu is open.
  void UpdateRadial(sys::Controller& controller);
  /// Draws the radial menu on the bottom screen.
  void DrawRadial();

  // The settings file (menu_settings.cc).

  /// Reads sdmc:/sango-studio/plugin/menu.ini: the theme, the options and the shortcuts.
  void LoadSettings();
  /// Writes sdmc:/sango-studio/plugin/menu.ini when a setting changed.
  void SaveSettings();

  /// Keeps the old value of an entry before a change (kMaxUndo changes).
  void SaveUndo(const PageItem& entry, u32 index);
  /// Keeps `size` bytes at `data` for Undo. The entry gives the name.
  void PushUndo(const PageItem& entry, u32 index, void* data, u32 size);

  // The color picker (main_application.cc).

  /**
   * @brief Finds the color of the page for an entry.
   * @param entry An entry of the page.
   * @param color Receives the address of the Color or the Color8.
   * @param is_byte Receives true for a Color8 (LoadColor8Page).
   * @return true when the entry is the red, green, blue or alpha value of
   *         the color of an open LoadColorPage() or LoadColor8Page().
   */
  bool GetColorTarget(const PageItem& entry, void*& color,
                      bool& is_byte) const;
  /// Reads the color that GetColorTarget() found.
  static Color ReadColor(const void* color, bool is_byte);
  /// Writes a color to the address that GetColorTarget() found.
  static void WriteColor(void* color, bool is_byte, const Color& value);
  /// Keeps the color of the page for Undo.
  void SaveColorUndo(const PageItem& entry, u32 index);
  /// Puts the old value of the last change back.
  void Undo();
  /**
   * @brief Changes the value of an entry, like the player: keeps the old
   *        value for Undo, writes the data back (OnChange) and builds the
   *        page again when the entry asks for it.
   * @param is_choice true when the player chose the value in a list: the
   *        value goes in the recent values.
   */
  void ApplyValue(u32 index, u64 value, bool is_choice);
  /// The end of a change of the entry at `index`: the flash,
  /// OnChange() and the new page. `selected` is a copy of the entry.
  void FinishChange(u32 index, const PageItem& selected);
  /// Puts the value of the page opening back (Reset).
  void ResetEntry(u32 index);

  // The tools of the entries (menu_tools.cc).

  /// Shows a message (UTF-16) on the bottom screen. See ShowToast().
  void ShowToastText(const c16* message);
  /// Writes the text of `value` for an entry, as GetValueText() would show
  /// it. `value` is a value of PageItem::ReadValue().
  static void GetValueTextOf(const PageItem& entry, u64 value, c16* buffer);
  /// Keeps the value of the entry at `index` (Copy).
  void CopyValue(u32 index);
  /// Returns true when the copied value fits the entry.
  bool CanPaste(const PageItem& entry) const;
  /// Writes the copied value into the entry at `index` (Paste).
  void PasteValue(u32 index);
  /// Opens the menu of the selected entry.
  void OpenContext();
  /// Returns true when the action of the menu of the entry can run.
  bool IsContextActionEnabled(u32 action);
  /// Runs an action of the menu of the entry.
  void RunContextAction(u32 action);
  /// Reads the buttons while the menu of the entry is open.
  void UpdateContext(sys::Controller& controller);
  /// Draws the menu of the entry in place of the editor.
  void DrawContext(const PageItem& entry);
  /// Draws the help of the controls on the bottom screen.
  void DrawHelp(Editor editor);
  /// Returns true when the bar of the numpad is a slider for the entry.
  static bool HasSlider(const PageItem& entry);

  // The changes since the page opened (main_application.cc).

  /// Keeps the values of the entries of the page.
  void TakeSnapshot();
  /// Returns true when the value of an entry changed since TakeSnapshot().
  bool IsChanged(u32 index) const;

  // The grid of values and the filter (menu_picker.cc).

  /// Returns true when the bottom screen shows the grid for the entry.
  bool UsesPicker(const PageItem& entry) const;
  /// Returns the number of values of the grid of an entry, or 0.
  u32 GetPickerCount(const PageItem& entry) const;
  /// Prepares the grid for the selected entry: the suggestions, the view.
  void PreparePicker(const PageItem& entry, u32 index);
  /// Fills the values of the current view (not for kViewAll).
  void BuildPickerView(const PageItem& entry);
  /// Returns true when a view of the grid has values for the entry.
  bool IsPickerViewAvailable(const PageItem& entry, u8 view) const;
  /// Returns the number of values of the current view.
  u32 GetViewCount(const PageItem& entry) const;
  /// Returns a value of the current view.
  u32 GetViewValue(u32 position) const;
  /// Returns the value under a cell of the grid, or -1.
  s32 GetCellValue(const PageItem& entry, s32 cell) const;
  /// Draws the list of the views of the grid.
  void DrawPickerViews(const PageItem& entry) const;
  /// Returns true when the value is in the suggestions of the entry.
  bool IsSuggested(u32 value) const;
  /// Returns the set of recent values of an entry, or kValueNone.
  ValueKind GetValueKind(const PageItem& entry) const;
  /// Adds a value to the recent values of its set.
  void AddValueRecent(const PageItem& entry, u32 value);
  /// Opens the filter for the selected entry.
  void OpenFilter(const PageItem& entry);
  /// Finds the values for the text of the filter.
  void RunFilter(const PageItem& entry);
  /// Reads the buttons while the filter is open.
  void UpdateFilter(sys::Controller& controller);
  /// Draws the results of the filter on the top screen.
  void DrawFilterResults();
  /// Draws the keyboard of the filter on the bottom screen.
  void DrawFilterKeyboard(const PageItem& entry);
  /// Runs the OnChange() function of the entry at `index`, when there is one.
  void RunOnChange(u32 index);
  /// Shows the value of the selected entry in the numpad or the keyboard.
  void PrepareEditor(const PageItem& entry);
  /// Returns the editor of the bottom screen for an entry.
  Editor GetEditor(const PageItem& entry) const;
  /// Places the touch buttons of the bottom screen.
  void InitializeTouch();
  /// True while the bottom screen shows the list of the page (the top screen
  /// shows the game). A touch on a line runs it or opens its editor.
  bool UsesList() const { return is_list_view_ && painter_->ShowBottom(); }
  /// Updates the list of the bottom screen: the stylus scrolls it and touches
  /// its lines, the buttons move in it.
  void UpdateList(sys::Controller& controller);
  /// Reads the stylus on the list. Returns the entry that the player touched,
  /// or -1. A drag scrolls the list.
  s32 ReadListTouch();
  /// Updates and draws a page that is a circle of buttons (see AsPie()).
  void UpdatePie(sys::Controller& controller);
  void DrawPie(u32 selected) const;
  /// The small back button, on the pages that have a page before them.
  void DrawPageBack() const;
  /// The close button of the title bar: a blue pill with a white X.
  void DrawCloseCross(TouchId id) const;
  /// The note of the selected entry on the whole bottom screen (Y). A cross
  /// closes it.
  /// Closes the menu, or makes it a small icon that the player can move.
  /// A touch on the icon (or the keys of the menu) opens the menu again.
  void CloseMenu(bool is_minimizing);
  /// Starts the animation of a page: the title, the credit, the buttons and
  /// the circle come in. `fades`: the whole screen fades in (the menu opens).
  void StartAnim(bool fades) {
    anim_ = 0;
    anim_dir_ = 1;
    anim_fades_ = fades;
  }
  /// The progress of the animation, from 0 to 1 (1 without animations).
  f32 AnimProgress() const {
    return theme_.animations ? (f32)anim_ / kPieAnimFrames : 1.0f;
  }
  /// The same, with a soft stop.
  f32 AnimEase() const {
    const f32 p = AnimProgress();
    return 1.0f - (1.0f - p) * (1.0f - p);
  }
  /// The menu closes at the end of its animation (or at once).
  void RequestClose(bool is_minimizing);
  void FinishClose(bool is_minimizing);
  /// The distance that a button of the title bar still has to slide.
  s16 SlideOffset(TouchId id) const;
  /// Reads the stylus on the icon. Returns true after a tap.
  bool UpdateIcon();
  void DrawIcon() const;
  void OpenNote();
  /// true when the selected entry of a list or a circle has a note.
  bool HasNote() const;
  void UpdateNote(sys::Controller& controller);
  void DrawNote() const;
  /// The title in the middle of the top and the credit in the middle of the
  /// bottom, on a list or a circle.
  void DrawScreenFrame(const c16* title = nullptr) const;
  /// The number of buttons of a circle (the entries that open or change
  /// something, not the titles of the sections).
  u32 PieCount() const;
  /// The entry of the n-th button of a circle, or -1.
  s32 PieEntry(u32 n) const;
  /// Draws the lines of the list on the bottom screen.
  void DrawList(u32 selected) const;
  /// Scrolls the list so that the selected entry shows.
  void ShowSelectedInList();
  /// The actions that the buttons and the touch screen ask for in one frame.
  struct Input {
    s32 move = 0; ///< The number of entries to move (Up / Down).
    s32 section = 0; ///< -1: previous section, 1: next section.
    s32 page = 0; ///< -1 / 1: the previous / next page of the grid.
    s32 step = 0; ///< The change of the value (Left / Right, -10 / +10).
    s32 choice = -1; ///< The index that the player touched, or -1.
    bool back = false;
    bool pin = false;
    bool filter = false; ///< Opens the filter of a grid of values (Y).
    bool run = false;
    bool edit = false; ///< Opens the editor of an entry that has an action too (A, a long touch).
    bool apply = false; ///< Applies the numpad or the keyboard.
    bool search = false;
    bool undo = false;
    bool reset = false; ///< Puts the value of the page opening back.
    bool help = false; ///< Shows the help of the controls.
    bool walk = false; ///< Starts the walk mode.
    bool context = false; ///< Opens the menu of the entry.
    bool has_number = false; ///< Writes `number` (Min, Max, the slider).
    s64 number = 0;
  };

  /// Shows the previous (-1) or the next (1) page of the grid of values.
  void ChangePickerPage(const PageItem& entry, s32 direction);

  // The steps of Update(). A step that returns true ends the frame.
  bool UpdateOpenState(sys::Controller& controller);
  void UpdateHelp(sys::Controller& controller);
  bool UpdateBottomEditor(PageItem& entry, Editor editor, u8 index);
  bool ReadInput(sys::Controller& controller, const PageItem& entry,
                 Editor editor, Input& input);
  void ApplyConfirm(sys::Controller& controller, const PageItem& entry,
                    Editor editor, u8 index, Input& input);
  bool RunAction(Input& input, PageItem& entry, const PageItem& selected,
                 Editor editor, u8 index);
  /// True for an entry that has a value and an action (the cry, the music): X or a tap runs the action, A or a long
  /// touch opens the editor that chooses the value.
  static bool HasValueAction(const PageItem& entry, Editor editor);
  bool ChangeEntry(const Input& input, PageItem& entry,
                   const PageItem& selected, Editor editor, u8 index);

  /// Builds the page again when the map or the part of the game changed: the
  /// pointers of the entries are then wrong. Returns true when it did.
  bool RefreshIfPlaceChanged();

  /// Starts or stops the walk mode (see IsWalking()).
  void SetWalking(bool is_walking);

  /// Reads the touch buttons of the bottom screen into `input`.
  void ReadTouch(const PageItem& entry, Input& input);
  /// Reads Min, Max, Hex and the slider of the numpad.
  void ReadNumberTouch(const PageItem& entry, Input& input);
  /// Draws the bottom screen of the menu (without the message).
  void DrawBottomPage(sys::Graphics& graphics);
  /// Draws the message of ShowToast() over the page: a box that is easy to see.
  void DrawToast() const;
  /// Draws the state of the game at the bottom of the bottom screen.
  void DrawFooter() const;
  /// Draws the navigation bar.
  void DrawNavigation(bool is_pinned) const;
  /// Reads the grid: the cells, the pages, the views and the filter.
  void ReadPickerTouch(const PageItem& entry, Input& input);
  /// Returns the name of a view of the grid.
  static const c8* GetViewName(u8 view);
  /// Draws one touch button.
  void DrawTouch(TouchId id, const c16* label, bool is_active,
                 bool is_enabled = true) const;
  /**
   * @brief Draws the grid of icons of an entry (Editor::kPicker): the page
   *        that contains the value, and the page buttons.
   * @param value The current value of the entry.
   */
  void DrawPicker(const PageItem& entry, s32 value) const;
  /// Draws a text, with a shadow when the theme asks for it.
  void DrawLabel(s32 x, s32 y, const c16* text, Color color) const;

  static constexpr u32 kMaxEntries = 64;
  static constexpr u32 kMaxContexts = 8;
  static constexpr u32 kMaxDisplayCount = 15;
  static constexpr u32 kLineHeight = 16;
  static constexpr u32 kMaxPins = 8;
  static constexpr u32 kMaxChoices = 12;
  /// The changes that Undo can cancel.
  static constexpr u32 kMaxUndo = 8;
  /// The recent values of each ValueKind.
  static constexpr u32 kMaxValueRecents = 6;
  /// The suggested values of an entry.
  static constexpr u32 kMaxSuggestions = 160;
  /// The lines of the results of the filter on the top screen.
  static constexpr u32 kFilterLines = 14;
  /// The cells of the grid of values: 6 columns, 3 rows.
  static constexpr u32 kPickerCells = IconPool::kGridSlotCount;
  static constexpr u32 kMaxResults = 16;
  static constexpr u32 kQueryLength = 24;
  static constexpr u32 kSectionLength = 24;
  static constexpr u32 kNameLength = 32;
  /// The number of frames of the flash after a change.
  static constexpr u32 kFlashFrames = 12;
  /// A long press: the frames that Y (or the stylus) stays down.
  static constexpr u32 kLongPressFrames = 30;
  /// The frames that the player holds A to run an action of WithConfirm().
  static constexpr u32 kConfirmFrames = 50;
  /// The frames that a message of ShowToast() stays.
  static constexpr u32 kToastFrames = 200;
  /// The characters of a message of ShowToast().
  static constexpr u32 kToastLength = 64;

  static MainApplication instance_;

  // The counters can reach kMaxEntries (64) and kMaxContexts (8):
  // 7 bits and 4 bits.
  u32 is_opened_ : 1;
  u32 entries_count_ : 7;
  u32 contexts_count_ : 4;
  u32 is_walking_ : 1; ///< Walk mode: the game sees the buttons.
  u32 is_quick_access_ : 1; ///< The page shows the quick access.
  u32 is_pie_ : 1; ///< The page is a circle of at most 8 buttons.
  u32 is_indexing_ : 1; ///< The page loads into the second list.
  u32 index_failed_ : 1; ///< CheckProcess failed while indexing.
  u32 is_search_page_ : 1; ///< The page is the search page.
  u32 are_settings_loaded_ : 1;
  u32 is_radial_open_ : 1;
  u32 is_radial_held_ : 1; ///< X stays pressed since it opened the menu.
  u32  : 12;

  uptr process_vtable_;

  PageItem page_entries_[kMaxEntries]; ///< The entries of the page.
  PageItem scratch_entries_[kMaxEntries]; ///< See LoadScratch().
  PageItem* entries_; ///< page_entries_, or scratch_entries_ while indexing.
  u8 scratch_count_ = 0;
  u8 pie_layout_ = 8; ///< The number of buttons that the places fit.
  bool right_wait_release_ = false; ///< Right opened a folder and is held.
  bool fold_requested_ = false; ///< The page called Folded().
  s8 fold_section_ = -1; ///< The section that a folder page shows.
  callback_t scratch_on_change_; ///< The OnChange() of the scratch page.

  MenuContext contexts_[kMaxContexts];
  Numpad numpad_;
  ColorPicker color_picker_;
  /// A page of colors shows the numpad (true) in place of the color picker.
  bool is_color_numpad_ = false;
  Keyboard keyboard_;
  Button touch_[kTouchMax];
  Editor editor_ = Editor::kNone; ///< The editor of the last frame.
  u32 hold_frames_ = 0; ///< The frames that Up or Down stays pressed.
  bool was_walk_combo_ = false; ///< L and R were both down last frame.
  u32 place_key_ = 0xFFFFFFFF; ///< The map (or none) of the last frame.
  u32 hold_step_frames_ = 0; ///< The frames that Left or Right stays pressed.
  callback_t on_change_; ///< The OnChange() function of the page.
  u8 prepared_index_ = 0xFF; ///< The entry that the editor shows.
  bool needs_prepare_ = true; ///< The editor must show the value again.

  Shortcut pins_[kMaxPins];
  u8 pin_count_ = 0;
  u8 touch_index_ = 0; ///< The selected entry when the buttons were reset.
  u8 first_pin_ = 0xFF; ///< The index of the first pin in the page.
  s8 radial_direction_ = -1; ///< The selected pin of the radial menu.

  c16 search_query_[kQueryLength] = {}; ///< The text of the search.
  SearchResult results_[kMaxResults];
  u8 result_count_ = 0;

  UndoState undo_[kMaxUndo]; ///< The changes, the oldest first.
  u8 undo_count_ = 0;

  /// The values of the entries when the page loaded (see TakeSnapshot()).
  u64 snapshot_[kMaxEntries];
  u8 snapshot_count_ = 0;

  // The grid of values (menu_picker.cc).
  u16 picker_list_[NameList::kMaxResults]; ///< The values of the view.
  u16 picker_list_count_ = 0;
  u16 picker_page_ = 0;
  u8 picker_view_ = kViewAll;
  u8 picker_index_ = 0xFF; ///< The entry of the grid.
  void* picker_address_ = nullptr; ///< The data of the entry of the grid.
  bool is_picker_views_open_ = false; ///< The list of the views shows.
  bool is_picker_touch_ = false; ///< A touch started in the grid.
  s16 picker_hover_ = -1; ///< The value under the stylus, or -1.
  bool picker_was_down_ = false; ///< The stylus touched the last frame.
  bool is_list_view_ = true; ///< The bottom screen shows the list.
  u16 list_offset_ = 0; ///< The first entry of the list.
  s16 list_scroll_ = 0; ///< The pixels of a drag that did not scroll a line.
  s16 list_touch_start_ = 0; ///< Where the stylus touched the list.
  s16 list_touch_last_ = 0;
  bool is_list_touch_ = false; ///< A touch started in the list.
  bool is_list_dragged_ = false; ///< The touch moved: it is not a tap.
  bool is_thumb_touch_ = false; ///< The stylus holds the bar of the list.
  u8 stick_hold_ = 0; ///< Frames that the Circle Pad has pointed the same way.
  s8 stick_direction_ = -1; ///< 0 up, 1 right, 2 down, 3 left, -1 none.
  u8 pie_page_ = 0; ///< The page of eight buttons that a circle shows.
  // The animation of a page and of the menu opening and closing: the frames
  // of progress, from 0 (out of the screen, transparent) to kPieAnimFrames.
  u8 anim_ = kPieAnimFrames;
  s8 anim_dir_ = 0; ///< 1: coming in, -1: going out, 0: still.
  bool anim_fades_ = false; ///< The whole screen fades (opening, closing).
  bool is_closing_ = false; ///< The menu plays its closing animation.
  bool close_minimizing_ = false; ///< The closing ends in the icon.
  mutable f32 fade_ = 1.0f; ///< The opacity of the screen now.
  mutable s16 draw_dx_ = 0; ///< DrawTouch() moves the button by this much.
  mutable s16 draw_dy_ = 0;
  bool is_minimized_ = false; ///< The menu is a small icon on the screen.
  bool is_icon_touch_ = false; ///< The stylus holds the icon.
  bool is_icon_moved_ = false; ///< The stylus dragged the icon.
  s16 icon_x_ = 286; ///< The place of the icon on the bottom screen.
  s16 icon_y_ = 206;
  s16 icon_grab_x_ = 0;
  s16 icon_grab_y_ = 0;
  bool is_note_open_ = false; ///< The note of the entry fills the screen.
  bool is_picked_ = false; ///< A line or a button of the page is selected.
  s8 pie_candidate_ = -1; ///< The button that the arrows point at now.
  u8 pie_frames_ = 0; ///< How long the arrows pointed at it.
  s8 pie_stable_ = -1; ///< The button that the arrows held for a few frames.
  s8 pie_armed_ = -1; ///< The button that opens when the arrows are released.
  u16 list_seen_ = 0xFFFF; ///< The selected entry the last time.
  u16 suggestions_[kMaxSuggestions];
  u8 suggestion_count_ = 0;
  u16 value_recents_[kValueKindCount][kMaxValueRecents] = {};
  u8 value_recent_counts_[kValueKindCount] = {};

  // The filter (menu_picker.cc).
  bool is_filtering_ = false;
  c16 filter_query_[kQueryLength] = {};
  u16 filter_results_[NameList::kMaxResults];
  u16 filter_count_ = 0;
  u16 filter_cursor_ = 0;
  u16 filter_offset_ = 0; ///< The first result on the screen.
  u32 filter_hold_frames_ = 0; ///< The frames that a scroll button stays down.

  // The tools of the entries (menu_tools.cc).
  bool is_context_open_ = false; ///< The menu of the entry shows.
  u8 context_cursor_ = 0; ///< The selected action (ContextAction).
  bool is_help_open_ = false; ///< The help of the controls shows.
  u32 y_hold_frames_ = 0; ///< The frames that Y stays down.
  u32 touch_hold_frames_ = 0; ///< The frames that the stylus stays on a line or a button.
  s32 touch_long_ = -1; ///< The entry whose line or button was held, or -1.
  /// The frames that the stylus stays on the description.
  u32 header_hold_frames_ = 0;
  bool has_clip_ = false; ///< Copy kept a value.
  bool is_clip_text_ = false; ///< The copied value is a text.
  bool is_clip_integer_ = false; ///< The copied value is a whole number.
  u8 clip_type_ = 0; ///< The type of the copied entry (PageItemType).
  s64 clip_number_ = 0; ///< A whole number (ReadNumber()).
  u64 clip_raw_ = 0; ///< A decimal number (ReadValue()).
  c16 clip_text_[64] = {}; ///< A text.
  c16 clip_label_[48] = {}; ///< The copied value, as the menu shows it.
  c16 toast_[kToastLength] = {};
  u8 toast_frames_ = 0;
  u8 confirm_frames_ = 0; ///< The frames that A stays down (WithConfirm()).
  u8 confirm_index_ = 0xFF; ///< The entry of confirm_frames_.
  bool is_confirm_done_ = false; ///< The action ran: wait for the release.
  bool is_sliding_ = false; ///< The stylus moves on the bar of the numpad.
  bool slider_was_down_ = false; ///< The stylus touched the last frame.
  s64 slide_value_ = 0; ///< The value under the stylus.

  // The animations. The values go to 0 (or to the target) frame by frame.
  f32 cursor_y_ = -1; ///< The y of the selection bar on the top screen.
  f32 transition_ = 0; ///< 1 when a page opens, then 0.
  s8 transition_direction_ = 1; ///< 1: deeper page, -1: back.
  u8 flash_index_ = 0xFF; ///< The entry that changed.
  u8 flash_frames_ = 0;

  Theme& theme_;
  Painter* painter_ = nullptr;
};
} // namespace ui
