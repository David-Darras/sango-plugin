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
 * @file studio_link.cc
 * @brief The link to Sango Studio over Wi-Fi, for a console.
 *
 * The declarations are in net/studio_link.h.
 *
 * The thread of the network reads the requests. The files are written by the main thread (the same way as all the other files of the
 * plugin), one block of 32 KB for each frame at most.
 */

#include "net/studio_link.h"

#include <3ds/ipc.h>
#include <3ds/result.h>
#include <3ds/services/ac.h>
#include <3ds/svc.h>
#include <3ds/thread.h>
#include <arpa/inet.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "core/game_function.h"
#include "net/address.h"
#include "net/soc.h"
#include "plugin.h"

namespace net {
namespace {
constexpr u16 kPort = 5757;
// The version that the library of the game gives to the connection service.
constexpr u32 kClientVersion = 0x070101C8;
constexpr u32 kMagic = 0x4B4E4C53;  // "SLNK"
constexpr u8 kVersion = 1;
constexpr u32 kWorkerStackSize = 0x8000;
constexpr s32 kWorkerPriority = 0x30;
constexpr int kPollMs = 200;
// A client that sends nothing for 30 seconds is dropped.
constexpr int kIdlePolls = 150;
// The main thread has 10 seconds to write a block.
constexpr u32 kWriteWaitMs = 10000;

enum Command : u8 { kHello = 1, kBegin = 2, kData = 3, kEnd = 4, kDelete = 5 };
enum Status : u8 { kDone = 0, kBad = 1, kWrongCode = 2, kWriteFailed = 3 };

constexpr const c8 kRoot[] = "sdmc:/sango-studio/";
constexpr const c8 kPluginFolder[] = "luma/plugins/000400000011C500/";
constexpr const c8 kSdmc[] = "sdmc:/";

bool StartsWith(const c8* text, const c8* start) {
  for (u32 i = 0; start[i] != '\0'; i++) {
    if (text[i] != start[i]) return false;
  }
  return true;
}

// The files of the plugin (the end .3gx in the folder of the plugins of the card) go to the card itself, the other files to the
// folder of the studio.
bool IsPlugin(const c8* path) {
  u32 end = 0;
  while (path[end] != '\0') end++;
  return StartsWith(path, kPluginFolder) && end > 4 && path[end - 4] == '.' && path[end - 3] == '3' &&
         path[end - 2] == 'g' && path[end - 1] == 'x';
}

// The path of a file in UTF-16, from its path.
void FullPath(const c8* path, bool is_plugin, c16* out, u32 size) {
  const c8* root = is_plugin ? kSdmc : kRoot;
  u32 length = 0;
  for (; root[length] != '\0' && length + 1 < size; length++) out[length] = (c16)root[length];
  for (u32 i = 0; path[i] != '\0' && length + 1 < size; i++) out[length++] = (c16)path[i];
  out[length] = 0;
}
} // namespace

bool StudioLink::IsGoodPath(const c8* path, u32 length) {
  if (length == 0 || length > kPathMax) return false;
  if (path[0] == '/' || path[length - 1] == '/') return false;
  for (u32 i = 0; i < length; i++) {
    const c8 c = path[i];
    const bool is_letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    if (!is_letter && c != '_' && c != '-' && c != '.' && c != '/') return false;
    // No empty folder name, no "." or ".." (a name that is made of points).
    if (c == '/' && path[i - 1] == '/') return false;
    if (c == '.' && (i == 0 || path[i - 1] == '/' || path[i - 1] == '.')) {
      // A name that starts with a point is refused.
      return false;
    }
  }
  return true;
}

bool StudioLink::Receive(int client, void* out, u32 size) {
  u8* bytes = (u8*)out;
  u32 done = 0;
  int idle = 0;
  while (done < size) {
    if (!is_enabled) return false;
    pollfd pfd = {client, POLLIN, 0};
    if (poll(&pfd, 1, kPollMs) <= 0) {
      if (++idle >= kIdlePolls) return false;
      continue;
    }
    idle = 0;
    const ssize_t got = recv(client, bytes + done, size - done, 0);
    if (got <= 0) return false;
    done += (u32)got;
  }
  return true;
}

bool StudioLink::Send(int client, u8 status) {
  u8 answer[8] = {};
  memcpy(answer, &kMagic, 4);
  answer[4] = status;
  answer[5] = kVersion;
  u32 done = 0;
  while (done < sizeof(answer)) {
    const ssize_t put = send(client, answer + done, sizeof(answer) - done, 0);
    if (put <= 0) return false;
    done += (u32)put;
  }
  return true;
}

bool StudioLink::Submit() {
  job_.step = 1;
  __sync_synchronize();
  for (u32 waited = 0; job_.step != 2; waited++) {
    if (waited >= kWriteWaitMs) {
      job_.step = 0;
      return false;
    }
    svcSleepThread(1000000);
  }
  return true;
}

void StudioLink::Serve(int client) {
  state_ = State::kConnected;
  bool is_known = false;
  for (;;) {
    u8 header[12];
    if (!Receive(client, header, sizeof(header))) break;
    u32 magic = 0, data_size = 0;
    u16 path_length = 0;
    memcpy(&magic, header, 4);
    memcpy(&path_length, header + 6, 2);
    memcpy(&data_size, header + 8, 4);
    const u8 command = header[4];
    if (magic != kMagic || path_length > kPathMax || data_size > kChunk) break;

    c8 path[kPathMax + 1] = {};
    if (path_length != 0 && !Receive(client, path, path_length)) break;
    if (data_size != 0 && !Receive(client, job_.data, data_size)) break;

    if (command == kHello) {
      c8 expected[8];
      snprintf(expected, sizeof(expected), "%06u", (unsigned)code_);
      const bool is_right = data_size == 6 && memcmp(job_.data, expected, 6) == 0;
      is_known = is_right;
      if (!Send(client, is_right ? kDone : kWrongCode) || !is_right) break;
      continue;
    }
    if (!is_known) {
      Send(client, kWrongCode);
      break;
    }

    u8 status = kDone;
    const bool needs_path = command == kBegin || command == kDelete;
    if (command < kBegin || command > kDelete || (needs_path && !IsGoodPath(path, path_length))) {
      status = kBad;
    } else {
      job_.command = command;
      job_.size = data_size;
      memcpy(job_.path, path, sizeof(job_.path));
      status = Submit() ? job_.status : kWriteFailed;
      job_.step = 0;
    }
    if (!Send(client, status)) break;
  }
  // A file that stays open is closed by the main thread.
  job_.command = kEnd;
  job_.size = 0;
  Submit();
  job_.step = 0;
}

#ifdef GAME_ORAS
void StudioLink::ConnectLikeTheGame() {
  // The calls of the game, in its own order. The first argument of each one is in the register r0.
  using Pointer = core::GameFunction<s32(void*)>;
  using NoArgument = core::GameFunction<s32()>;
  const s32 is_started = NoArgument::Call(address::kConnectionIsStarted);
  s32 result = 0;
  if ((is_started & 0xFF) == 0) result = NoArgument::Call(address::kConnectionStart);
  ac_result_ = (u32)result;
  if (result < 0) return;
  result = Pointer::Call(address::kConnectionDefaultSettings, settings_);
  if (result < 0) {
    connect_result_ = (u32)result;
    return;
  }
  if (lost_event_[0] == 0) {
    Handle handle = 0;
    if (R_SUCCEEDED(svcCreateEvent(&handle, RESET_STICKY))) lost_event_[0] = handle;
  }
  Pointer::Call(address::kConnectionRegisterLostEvent, lost_event_);
  connect_result_ = (u32)Pointer::Call(address::kConnectionConnect, settings_);
}
#endif

void StudioLink::WorkerMain(void*) {
  StudioLink& self = GetInstance();
  const s32 open_result = OpenSoc();
  if (open_result != 0) {
    self.Fail(2, open_result);
    self.is_running_ = false;
    return;
  }
#ifdef GAME_ORAS
  if ((u32)gethostid() == 0) self.ConnectLikeTheGame();
#else
  // The state of the Wi-Fi, for the menu when something fails.
  const Result ac_result = acInit();
  self.ac_result_ = (u32)ac_result;
  if (R_SUCCEEDED(ac_result)) {
    // The start of the library of the game sends its version to the service (command 0x40). The library of the homebrew programs does
    // not, and the service then refuses to connect.
    u32* command = getThreadCommandBuffer();
    command[0] = IPC_MakeHeader(0x40, 1, 2);
    command[1] = kClientVersion;
    command[2] = IPC_Desc_CurProcessId();
    command[3] = 0;
    const Result version = svcSendSyncRequest(*acGetSessionHandle());
    self.version_result_ = R_SUCCEEDED(version) ? (u32)command[1] : (u32)version;
  }
  if (R_SUCCEEDED(ac_result)) {
    u32 wifi = 0;
    const Result status_result = ACU_GetWifiStatus(&wifi);
    self.ac_result_ = (u32)status_result;
    if (R_SUCCEEDED(status_result)) self.wifi_status_ = wifi + 1;
  }
  // A game does not have a connection by itself: asks the system for one, and waits at most 15 seconds.
  if (R_SUCCEEDED(ac_result) && self.wifi_status_ == 0 && gethostid() == 0) {
    acuConfig config;
    Result connect = ACU_CreateDefaultConfig(&config);
    // The same area and access points as the SDK: the local network is enough (no test of the internet), all the saved access points.
    if (R_SUCCEEDED(connect)) connect = ACU_SetNetworkArea(&config, 2);
    if (R_SUCCEEDED(connect)) connect = ACU_SetAllowApType(&config, 0xFF);
    if (R_SUCCEEDED(connect)) connect = ACU_SetRequestEulaVersion(&config);
    Handle event = 0;
    if (R_SUCCEEDED(connect)) connect = svcCreateEvent(&event, RESET_ONESHOT);
    if (R_SUCCEEDED(connect)) connect = ACU_ConnectAsync(&config, event);
    if (R_SUCCEEDED(connect)) {
      svcWaitSynchronization(event, 15000000000LL);
      // The result of the connection. Without it, the system keeps waiting for it (and "not connecting" is all that the status says).
      u32* command = getThreadCommandBuffer();
      command[0] = IPC_MakeHeader(0x5, 0, 2);
      command[1] = IPC_Desc_CurProcessId();
      command[2] = 0;
      connect = svcSendSyncRequest(*acGetSessionHandle());
      if (R_SUCCEEDED(connect)) connect = (Result)command[1];
      if (R_SUCCEEDED(connect)) {
        u32 after = 0;
        connect = ACU_GetWifiStatus(&after);
        if (R_SUCCEEDED(connect)) self.wifi_status_ = after + 1;
      }
    }
    if (event != 0) svcCloseHandle(event);
    // The error code of the system (the one of the form 003-1102 in its settings), when the connection failed.
    u32 last_error = 0;
    if (R_FAILED(connect) && R_SUCCEEDED(ACU_GetLastErrorCode(&last_error))) self.last_error_ = last_error;
    self.connect_result_ = (u32)connect;
  }
#endif
  // Without an address, waits: the connection that the game opens by itself (the online part of the PSS, for example) gives one.
  while (self.is_enabled && (u32)gethostid() == 0) {
    self.state_ = State::kNoNetwork;
    svcSleepThread(1000000000LL);
  }
  if (!self.is_enabled) {
    self.state_ = State::kOff;
    self.is_running_ = false;
    return;
  }
  self.state_ = State::kStarting;
  self.host_ = (u32)gethostid();
  int server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (server < 0) {
    // A second try with the default protocol, and the first error is the one that the menu shows.
    const int first_error = errno;
    server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
      self.Fail(3, first_error);
      return;
    }
  }
  sockaddr_in local = {};
  local.sin_family = AF_INET;
  local.sin_port = htons(kPort);
  local.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(server, (sockaddr*)&local, sizeof(local)) != 0) {
    const int error = errno;
    closesocket(server);
    self.Fail(4, error);
    return;
  }
  if (listen(server, 1) != 0) {
    const int error = errno;
    closesocket(server);
    self.Fail(5, error);
    return;
  }
  self.address_ = (u32)gethostid();
  self.state_ = State::kWaiting;
  u32 idle_polls = 0;
  while (self.is_enabled) {
    pollfd pfd = {server, POLLIN, 0};
    if (poll(&pfd, 1, kPollMs) <= 0) {
#ifdef GAME_ORAS
      // The connection can be lost (the console sleeps, the router restarts): connects again, the same way.
      if (++idle_polls >= 25) {
        idle_polls = 0;
        if ((u32)gethostid() == 0) self.ConnectLikeTheGame();
        self.address_ = (u32)gethostid();
      }
#endif
      continue;
    }
    const int client = accept(server, nullptr, nullptr);
    if (client < 0) continue;
    self.Serve(client);
    closesocket(client);
    if (self.is_enabled) self.state_ = State::kWaiting;
  }
  closesocket(server);
  self.state_ = State::kOff;
  self.is_running_ = false;
}

void StudioLink::Run() {
  if (job_.step != 1) return;
  c16 full[kPathMax + 32];
  const bool is_plugin = IsPlugin(job_.path);
  u8 status = kDone;
  if (job_.command == kBegin) {
    file_.Close();
    // The folders on the way.
    c8 folder[kPathMax + 1];
    for (u32 i = 0; job_.path[i] != '\0'; i++) {
      if (job_.path[i] != '/') continue;
      memcpy(folder, job_.path, i);
      folder[i] = '\0';
      FullPath(folder, is_plugin, full, sizeof(full) / sizeof(full[0]));
      sys::File::CreateDirectory(full);
    }
    FullPath(job_.path, is_plugin, full, sizeof(full) / sizeof(full[0]));
    sys::File::Delete(full);
    file_.Open(full);
    if (!file_.IsOpen()) status = kWriteFailed;
  } else if (job_.command == kData) {
    if (file_.IsOpen()) file_.Write(job_.data, job_.size);
    else status = kWriteFailed;
  } else if (job_.command == kEnd) {
    file_.Close();
  } else if (job_.command == kDelete) {
    FullPath(job_.path, is_plugin, full, sizeof(full) / sizeof(full[0]));
    sys::File::Delete(full);
  }
  job_.status = status;
  __sync_synchronize();
  job_.step = 2;
}

void StudioLink::Update() {
  StudioLink& self = GetInstance();
  self.Run();
  // Off, then on again: a new try.
  if (!self.is_enabled && self.state_ == State::kFailed) self.state_ = State::kOff;
  if (!self.is_enabled || self.is_running_) return;
  // Starts the thread of the network.
  if (self.state_ == State::kFailed) return;
  if (!PrepareSoc()) {
    self.Fail(1, 0);
    return;
  }
  if (self.code_ == 0) self.code_ = (u32)(svcGetSystemTick() % 900000ULL) + 100000;
  self.state_ = State::kStarting;
  self.is_running_ = true;
  if (!threadCreate(WorkerMain, nullptr, kWorkerStackSize, kWorkerPriority, -1, true)) {
    self.Fail(6, 0);
    self.is_running_ = false;
  }
}

void StudioLink::Fail(u32 step, s32 code) {
  error_step_ = step;
  error_code_ = code;
  is_running_ = false;
  state_ = State::kFailed;
}

void StudioLink::FormatError(c8* out, u32 size) const {
  const c8* what = "no address yet";
  switch (error_step_) {
    case 1: what = "no memory for the network"; break;
    case 2: what = "the network service did not start"; break;
    case 3: what = "no socket"; break;
    case 4: what = "port 5757 is not free"; break;
    case 5: what = "cannot listen"; break;
    case 6: what = "no thread"; break;
  }
  snprintf(out, size, "Error %u: %s (%08X) wifi %u ac %08X conn %08X err %u ver %08X ip %u", (unsigned)error_step_, what, (unsigned)error_code_, (unsigned)wifi_status_, (unsigned)ac_result_, (unsigned)connect_result_, (unsigned)last_error_, (unsigned)version_result_, (unsigned)(host_ != 0));
}

void StudioLink::FormatAddress(c8* out, u32 size) const {
  const u32 address = address_;
  if (address == 0) {
    snprintf(out, size, "no address");
    return;
  }
  snprintf(out, size, "%u.%u.%u.%u", (unsigned)(address & 0xFF), (unsigned)((address >> 8) & 0xFF),
           (unsigned)((address >> 16) & 0xFF), (unsigned)(address >> 24));
}

const c8* StudioLink::GetStateText() const {
  switch (state_) {
    case State::kOff: return "Off";
    case State::kStarting: return "Starting...";
    case State::kNoNetwork: return "No Wi-Fi address yet (see the error line)";
    case State::kWaiting: return "Waiting for Sango Studio";
    case State::kConnected: return "Sango Studio is connected";
    case State::kFailed: return "Failed (see the error below)";
  }
  return "";
}

} // namespace net
