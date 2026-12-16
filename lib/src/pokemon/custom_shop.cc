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
 * @file custom_shop.cc
 * @brief Changes the items of the shops, and sells Pokémon in the shops.
 *
 * The declarations are in pokemon/patch/custom_shop.h.
 */

#include "pokemon/patch/custom_shop.h"
#include "core/cheat_code_manager.h"
#include "core/hook.h"
#include "core/debug/problems.h"
#include "core/utils.h"
#include "overworld/patch/wild/gift_pokemon.h"
#include "pokemon/native/gift_pokemon_data.h"
#include "pokemon/native/shop_data.h"
#include "savedata/native/pokemon_team.h"
#include "system/native/file.h"
#include "ui/log.h"
#include "ui/native/app_layout_manager.h"
#include "core/address.h"
#include "pokemon/address.h"
#include "randomizer/randomizer.h"

namespace pokemon {

namespace {
core::Hook<void(ShopData*, ShopType, u32, void*, bool)> load_shop_items_hook;
core::Hook<void(ShopData*)> unload_shop_items_hook;
core::Hook<String*(ShopData*, s32)> get_item_name_hook;
core::Hook<String*(ShopData*, s32)> get_item_info_hook;
core::Hook<void(uptr)> disp_item_info_hook;
core::Hook<void(uptr)> purchase_item_hook;
core::Hook<bool(void*, ItemId, u16, void*)> add_item_hook;
} // namespace

void CustomShop::Initialize() {
  core::CheatCodeManager::Initialize(
      CheatCodeId::kPokemonShop,
      []() { GetInstance().is_pokemon_shop_enabled_ = true; },
      []() { GetInstance().is_pokemon_shop_enabled_ = false; }, false);
  load_shop_items_hook.Install(core::address::kLoadShopItems,
                               LoadShopItemsHook);
  unload_shop_items_hook.Install(core::address::kUnloadShopItems,
                                 UnloadShopItemsHook);
  get_item_name_hook.Install(core::address::kShopGetItemName, GetItemNameHook);
  get_item_info_hook.Install(core::address::kShopGetItemInfo, GetItemInfoHook);
  disp_item_info_hook.Install(core::address::kShopDisplayItemInfo,
                              DispItemInfoHook);
  purchase_item_hook.Install(core::address::kShopPurchaseItem,
                             PurchaseItemHook);
  add_item_hook.Install(core::address::kBagAddItem, AddItemHook);
}

void CustomShop::EnablePokemonShop(bool is_enabled) {
  core::CheatCode* code =
      core::CheatCodeManager::GetInstance().Get(CheatCodeId::kPokemonShop);
  if (code != nullptr && code->IsEnabled() != is_enabled) code->Toggle();
  GetInstance().is_pokemon_shop_enabled_ = is_enabled;
}

bool CustomShop::SetItems(const ShopItem* items, u32 count, u32 shop_id) {
  auto& shop = GetInstance();
  const ItemList list = {items, count, shop_id};
  ItemList* same = shop.item_lists_.Find(
      [shop_id](const ItemList& entry) { return entry.shop_id == shop_id; });
  if (same != nullptr) {
    *same = list;
    return true;
  }
  if (!shop.item_lists_.Add(list)) {
    core::Problems::Add(u"shop %u: more than %u item lists", shop_id,
                        kMaxItemLists);
    return false;
  }
  return true;
}

void CustomShop::RemoveItems(bool (*is_removed)(const ShopItem* items)) {
  GetInstance().item_lists_.RemoveIf(
      [is_removed](const ItemList& list) { return is_removed(list.items); });
}

void CustomShop::SetPokemons(const ShopPokemon* pokemons, u32 count, u32 shop_id) {
  auto& shop = GetInstance();
  shop.pokemons = pokemons;
  shop.pokemon_count = count;
  shop.pokemon_shop_id = shop_id;
}

bool CustomShop::PatchItemName(ItemId item, String* output) {
  if (item != kIcon) return false;
  const ShopPokemon* entry = GetSelectedPokemon();
  if (entry == nullptr) return false;
  GetSpeciesName(entry->species, output);
  return true;
}

void CustomShop::GetSpeciesName(SpeciesId species, String* output) {
  core::GameFunction<void(String*, SpeciesId)>::Call(
      address::kGetSpeciesName, output, species);
}

bool CustomShop::IsPokemonShop(const ShopData* data) {
  return data != nullptr && data == GetInstance().pokemon_data;
}

const ShopPokemon* CustomShop::GetPokemon(const ShopData* data, s32 index) {
  auto& shop = GetInstance();
  if (!IsPokemonShop(data)) return nullptr;
  if (shop.is_file_shop_) {
    if (index < 0 || (u32)index >= shop.file_pokemon_count_) return nullptr;
    return &shop.file_pokemons_[index];
  }
  if (index < 0 || (u32)index >= shop.pokemon_count) return nullptr;
  return &shop.pokemons[index];
}

const ShopPokemon* CustomShop::GetSelectedPokemon() {
  auto& shop = GetInstance();
  if (shop.pokemon_data == nullptr) return nullptr;
  uptr event = (uptr)shop.pokemon_data - kOffsetItems;
  s32 index = READ32(event + kOffsetCursor) +
              READ32(event + kOffsetDispCursor);
  return GetPokemon(shop.pokemon_data, index);
}

bool CustomShop::GivePokemon(const ShopPokemon& entry) {
  using Gift = GiftPokemonData;

  auto& param = Gift::GetInstance(kParamSlot);
  const Gift backup = param;

  param.species = entry.species;
  param.form = entry.form;
  param.level = entry.level;
  param.shiny = ShinyRoll::kRandom;
  param.ability_slot = Gift::kRandomAbility;
  param.nature = Gift::kRandomNature;
  param.item = Gift::kRandomItem;
  param.gender = GenderRoll::kRandom;
  param.egg_place = Gift::kNotAnEgg;
  param.move = MoveId::kNone;
  for (u32 i = 0; i < SIZE(param.iv); i++) {
    param.iv[i] = Gift::kRandomIv;
    param.contest[i] = 0;
  }

  bool given = AddPokemonToTeam(kParamSlot);

  param = backup;
  return given;
}

bool CustomShop::GiveMega(SpeciesId species, ItemId item) {
  using Gift = GiftPokemonData;

  auto& param = Gift::GetInstance(kParamSlot);
  const Gift backup = param;

  param.species = species;
  param.form = FormId::kNormal;
  param.level = 100;
  param.shiny = ShinyRoll::kNotShiny;
  param.ability_slot = Gift::kRandomAbility;
  param.nature = Gift::kRandomNature;
  param.item = static_cast<s32>(item);
  param.gender = GenderRoll::kRandom;
  param.egg_place = Gift::kNotAnEgg;
  param.move = MoveId::kNone;
  for (u32 i = 0; i < SIZE(param.iv); i++) {
    param.iv[i] = Gift::kRandomIv;
    param.contest[i] = 0;
  }

  bool given = AddPokemonToTeam(kParamSlot);

  param = backup;
  return given;
}

bool CustomShop::AddPokemonToTeam(u32 slot) {
  s32 args[3] = {2 * (s32)sizeof(s32), (s32)slot, 0};

  return overworld::GiftPokemon::AddPokemonWithoutRandomizer(
             nullptr, (u32*)args) != 0;
}

void CustomShop::LoadShopItemsHook(ShopData* data, ShopType type, u32 id,
                                   void* heap, bool for_sale) {
  load_shop_items_hook(data, type, id, heap, for_sale);

  auto& shop = GetInstance();
  shop.pokemon_data = nullptr;
  shop.is_file_shop_ = false;
  if (shop.log_shop_ids) {
    ui::Log::Print(u"shop: type=%u id=%u", type, id);
  }

  // A file of the Shop page of the studio comes first.
  if (LoadShopFile(data, type, id)) {
    shop.pokemon_data = data;
    shop.is_file_shop_ = true;
    return;
  }

  if (shop.is_pokemon_shop_enabled_ && shop.pokemons != nullptr &&
      shop.pokemon_count > 0 &&
      type == ShopType::kNormal &&
      (shop.pokemon_shop_id == kAnyShop || shop.pokemon_shop_id == id)) {
    u32 count = shop.pokemon_count < ShopData::kMaxItems
                  ? shop.pokemon_count
                  : ShopData::kMaxItems;
    for (u32 i = 0; i < count; i++) {
      data->items[i].id = kIcon;
      data->items[i].price = shop.pokemons[i].price;
    }
    data->count = count;
    shop.pokemon_data = data;
    return;
  }

  // The list of this shop, else the list for all the shops.
  const ItemList* list = shop.item_lists_.Find(
      [id](const ItemList& entry) { return entry.shop_id == id; });
  if (list == nullptr) {
    list = shop.item_lists_.Find(
        [](const ItemList& entry) { return entry.shop_id == kAnyShop; });
  }
  if (list == nullptr || list->items == nullptr) {
    if (type == ShopType::kNormal) randomizer::Randomizer::PatchShop(data);
    return;
  }

  const u32 count =
      list->count < ShopData::kMaxItems ? list->count : ShopData::kMaxItems;
  for (u32 i = 0; i < count; i++) {
    data->items[i].id = list->items[i].id;
    data->items[i].price = list->items[i].price;
  }
  data->count = count;
  if (type == ShopType::kNormal) randomizer::Randomizer::PatchShop(data);
}

namespace {
/// The folders of the shop files on the SD card, for each ShopType.
const c16* const kShopFolders[] = {u"money", u"points", u"tutor", u"miles",
                                   u"decoration"};

/// Writes `sdmc:/sango-studio/shop/<folder>/<id>.csv`.
void MakeShopPath(c16* path, const c16* folder, u32 id) {
  static const c16 kRoot[] = u"sdmc:/sango-studio/shop/";
  u32 at = 0;
  for (const c16* c = kRoot; *c != 0; c++) path[at++] = *c;
  for (const c16* c = folder; *c != 0; c++) path[at++] = *c;
  path[at++] = u'/';
  c16 digits[10];
  u32 count = 0;
  do {
    digits[count++] = static_cast<c16>(u'0' + id % 10);
    id /= 10;
  } while (id != 0 && count < 10);
  while (count > 0) path[at++] = digits[--count];
  for (const c16* c = u".csv"; *c != 0; c++) path[at++] = *c;
  path[at] = 0;
}

/// Reads the numbers of one line, split by commas. Returns the count.
u32 ReadLine(const c8*& text, const c8* end, u32* numbers, u32 capacity) {
  u32 count = 0;
  while (text < end && *text != '\n') {
    while (text < end && (*text == ' ' || *text == '\r')) text++;
    if (text < end && *text == '#') {
      while (text < end && *text != '\n') text++;
      break;
    }
    if (text < end && *text >= '0' && *text <= '9') {
      u32 value = 0;
      while (text < end && *text >= '0' && *text <= '9') {
        value = value * 10 + (u32)(*text - '0');
        text++;
      }
      if (count < capacity) numbers[count++] = value;
    } else if (text < end && *text != '\n') {
      text++;
    }
  }
  if (text < end && *text == '\n') text++;
  return count;
}
} // namespace

bool CustomShop::LoadShopFile(ShopData* data, ShopType type, u32 id) {
  if ((u32)type >= SIZE(kShopFolders)) return false;
  static c8 text[2048];
  c16 path[96];
  auto& shop = GetInstance();

  // The Pokémon shops: a file of the money shops with the species.
  if (type == ShopType::kNormal) {
    MakeShopPath(path, u"pokemon", id);
    const u32 size = sys::File::ReadAll(path, text, sizeof(text));
    if (size > 0) {
      const c8* at = text;
      const c8* end = text + size;
      u32 count = 0;
      while (at < end && count < ShopData::kMaxItems) {
        u32 n[4];
        // species, form, level, price
        if (ReadLine(at, end, n, 4) < 4 || n[0] == 0 || n[0] > 0xFFFF) continue;
        shop.file_pokemons_[count] = {static_cast<SpeciesId>(n[0]),
                                      static_cast<FormId>(n[1] & 0xFF),
                                      static_cast<u8>(n[2] ? n[2] : 1), n[3]};
        data->items[count].id = kIcon;
        data->items[count].price = n[3];
        count++;
      }
      if (count > 0) {
        shop.file_pokemon_count_ = count;
        data->count = count;
        return true;
      }
    }
  }

  MakeShopPath(path, kShopFolders[(u32)type], id);
  const u32 size = sys::File::ReadAll(path, text, sizeof(text) - 1);
  if (size == 0) return false;
  text[size] = '\0';
  // The game made its list already: a price of 0 keeps the price that the
  // game gave to the same entry, else 100.
  ShopItem original[ShopData::kMaxItems];
  const u32 original_count = data->count < ShopData::kMaxItems
                                 ? data->count
                                 : ShopData::kMaxItems;
  for (u32 i = 0; i < original_count; i++) original[i] = data->items[i];

  const c8* at = text;
  const c8* end = text + size;
  u32 count = 0;
  while (at < end && count < ShopData::kMaxItems) {
    u32 n[2];
    if (ReadLine(at, end, n, 2) < 2 || n[0] == 0 || n[0] > 0xFFFF) continue;
    u32 price = n[1];
    if (price == 0) {
      price = 100;
      for (u32 i = 0; i < original_count; i++) {
        if (static_cast<u32>(original[i].id) == n[0]) price = original[i].price;
      }
    }
    data->items[count].id = static_cast<ItemId>(n[0]);
    data->items[count]._0 = 0;
    data->items[count].price = price;
    count++;
  }
  if (count > 0) data->count = count;
  return false;
}

void CustomShop::UnloadShopItemsHook(ShopData* data) {
  auto& shop = GetInstance();
  if (shop.pokemon_data == data) shop.pokemon_data = nullptr;
  unload_shop_items_hook(data);
}

String* CustomShop::GetItemNameHook(ShopData* data, s32 index) {
  const ShopPokemon* entry = GetPokemon(data, index);
  if (entry == nullptr) {
    return get_item_name_hook(data, index);
  }
  GetSpeciesName(entry->species, data->name_buffer);
  return data->name_buffer;
}

String* CustomShop::GetItemInfoHook(ShopData* data, s32 index) {
  const ShopPokemon* entry = GetPokemon(data, index);
  if (entry == nullptr) {
    return get_item_info_hook(data, index);
  }
  c16 description[128];
  GetSpeciesName(entry->species, data->info_buffer);
  core::Utils::Format(description, u"%ls / Lv. %u", data->info_buffer->GetBuffer(),
                entry->level);
  data->info_buffer->Set(description);
  return data->info_buffer;
}

void CustomShop::DispItemInfoHook(uptr event) {
  disp_item_info_hook(event);

  if (!IsPokemonShop((ShopData*)(event + kOffsetItems))) return;
  auto* layout = (ui::AppLayoutManager*)READ32(event + kOffsetLayout);
  if (layout != nullptr) layout->HidePane(0, kIconPane);
}

void CustomShop::PurchaseItemHook(uptr event) {
  ShopData* data = (ShopData*)(event + kOffsetItems);
  const ShopPokemon* entry = GetPokemon(data, GetSelectedIndex(event));
  if (entry == nullptr) {
    purchase_item_hook(event);
    return;
  }

  auto& team = savedata::PokemonTeam::GetInstance();
  u32 free_slots = savedata::PokemonTeam::kMaxSlots - team.count;
  if (free_slots == 0) return;

  u32 bought = READ32(event + kOffsetBuyCount);
  if (bought > free_slots) {
    bought = free_slots;
    WRITE32(event + kOffsetBuyCount, bought);
  }

  auto& shop = GetInstance();
  shop.skip_bag_add = true;
  purchase_item_hook(event);
  shop.skip_bag_add = false;

  for (u32 i = 0; i < bought; i++) {
    GivePokemon(*entry);
  }
}

bool CustomShop::AddItemHook(void* bag, ItemId item, u16 count, void* heap) {
  if (GetInstance().skip_bag_add) return true;
  return add_item_hook(bag, item, count, heap);
}

s32 CustomShop::GetSelectedIndex(uptr event) {
  return READ32(event + kOffsetCursor) + READ32(event + kOffsetDispCursor);
}

} // namespace pokemon
