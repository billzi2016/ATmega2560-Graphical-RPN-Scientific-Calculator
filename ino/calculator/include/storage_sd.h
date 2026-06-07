/*
 * 文件：storage_sd.h
 * 说明：声明 TF / MicroSD 存储模块接口。
 * 设计意图：把 SD 初始化、会话文件管理和日志追加入口统一收口。
 */

#pragma once

#include <Arduino.h>

#include "config.h"

namespace storage_sd {

// 存储模块结果码。
// 当前阶段先覆盖会话创建、日志追加和缓冲区异常等核心场景。
enum class ResultCode : uint8_t {
  kOk = 0,
  kNotReady,
  kNoActiveSession,
  kPathTooLong,
  kBufferTooLong,
  kOpenFailed,
  kWriteFailed,
};

// 当前存储状态快照。
// 该结构体既服务于后续实际落盘逻辑，也服务于界面层显示“当前会话写到哪里”的需求。
struct StorageState {
  bool ready = false;
  bool session_active = false;
  uint32_t session_id = 0;
  uint32_t record_count = 0;
  char current_path[config::kHistoryPathBufferSize] = {};
  unsigned long last_update_ms = 0;
};

/*
 * 函数：setup
 * 说明：初始化存储模块内部状态。
 */
void setup();

/*
 * 函数：tick
 * 说明：为后续卡检测、重挂载和延迟写入预留周期入口。
 */
void tick(unsigned long now_ms);

/*
 * 函数：isReady
 * 说明：返回存储策略层是否已经初始化完成。
 */
bool isReady();

/*
 * 函数：state
 * 说明：返回当前存储状态只读引用。
 */
const StorageState& state();

/*
 * 函数：startSession
 * 说明：创建新的会话编号并生成对应文件路径。
 */
ResultCode startSession(uint32_t next_session_id, unsigned long now_ms);

/*
 * 函数：appendLogLine
 * 说明：向当前会话追加一条日志记录。
 * 说明补充：当前阶段只累计记录数并更新时间，后续再替换为真实文件写入。
 */
ResultCode appendLogLine(const char* line, unsigned long now_ms);

/*
 * 函数：closeSession
 * 说明：关闭当前会话。
 */
void closeSession(unsigned long now_ms);

}  // namespace storage_sd
