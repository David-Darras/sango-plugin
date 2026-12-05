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
 * @file studio_link.h
 * @brief The link to Sango Studio over Wi-Fi, for a console.
 *
 * With the link on, the plugin waits for Sango Studio on the port 5757. The studio sends the files that changed to the folder
 * `sdmc:/sango-studio`, and the usual `reload.bin` then makes the game read them. The menu shows the address of the console and a
 * code: the studio needs both. The link is off by default.
 *
 * One request is: the 4 letters `SLNK`, the command (1 byte), 1 byte of zero, the length of the path (2 bytes), the length of the data
 * (4 bytes), the path, the data. The answer is: `SLNK`, the status (1 byte), the version of the protocol (1 byte), 2 bytes of zero.
 *
 * | Command | Meaning |
 * | --- | --- |
 * | 1 | Hello: the data is the code. Must come first. |
 * | 2 | Begin a file: the path. The file is made empty. |
 * | 3 | Data of the file: at most 32768 bytes, added at the end. |
 * | 4 | End of the file. |
 * | 5 | Delete the file of the path. |
 *
 * A path in `luma/plugins/000400000011C500/` with the end `.3gx` goes to the SD card itself: it is how the studio updates the plugin.
 *
 * The status is 0 for done, 1 for a bad request, 2 for a wrong code, 3 for a file that cannot be written.
 */

#pragma once

#include "common.h"
#include "system/native/file.h"

namespace net {

/// The link to Sango Studio. See the file comment.
class StudioLink {
  MAKE_SINGLETON(StudioLink)

public:
  /// The steps of the link.
  enum class State : u8 { kOff, kStarting, kNoNetwork, kWaiting, kConnected, kFailed };

  /// The state of the switch: true starts the link.
  bool is_enabled = false;

  /// Does the work of the main thread: starts the link, writes the files that the studio sent. Called each frame.
  static void Update();

  INLINE State GetState() const { return state_; }

  /// The address of the console as text, like `192.168.1.20`. Empty when the console has no address.
  void FormatAddress(c8* out, u32 size) const;

  /// The code that the studio must give, 6 digits.
  INLINE u32 GetCode() const { return code_; }

  /// The step and the code of the last failure, as text, for the menu.
  void FormatError(c8* out, u32 size) const;

  /// The text of the state, for the menu.
  const c8* GetStateText() const;

private:
  static constexpr u32 kChunk = 32768;
  static constexpr u32 kPathMax = 120;

  /// One request that the thread of the network gives to the main thread, which writes the files.
  struct Job {
    volatile u32 step = 0;  ///< 0 free, 1 waits for the main thread, 2 done.
    u8 command = 0;
    u8 status = 0;
    u32 size = 0;
    c8 path[kPathMax + 1] = {};
    u8 data[kChunk];
  };

  static void WorkerMain(void* arg);
  void Serve(int client);
  bool Receive(int client, void* out, u32 size);
  bool Send(int client, u8 status);
  bool Submit();
#ifdef GAME_ORAS
  void ConnectLikeTheGame();
#endif
  void Fail(u32 step, s32 code);
  void Run();
  static bool IsGoodPath(const c8* path, u32 length);

  volatile State state_ = State::kOff;
  volatile bool is_running_ = false;
  volatile u32 address_ = 0;
  u32 code_ = 0;
  volatile u32 wifi_status_ = 0;  ///< 0 unknown, else the status of the Wi-Fi plus one.
  volatile u32 host_ = 0;
  volatile u32 ac_result_ = 0;
  volatile u32 connect_result_ = 0;
  volatile u32 last_error_ = 0;
  volatile u32 version_result_ = 0;
  volatile u32 error_step_ = 0;
  volatile s32 error_code_ = 0;
  Job job_;
  alignas(8) u8 settings_[512] = {};  ///< The settings of the connection, filled by the game.
  u32 lost_event_[16] = {};  ///< An event of the game: the first word is its handle.
  sys::File file_;
};

} // namespace net
