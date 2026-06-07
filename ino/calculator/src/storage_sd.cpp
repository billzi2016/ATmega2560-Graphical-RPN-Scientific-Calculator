/*
 * 文件：storage_sd.cpp
 * 说明：TF / MicroSD 存储模块的第一版实现。
 * 设计意图：先把会话编号、路径命名和日志追加策略固定下来，后续再接真实文件系统写入。
 */

#include "../include/storage_sd.h"

#include <stdio.h>
#include <string.h>

namespace storage_sd {
namespace {

StorageState g_state;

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

}  // namespace

void setup() {
  // 当前阶段先把“会话命名和记录状态”这层逻辑初始化完成。
  // 真正的 SD 卡挂载和 FAT 文件写入后续再接。
  resetState();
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

  const ResultCode path_result = buildSessionPath(next_session_id);
  if (path_result != ResultCode::kOk) {
    g_state.session_active = false;
    g_state.session_id = 0;
    g_state.record_count = 0;
    g_state.last_update_ms = now_ms;
    return path_result;
  }

  g_state.session_active = true;
  g_state.session_id = next_session_id;
  g_state.record_count = 0;
  g_state.last_update_ms = now_ms;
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

  // 当前阶段先只维护“已经追加了多少条记录”的元数据。
  // 后续接入 SD 库时，在这里替换为真实文件追加和 flush。
  ++g_state.record_count;
  g_state.last_update_ms = now_ms;
  return ResultCode::kOk;
}

void closeSession(unsigned long now_ms) {
  g_state.session_active = false;
  g_state.last_update_ms = now_ms;
}

}  // namespace storage_sd
