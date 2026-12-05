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
 * @file address.h
 * @brief The addresses of the network domain: the connection to the access point of the console.
 *
 * They are the functions of the connection service that the game itself calls to connect to the Wi-Fi. The Studio Link calls them in the
 * same order as the game: start the service, make the default settings, register the event of a lost connection, connect.
 */

#pragma once

#include "core/game.h"
#include "core/types.h"

namespace net {
namespace address {

/// Returns true when the connection service of the game is started.
constexpr uptr kConnectionIsStarted = GAME_ADDRESS(0, 0x001F12EC);
/// Starts the connection service. Also sends its version to the service. Returns a result: negative when it fails.
constexpr uptr kConnectionStart = GAME_ADDRESS(0, 0x001F11D4);
/// Fills a block of 512 bytes (the first argument) with the default settings of the connection.
constexpr uptr kConnectionDefaultSettings = GAME_ADDRESS(0, 0x001F1500);
/// Registers the event (the first argument, its first word is its handle) that the service signals when the connection is lost.
constexpr uptr kConnectionRegisterLostEvent = GAME_ADDRESS(0, 0x001F15F8);
/// Connects to the access point, with the settings (the first argument). Waits until it is done. Returns a result.
constexpr uptr kConnectionConnect = GAME_ADDRESS(0, 0x001F1A00);

} // namespace address
} // namespace net
