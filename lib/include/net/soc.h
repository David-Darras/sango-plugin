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
 * @file soc.h
 * @brief The network service of the console, shared by the online mode and the Studio link.
 *
 * The service can start one time only. The two users call the same functions: the first call of
 * OpenSoc() starts it, the next calls do nothing.
 */

#pragma once

#include "common.h"

namespace net {

/// Takes the memory of the service from the heap of the game. Call it from the main thread, before OpenSoc().
/// Returns false when there is no memory.
bool PrepareSoc();

/// Starts the service of the network (one time). Call it from the thread that uses the sockets.
/// Returns 0 when it works, or the error code.
s32 OpenSoc();

} // namespace net
