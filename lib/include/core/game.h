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
 * @file game.h
 * @brief Selects the addresses and the constants of the target game.
 *
 * The Makefile defines GAME_ORAS (Omega Ruby and Alpha Sapphire) or
 * GAME_XY (X and Y). Each address of the library has one value for each
 * game. The value 0 means that nobody found the address for this game yet.
 *
 * For Omega Ruby the Makefile defines GAME_RUBY too (`make GAME=OR`). The
 * code of Omega Ruby v1.4 is the code of Alpha Sapphire v1.4, with two
 * words more in the constant pools (the number of Latios is not a value that
 * one instruction can load, the number of Latias is). So the ORAS addresses
 * of the code are the Alpha Sapphire addresses, moved by 4 bytes after
 * 0x003D1D58 and by 8 bytes after 0x003E98D4. The addresses of the data and
 * of the modules (CRO) do not move.
 *
 * @code
 * constexpr uptr kHealTeam = GAME_ADDRESS(0x0039F2E4, 0x003B5FC0);
 * //                                      X v1.5      Alpha Sapphire v1.4
 * @endcode
 */

#pragma once

#if defined(GAME_XY) && defined(GAME_ORAS)
#error "GAME_XY and GAME_ORAS are exclusive"
#elif defined(GAME_XY)
/// Selects the address of the target game: the first value for X/Y.
#define GAME_ADDRESS(xy, oras) (xy)
/// Selects a constant of the target game: the first value for X/Y.
#define GAME_CONSTANT(xy, oras) (xy)
#elif defined(GAME_ORAS)
#ifdef GAME_RUBY
namespace core {
namespace game {

/// The first address of the code of Alpha Sapphire that moves by 4 bytes in Omega Ruby.
constexpr unsigned int kRubyFirstMove = 0x003D1D58;
/// The first address of the code of Alpha Sapphire that moves by 8 bytes in Omega Ruby.
constexpr unsigned int kRubySecondMove = 0x003E98D4;
/// The end of the code (the start of the read-only data): nothing moves after it.
constexpr unsigned int kCodeEnd = 0x0057A000;

/// Gives the address in Omega Ruby of an address of Alpha Sapphire.
constexpr unsigned int RubyAddress(unsigned int address) {
  return (address >= kRubyFirstMove && address < kCodeEnd)
             ? address + (address < kRubySecondMove ? 4u : 8u)
             : address;
}

} // namespace game
} // namespace core
/// Selects the address of the target game: the second value for ORAS. For
/// Omega Ruby the address is moved with core::game::RubyAddress.
#define GAME_ADDRESS(xy, oras) (::core::game::RubyAddress(oras))
#else
/// Selects the address of the target game: the second value for ORAS.
#define GAME_ADDRESS(xy, oras) (oras)
#endif
/// Selects a constant of the target game: the second value for ORAS.
#define GAME_CONSTANT(xy, oras) (oras)
#else
#error "Build with -DGAME_XY or -DGAME_ORAS"
#endif

/// The title id of the target game, as a string for the folder of the plugin
/// on the SD card (sdmc:/luma/plugins/<title id>).
#if defined(GAME_XY)
#define GAME_TITLE_ID u"0004000000055D00"
#elif defined(GAME_RUBY)
#define GAME_TITLE_ID u"000400000011C400"
#else
#define GAME_TITLE_ID u"000400000011C500"
#endif
