/*
 * 文件：app.cpp
 * 说明：应用主入口实现。
 * 设计意图：这里现在只保留模块初始化、主循环调度和计算核心串联，
 *           图形状态机、输入缓冲、函数编辑和键位映射都拆到独立模块。
 */

#include "../include/app.h"

#include "../include/calculator_core.h"
#include "../include/config.h"
#include "../include/diagnostics.h"
#include "../include/display_graphics_st7920.h"
#include "../include/display_manager.h"
#include "../include/display_text_lcd2004.h"
#include "../include/function_editor.h"
#include "../include/graph_controller.h"
#include "../include/input_buffer.h"
#include "../include/keyboard_matrix_10x10.h"
#include "../include/keymap.h"
#include "../include/pins.h"
#include "../include/storage_sd.h"

#include <string.h>

namespace app {
namespace {

SystemStatus g_status;

ErrorCode mapCalculatorResult(calculator_core::ResultCode result) {
  switch (result) {
    case calculator_core::ResultCode::kOk:
      return ErrorCode::kOk;
    case calculator_core::ResultCode::kDivisionByZero:
      return ErrorCode::kDivisionByZero;
    case calculator_core::ResultCode::kOverflow:
      return ErrorCode::kOverflow;
    case calculator_core::ResultCode::kStackUnderflow:
    case calculator_core::ResultCode::kStackOverflow:
    case calculator_core::ResultCode::kInvalidArgument:
    default:
      return ErrorCode::kStackError;
  }
}

ErrorCode mapStorageResult(storage_sd::ResultCode result) {
  switch (result) {
    case storage_sd::ResultCode::kOk:
      return ErrorCode::kOk;
    case storage_sd::ResultCode::kNotReady:
      return ErrorCode::kSdInitFailed;
    case storage_sd::ResultCode::kNoActiveSession:
    case storage_sd::ResultCode::kPathTooLong:
    case storage_sd::ResultCode::kBufferTooLong:
    default:
      return ErrorCode::kFileError;
  }
}

void appendSessionLog(const char* text, unsigned long now_ms) {
  const storage_sd::ResultCode result = storage_sd::appendLogLine(text, now_ms);
  if (result != storage_sd::ResultCode::kOk) {
    g_status.last_error = mapStorageResult(result);
  }
}

bool commitInput(unsigned long now_ms) {
  if (input_buffer::isEmpty() || input_buffer::isMinusOnly()) {
    input_buffer::clear(g_status);
    return true;
  }

  double value = 0.0;
  if (!input_buffer::parseValue(value)) {
    g_status.last_error = ErrorCode::kStackError;
    return false;
  }

  const calculator_core::ResultCode result = calculator_core::push(value);
  g_status.last_error = mapCalculatorResult(result);
  if (result != calculator_core::ResultCode::kOk) {
    return false;
  }

  appendSessionLog(input_buffer::text(), now_ms);
  input_buffer::clear(g_status);
  return true;
}

void handleBinaryOperation(keymap::AppKey key, unsigned long now_ms) {
  if (!commitInput(now_ms)) {
    return;
  }

  calculator_core::ResultCode result = calculator_core::ResultCode::kOk;
  switch (key) {
    case keymap::AppKey::kAdd:
      result = calculator_core::add();
      break;
    case keymap::AppKey::kSubtract:
      result = calculator_core::subtract();
      break;
    case keymap::AppKey::kMultiply:
      result = calculator_core::multiply();
      break;
    case keymap::AppKey::kDivide:
      result = calculator_core::divide();
      break;
    default:
      return;
  }

  g_status.last_error = mapCalculatorResult(result);
  if (result == calculator_core::ResultCode::kOk) {
    appendSessionLog("op", now_ms);
  }
}

void handleStackOperation(keymap::AppKey key, unsigned long now_ms) {
  calculator_core::ResultCode result = calculator_core::ResultCode::kOk;

  switch (key) {
    case keymap::AppKey::kEnter:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::enter();
      break;
    case keymap::AppKey::kDrop:
    case keymap::AppKey::kClearX:
      if (g_status.input_active) {
        input_buffer::clear(g_status);
        g_status.last_error = ErrorCode::kOk;
        return;
      }
      result = calculator_core::drop();
      break;
    case keymap::AppKey::kDup:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::dup();
      break;
    case keymap::AppKey::kSwap:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::swapXY();
      break;
    case keymap::AppKey::kRollUp:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::rollUp();
      break;
    case keymap::AppKey::kRollDown:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::rollDown();
      break;
    case keymap::AppKey::kLastX:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::recallLastX();
      break;
    default:
      return;
  }

  g_status.last_error = mapCalculatorResult(result);
  if (result == calculator_core::ResultCode::kOk) {
    appendSessionLog("stack", now_ms);
  }
}

void handleNumericKey(keymap::AppKey key) {
  switch (key) {
    case keymap::AppKey::kDigit0: input_buffer::appendChar(g_status, '0'); break;
    case keymap::AppKey::kDigit1: input_buffer::appendChar(g_status, '1'); break;
    case keymap::AppKey::kDigit2: input_buffer::appendChar(g_status, '2'); break;
    case keymap::AppKey::kDigit3: input_buffer::appendChar(g_status, '3'); break;
    case keymap::AppKey::kDigit4: input_buffer::appendChar(g_status, '4'); break;
    case keymap::AppKey::kDigit5: input_buffer::appendChar(g_status, '5'); break;
    case keymap::AppKey::kDigit6: input_buffer::appendChar(g_status, '6'); break;
    case keymap::AppKey::kDigit7: input_buffer::appendChar(g_status, '7'); break;
    case keymap::AppKey::kDigit8: input_buffer::appendChar(g_status, '8'); break;
    case keymap::AppKey::kDigit9: input_buffer::appendChar(g_status, '9'); break;
    case keymap::AppKey::kDecimalPoint:
      if (!input_buffer::hasDecimalPoint()) {
        if (input_buffer::isEmpty() || input_buffer::isMinusOnly()) {
          input_buffer::appendChar(g_status, '0');
        }
        input_buffer::appendChar(g_status, '.');
      }
      break;
    case keymap::AppKey::kToggleSign:
      input_buffer::toggleSign(g_status);
      break;
    case keymap::AppKey::kDelete:
      input_buffer::backspace(g_status);
      break;
    default:
      break;
  }
}

void handleKeyEvent(const keyboard_matrix_10x10::KeyEvent& event, unsigned long now_ms) {
  if (event.type != keyboard_matrix_10x10::KeyEventType::kPressed) {
    return;
  }

  const keymap::AppKey key = keymap::mapKey(event.row, event.col);
  if (graph_controller::handleKey(g_status, key, event.row, event.col, input_buffer::text())) {
    return;
  }

  switch (key) {
    case keymap::AppKey::kDigit0:
    case keymap::AppKey::kDigit1:
    case keymap::AppKey::kDigit2:
    case keymap::AppKey::kDigit3:
    case keymap::AppKey::kDigit4:
    case keymap::AppKey::kDigit5:
    case keymap::AppKey::kDigit6:
    case keymap::AppKey::kDigit7:
    case keymap::AppKey::kDigit8:
    case keymap::AppKey::kDigit9:
    case keymap::AppKey::kDecimalPoint:
    case keymap::AppKey::kToggleSign:
    case keymap::AppKey::kDelete:
      handleNumericKey(key);
      break;
    case keymap::AppKey::kAdd:
    case keymap::AppKey::kSubtract:
    case keymap::AppKey::kMultiply:
    case keymap::AppKey::kDivide:
      handleBinaryOperation(key, now_ms);
      break;
    case keymap::AppKey::kEnter:
    case keymap::AppKey::kDrop:
    case keymap::AppKey::kDup:
    case keymap::AppKey::kSwap:
    case keymap::AppKey::kRollUp:
    case keymap::AppKey::kRollDown:
    case keymap::AppKey::kClearX:
    case keymap::AppKey::kLastX:
      handleStackOperation(key, now_ms);
      break;
    case keymap::AppKey::kEquals:
      commitInput(now_ms);
      break;
    case keymap::AppKey::kUnknown:
    default:
      break;
  }
}

void processKeyboardEvents(unsigned long now_ms) {
  keyboard_matrix_10x10::KeyEvent event;
  while (keyboard_matrix_10x10::popEvent(event)) {
    handleKeyEvent(event, now_ms);
  }
}

void initializeReservedPins() {
  pinMode(pinout::kBuzzer, OUTPUT);
  digitalWrite(pinout::kBuzzer, LOW);

  pinMode(pinout::kStatusLed, OUTPUT);
  digitalWrite(pinout::kStatusLed, LOW);

  pinMode(pinout::kSdDetect, INPUT_PULLUP);
  pinMode(pinout::kMaintenanceDetect, INPUT_PULLUP);
  pinMode(pinout::kDebugInput, INPUT_PULLUP);
  pinMode(pinout::kSpare, INPUT_PULLUP);
}

void initializeKeyboardPins() {
  for (uint8_t row_pin : pinout::kKeyboardRowPins) {
    pinMode(row_pin, OUTPUT);
    digitalWrite(row_pin, HIGH);
  }

  for (uint8_t col_pin : pinout::kKeyboardColPins) {
    pinMode(col_pin, INPUT_PULLUP);
  }

  g_status.keyboard_ready = true;
}

void initializePeripheralStatus() {
  g_status.text_display_ready = display_text_lcd2004::isReady();
  g_status.graphics_display_ready = display_graphics_st7920::isReady();
  g_status.sd_ready = storage_sd::isReady();
  function_editor::sync(g_status);
  g_status.last_error = ErrorCode::kOk;

  if (!g_status.text_display_ready || !g_status.graphics_display_ready || !g_status.sd_ready) {
    g_status.last_error = ErrorCode::kNotImplemented;
  }
}

void initializeModules() {
  calculator_core::setup();
  keyboard_matrix_10x10::setup();
  display_manager::setup();
  storage_sd::setup();
  diagnostics::setup();
}

void initializeStorageSession() {
  const storage_sd::ResultCode result = storage_sd::startSession(1, 0);
  g_status.last_error = mapStorageResult(result);
  if (result == storage_sd::ResultCode::kOk) {
    appendSessionLog("session start", 0);
    g_status.last_error = ErrorCode::kOk;
  }
}

void refreshSystemStatus() {
  const calculator_core::StackState& stack = calculator_core::stackState();
  const storage_sd::StorageState& storage = storage_sd::state();

  g_status.keyboard_ready = keyboard_matrix_10x10::isReady();
  g_status.text_display_ready = display_text_lcd2004::isReady();
  g_status.graphics_display_ready = display_graphics_st7920::isReady();
  g_status.sd_ready = storage_sd::isReady();
  g_status.session_active = storage.session_active;
  g_status.session_id = storage.session_id;
  g_status.record_count = storage.record_count;
  g_status.stack_used = stack.used;

  for (uint8_t index = 0; index < config::kRpnStackDepth; ++index) {
    g_status.stack_values[index] = stack.values[index];
  }

  strncpy(g_status.storage_path, storage.current_path, sizeof(g_status.storage_path) - 1);
  g_status.storage_path[sizeof(g_status.storage_path) - 1] = '\0';
  input_buffer::sync(g_status);
  graph_controller::sync(g_status);
}

void tickModules(unsigned long now_ms) {
  keyboard_matrix_10x10::tick(now_ms);
  processKeyboardEvents(now_ms);
  calculator_core::tick(now_ms);
  storage_sd::tick(now_ms);
  refreshSystemStatus();
  display_manager::tick(now_ms, g_status);
  diagnostics::tick(now_ms, g_status);
}

void updateHeartbeat() {
  static unsigned long last_toggle_ms = 0;
  static bool led_on = false;
  const unsigned long now = millis();

  if (now - last_toggle_ms < config::kHeartbeatIntervalMs) {
    return;
  }

  last_toggle_ms = now;
  led_on = !led_on;
  digitalWrite(pinout::kStatusLed, led_on ? HIGH : LOW);
}

}  // namespace

void setup() {
  graph_controller::setup(g_status);
  input_buffer::setup(g_status);
  initializeReservedPins();
  initializeKeyboardPins();
  initializeModules();
  initializeStorageSession();
  initializePeripheralStatus();
  refreshSystemStatus();
  diagnostics::reportStartupStatus(g_status);
}

void loop() {
  const unsigned long now = millis();
  tickModules(now);
  updateHeartbeat();
}

const SystemStatus& status() {
  return g_status;
}

}  // namespace app
