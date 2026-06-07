/*
 * 文件：storage_sd.cpp
 * 说明：TF / MicroSD 存储模块的真实文件写入实现。
 * 设计意图：直接使用 Arduino SD 库完成卡初始化、会话编号分配和日志追加。
 */

#include "../include/storage_sd.h"

#include "../include/pins.h"

#include <SD.h>
#include <stdio.h>
#include <string.h>

namespace storage_sd {
namespace {

StorageState g_state;
uint32_t g_next_session_id = 1;

void clearPath() {
  for (size_t index = 0; index < sizeof(g_state.current_path); ++index) {
    g_state.current_path[index] = '\0';
  }
}

void resetState() {
  g_state.ready = false;
  g_state.session_active = false;
  g_state.session_id = 0;
  g_state.record_count = 0;
  clearPath();
  g_state.last_update_ms = 0;
}

ResultCode buildSessionPath(uint32_t session_id) {
  const int written = snprintf(g_state.current_path,
                               sizeof(g_state.current_path),
                               "%s%lu%s",
                               config::kLogDirectory,
                               static_cast<unsigned long>(session_id),
                               config::kLogFileExtension);

  if (written <= 0 || static_cast<size_t>(written) >= sizeof(g_state.current_path)) {
    clearPath();
    return ResultCode::kPathTooLong;
  }

  return ResultCode::kOk;
}

bool fileExistsForSession(uint32_t session_id) {
  char path[config::kHistoryPathBufferSize] = {};
  const int written = snprintf(path,
                               sizeof(path),
                               "%s%lu%s",
                               config::kLogDirectory,
                               static_cast<unsigned long>(session_id),
                               config::kLogFileExtension);
  if (written <= 0 || static_cast<size_t>(written) >= sizeof(path)) {
    return false;
  }

  return SD.exists(path);
}

void refreshNextSessionId() {
  uint32_t candidate = 1;
  while (fileExistsForSession(candidate)) {
    ++candidate;
  }
  g_next_session_id = candidate;
}

}  // namespace

void setup() {
  resetState();

  if (!SD.begin(pinout::kSdCs)) {
    g_state.ready = false;
    return;
  }

  refreshNextSessionId();
  g_state.ready = true;
}

void tick(unsigned long now_ms) {
  g_state.last_update_ms = now_ms;
}

bool isReady() {
  return g_state.ready;
}

const StorageState& state() {
  return g_state;
}

ResultCode startSession(uint32_t next_session_id, unsigned long now_ms) {
  if (!g_state.ready) {
    return ResultCode::kNotReady;
  }

  const uint32_t session_id = (next_session_id == 0) ? g_next_session_id : next_session_id;
  const ResultCode path_result = buildSessionPath(session_id);
  if (path_result != ResultCode::kOk) {
    g_state.session_active = false;
    g_state.session_id = 0;
    g_state.record_count = 0;
    g_state.last_update_ms = now_ms;
    return path_result;
  }

  File file = SD.open(g_state.current_path, FILE_WRITE);
  if (!file) {
    g_state.session_active = false;
    g_state.session_id = 0;
    g_state.record_count = 0;
    g_state.last_update_ms = now_ms;
    return ResultCode::kOpenFailed;
  }

  file.close();

  g_state.session_active = true;
  g_state.session_id = session_id;
  g_state.record_count = 0;
  g_state.last_update_ms = now_ms;
  g_next_session_id = session_id + 1;
  return ResultCode::kOk;
}

ResultCode appendLogLine(const char* line, unsigned long now_ms) {
  if (!g_state.ready) {
    return ResultCode::kNotReady;
  }

  if (!g_state.session_active) {
    return ResultCode::kNoActiveSession;
  }

  if (line == nullptr) {
    return ResultCode::kBufferTooLong;
  }

  if (strlen(line) >= 128) {
    return ResultCode::kBufferTooLong;
  }

  File file = SD.open(g_state.current_path, FILE_WRITE);
  if (!file) {
    return ResultCode::kOpenFailed;
  }

  if (!file.println(line)) {
    file.close();
    return ResultCode::kWriteFailed;
  }

  file.flush();
  file.close();

  ++g_state.record_count;
  g_state.last_update_ms = now_ms;
  return ResultCode::kOk;
}

void closeSession(unsigned long now_ms) {
  g_state.session_active = false;
  g_state.last_update_ms = now_ms;
}

}  // namespace storage_sd
