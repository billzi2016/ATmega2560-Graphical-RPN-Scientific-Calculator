/*
 * 文件：types.h
 * 说明：定义应用层共享的基础类型、状态与错误码。
 * 设计意图：为后续各模块对齐状态语义，避免魔法数字和分散定义。
 * 使用原则：
 * 1. 这里放的是跨模块共享的基础类型。
 * 2. 某个类型如果只在单一模块内部使用，应优先留在对应模块，而不是无差别堆到这里。
 */

#pragma once

#include <Arduino.h>

#include "config.h"

enum class AppMode : uint8_t {
  kScientific = 0,
  kProgrammer,
  kHistory,
  kGraph,
  kMaintenance,
};

// 当前界面状态。
// 模式与界面拆开定义，是为了后续支持“同一模式下切多个页面”而不混淆状态含义。
enum class AppScreen : uint8_t {
  kTextHome = 0,
  kGraphHome,
  kGraphWindow,
  kGraphTrace,
  kGraphFunctionEdit,
  kGraphValueView,
  kGraphZeroView,
  kGraphMinView,
  kGraphMaxView,
  kHistoryView,
  kFileView,
  kSettings,
};

// 图形窗口编辑字段。
// 独立成枚举是为了让应用层和显示层都能明确知道当前正在编辑哪一项坐标范围。
enum class GraphWindowField : uint8_t {
  kXMin = 0,
  kXMax,
  kYMin,
  kYMax,
};

// 统一错误码。
// 当前先定义全局骨架需要的基础错误，后续各模块细化时再补充。
enum class ErrorCode : uint8_t {
  kOk = 0,
  kSdInitFailed,
  kDisplayInitFailed,
  kKeyboardInitFailed,
  kStackError,
  kDivisionByZero,
  kOverflow,
  kFileError,
  kParseError,
  kDomainError,
  kRootNotFound,
  kExtremumNotFound,
  kNotImplemented,
};

// 系统运行状态快照。
// 该结构体用于让上层统一观察系统是否完成各外设初始化，以及当前所处模式和最近错误。
struct SystemStatus {
  AppMode mode = AppMode::kScientific;
  AppScreen screen = AppScreen::kTextHome;
  ErrorCode last_error = ErrorCode::kOk;
  bool sd_ready = false;
  bool text_display_ready = false;
  bool graphics_display_ready = false;
  bool keyboard_ready = false;
  bool session_active = false;
  bool input_active = false;
  bool function_valid = false;
  uint8_t stack_used = 0;
  uint32_t session_id = 0;
  uint32_t record_count = 0;
  double stack_values[config::kRpnStackDepth] = {};
  double graph_x_min = -10.0;
  double graph_x_max = 10.0;
  double graph_y_min = -10.0;
  double graph_y_max = 10.0;
  GraphWindowField graph_window_field = GraphWindowField::kXMin;
  double graph_window_step = 1.0;
  bool graph_trace_active = false;
  double graph_trace_x = 0.0;
  double graph_trace_y = 0.0;
  double graph_trace_step = 0.5;
  bool graph_value_ready = false;
  double graph_value_x = 0.0;
  double graph_value_y = 0.0;
  bool graph_zero_ready = false;
  double graph_zero_x = 0.0;
  double graph_zero_y = 0.0;
  bool graph_min_ready = false;
  double graph_min_x = 0.0;
  double graph_min_y = 0.0;
  bool graph_max_ready = false;
  double graph_max_x = 0.0;
  double graph_max_y = 0.0;
  char input_line[config::kInputBufferSize] = {};
  char function_expression[config::kFunctionBufferSize] = {};
  char storage_path[config::kHistoryPathBufferSize] = {};
};
