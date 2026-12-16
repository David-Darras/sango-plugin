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
 * @file menu_folds.cc
 * @brief The folders of the long pages (see MainApplication::Folded()).
 *
 * The page builds all its entries. Then the menu replaces each long section
 * with one entry that opens the same page with this section only.
 */

#include "ui/main_application.h"

namespace ui {

namespace {
// A section needs this number of entries to become a folder.
constexpr u32 kFolderSize = 4;
constexpr u32 kMaxSections = 24;
constexpr u32 kMaxFolders = 160;

// The page of a folder. The pages keep a pointer to it: it stays in memory,
// and the same folder always gets the same one.
struct FoldArgs {
  menu_callback_t load;
  void* args;
  u8 section;
};
FoldArgs fold_pool[kMaxFolders];
u32 fold_pool_count = 0;

FoldArgs* GetFoldArgs(menu_callback_t load, void* args, u8 section) {
  for (u32 i = 0; i < fold_pool_count; i++) {
    const FoldArgs& fold = fold_pool[i];
    if (fold.load == load && fold.args == args && fold.section == section) {
      return &fold_pool[i];
    }
  }
  if (fold_pool_count >= kMaxFolders) return nullptr;
  FoldArgs& fold = fold_pool[fold_pool_count++];
  fold.load = load;
  fold.args = args;
  fold.section = section;
  return &fold;
}

// The entries of the page, before the folders.
PageItem kept[64];
} // namespace

void MainApplication::LoadFoldedPage(MainApplication& app, void* args) {
  const FoldArgs* fold = static_cast<const FoldArgs*>(args);
  app.fold_section_ = static_cast<s8>(fold->section);
  fold->load(app, fold->args);
}

void MainApplication::ApplyFolds(menu_callback_t load, void* args) {
  if (!fold_requested_) return;
  fold_requested_ = false;
  if (is_pie_ || is_search_page_) return;

  // The titles of the sections, and where each one ends.
  u32 starts[kMaxSections];
  u32 count = 0;
  for (u32 i = 0; i < entries_count_ && count < kMaxSections; i++) {
    const c8* name = entries_[i].GetName();
    if (!entries_[i].IsSelectable() && name != nullptr && name[0] != '\0') {
      starts[count++] = i;
    }
  }
  if (count == 0) return;
  auto end_of = [&](u32 section) {
    u32 end = section + 1 < count ? starts[section + 1] : entries_count_;
    // An empty line before the next title does not belong to the section.
    while (end > starts[section] + 1 && !entries_[end - 1].IsSelectable()) {
      end--;
    }
    return end;
  };
  auto size_of = [&](u32 section) {
    u32 size = 0;
    for (u32 i = starts[section] + 1; i < end_of(section); i++) {
      if (entries_[i].IsSelectable()) size++;
    }
    return size;
  };

  if (fold_section_ >= 0) {
    // The page of a folder: the title and the entries of the section.
    if (static_cast<u32>(fold_section_) >= count) return;
    const u32 begin = starts[fold_section_];
    const u32 end = end_of(fold_section_);
    u32 total = 0;
    for (u32 i = begin; i < end; i++) entries_[total++] = entries_[i];
    entries_count_ = total;
    return;
  }

  u32 total = 0;
  u32 first = starts[0];
  for (u32 i = 0; i < first; i++) kept[total++] = entries_[i];
  for (u32 section = 0; section < count; section++) {
    const u32 begin = starts[section];
    const u32 end = section + 1 < count ? starts[section + 1] : entries_count_;
    FoldArgs* fold = size_of(section) >= kFolderSize
                         ? GetFoldArgs(load, args, static_cast<u8>(section))
                         : nullptr;
    if (fold != nullptr) {
      if (total >= 64) return;
      kept[total].Initialize(entries_[begin].GetName(),
                             reinterpret_cast<void*>(LoadFoldedPage),
                             kTypeMenu);
      kept[total].WithArgs(fold);
      total++;
    } else {
      for (u32 i = begin; i < end && total < 64; i++) kept[total++] = entries_[i];
    }
  }
  for (u32 i = 0; i < total; i++) entries_[i] = kept[i];
  entries_count_ = static_cast<u8>(total);
}

void MainApplication::MakePieOfFolders() {
  if (is_pie_ || is_search_page_ || is_quick_access_) return;
  u32 total = 0;
  u32 others = 0;
  for (u32 i = 0; i < entries_count_; i++) {
    if (!entries_[i].IsSelectable()) continue;
    total++;
    if (entries_[i].GetType() != kTypeMenu) others++;
  }
  // 3 to 8 buttons, and at most a quarter of them are not folders.
  if (total < 3 || total > 8 || others * 4 > total) return;
  is_pie_ = 1;
}

} // namespace ui
