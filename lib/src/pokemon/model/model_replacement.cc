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
 * @file model_replacement.cc
 * @brief Lets a product change the look of a Pokémon model.
 *
 * The declarations are in pokemon/patch/model/model_replacement.h.
 */

#include "pokemon/patch/model/model_replacement.h"
#include "core/hook.h"
#include "pokemon/patch/egg_design.h"
#include "pokemon/patch/species_table.h"
#include "pokemon/address.h"

namespace pokemon {

namespace {
core::Hook<void(void*, PokeInfo*, void*, void*, void*, void*)> create_hook;
} // namespace

void ModelReplacement::Initialize() {
  create_hook.Install(address::kReplacePokemonModel, CreateHook);
}

void ModelReplacement::CreateHook(void* model, PokeInfo* info, void* p0, void* p1,
                              void* p2, void* p3) {
  auto& feat = GetInstance();
  EggDesign::PatchModelRequest(info);
  SpeciesTable::PatchModelRequest(info);
  feat.on_create.Emit(info);
  create_hook(model, info, p0, p1, p2, p3);
}

} // namespace pokemon
