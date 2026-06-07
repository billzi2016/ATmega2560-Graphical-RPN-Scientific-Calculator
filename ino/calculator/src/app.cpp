/*
 * 文件：app.cpp
 * 说明：应用主入口的第一版串联实现。
 * 设计意图：先把键盘输入、RPN 栈、会话日志和状态回填打通，再逐步补真实显示与外设细节。
 */

#include "../include/app.h"

#include "../include/calculator_core.h"
#include "../include/config.h"
#include "../include/diagnostics.h"
#include "../include/display_graphics_st7920.h"
#include "../include/display_manager.h"
#include "../include/display_text_lcd2004.h"
#include "../include/keyboard_matrix_10x10.h"
#include "../include/pins.h"
#include "../include/storage_sd.h"

#include <stdlib.h>
#include <string.h>

namespace app {
namespace {

enum class AppKey : uint8_t {
  kUnknown = 0,
  kDigit0,
  kDigit1,
  kDigit2,
  kDigit3,
  kDigit4,
  kDigit5,
  kDigit6,
  kDigit7,
  kDigit8,
  kDigit9,
  kDecimalPoint,
  kToggleSign,
  kAdd,
  kSubtract,
  kMultiply,
  kDivide,
  kEnter,
  kDrop,
  kDup,
  kSwap,
  kRollUp,
  kRollDown,
  kClearX,
  kLastX,
  kEquals,
  kGraphMode,
  kTextMode,
  kPlotWindow,
  kOk,
  kBack,
  kPanLeft,
  kPanRight,
  kPanUp,
  kPanDown,
  kZoomIn,
  kZoomOut,
  kWindowReset,
};

// 全局系统状态。
// 这一版先维持单一状态对象，确保输入、计算、存储和显示都能读到同一份运行视图。
SystemStatus g_status;

// 当前数字输入缓冲。
// 这一层先把“按键输入中的数字串”独立出来，再由 = / ENTER 提交进 RPN 栈。
char g_input_buffer[config::kInputBufferSize] = {};

void resetGraphEditor() {
  g_status.graph_window_field = GraphWindowField::kXMin;
  g_status.graph_window_step = 1.0;
}

void resetGraphWindow() {
  g_status.graph_x_min = -10.0;
  g_status.graph_x_max = 10.0;
  g_status.graph_y_min = -10.0;
  g_status.graph_y_max = 10.0;
}

void ensureGraphWindowValid() {
  const double kMinimumSpan = 0.001;

  if (g_status.graph_x_max - g_status.graph_x_min < kMinimumSpan) {
    g_status.graph_x_max = g_status.graph_x_min + kMinimumSpan;
  }
  if (g_status.graph_y_max - g_status.graph_y_min < kMinimumSpan) {
    g_status.graph_y_max = g_status.graph_y_min + kMinimumSpan;
  }
}

void zoomGraphWindow(double factor) {
  const double center_x = (g_status.graph_x_min + g_status.graph_x_max) * 0.5;
  const double center_y = (g_status.graph_y_min + g_status.graph_y_max) * 0.5;
  const double half_width = (g_status.graph_x_max - g_status.graph_x_min) * 0.5 * factor;
  const double half_height = (g_status.graph_y_max - g_status.graph_y_min) * 0.5 * factor;

  g_status.graph_x_min = center_x - half_width;
  g_status.graph_x_max = center_x + half_width;
  g_status.graph_y_min = center_y - half_height;
  g_status.graph_y_max = center_y + half_height;
}

void panGraphWindow(double delta_x, double delta_y) {
  g_status.graph_x_min += delta_x;
  g_status.graph_x_max += delta_x;
  g_status.graph_y_min += delta_y;
  g_status.graph_y_max += delta_y;
}

void selectPreviousGraphField() {
  switch (g_status.graph_window_field) {
    case GraphWindowField::kXMin:
      g_status.graph_window_field = GraphWindowField::kYMax;
      break;
    case GraphWindowField::kXMax:
      g_status.graph_window_field = GraphWindowField::kXMin;
      break;
    case GraphWindowField::kYMin:
      g_status.graph_window_field = GraphWindowField::kXMax;
      break;
    case GraphWindowField::kYMax:
      g_status.graph_window_field = GraphWindowField::kYMin;
      break;
  }
}

void selectNextGraphField() {
  switch (g_status.graph_window_field) {
    case GraphWindowField::kXMin:
      g_status.graph_window_field = GraphWindowField::kXMax;
      break;
    case GraphWindowField::kXMax:
      g_status.graph_window_field = GraphWindowField::kYMin;
      break;
    case GraphWindowField::kYMin:
      g_status.graph_window_field = GraphWindowField::kYMax;
      break;
    case GraphWindowField::kYMax:
      g_status.graph_window_field = GraphWindowField::kXMin;
      break;
  }
}

void adjustGraphStep(double scale) {
  g_status.graph_window_step *= scale;
  if (g_status.graph_window_step < 0.001) {
    g_status.graph_window_step = 0.001;
  }
  if (g_status.graph_window_step > 1000.0) {
    g_status.graph_window_step = 1000.0;
  }
}

void adjustSelectedGraphField(double delta) {
  switch (g_status.graph_window_field) {
    case GraphWindowField::kXMin:
      g_status.graph_x_min += delta;
      break;
    case GraphWindowField::kXMax:
      g_status.graph_x_max += delta;
      break;
    case GraphWindowField::kYMin:
      g_status.graph_y_min += delta;
      break;
    case GraphWindowField::kYMax:
      g_status.graph_y_max += delta;
      break;
  }

  ensureGraphWindowValid();
}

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

void syncInputLine() {
  strncpy(g_status.input_line, g_input_buffer, sizeof(g_status.input_line) - 1);
  g_status.input_line[sizeof(g_status.input_line) - 1] = '\0';
  g_status.input_active = (g_input_buffer[0] != '\0');
}

void clearInputBuffer() {
  g_input_buffer[0] = '\0';
  syncInputLine();
}

bool appendInputChar(char character) {
  const size_t length = strlen(g_input_buffer);
  if (length + 1 >= sizeof(g_input_buffer)) {
    g_status.last_error = ErrorCode::kOverflow;
    return false;
  }

  g_input_buffer[length] = character;
  g_input_buffer[length + 1] = '\0';
  syncInputLine();
  g_status.last_error = ErrorCode::kOk;
  return true;
}

bool hasDecimalPoint() {
  return strchr(g_input_buffer, '.') != nullptr;
}

void toggleInputSign() {
  if (g_input_buffer[0] == '\0') {
    strncpy(g_input_buffer, "-", sizeof(g_input_buffer) - 1);
    g_input_buffer[sizeof(g_input_buffer) - 1] = '\0';
    syncInputLine();
    g_status.last_error = ErrorCode::kOk;
    return;
  }

  if (g_input_buffer[0] == '-') {
    memmove(g_input_buffer, g_input_buffer + 1, strlen(g_input_buffer));
  } else if (strlen(g_input_buffer) + 1 < sizeof(g_input_buffer)) {
    memmove(g_input_buffer + 1, g_input_buffer, strlen(g_input_buffer) + 1);
    g_input_buffer[0] = '-';
  }

  syncInputLine();
  g_status.last_error = ErrorCode::kOk;
}

AppKey mapKey(uint8_t row, uint8_t col) {
  if (row == 0 && col == 8) return AppKey::kPanUp;
  if (row == 1 && col == 3) return AppKey::kOk;
  if (row == 1 && col == 5) return AppKey::kBack;
  if (row == 2 && col == 0) return AppKey::kDigit7;
  if (row == 2 && col == 1) return AppKey::kDigit8;
  if (row == 2 && col == 2) return AppKey::kDigit9;
  if (row == 2 && col == 3) return AppKey::kDivide;
  if (row == 3 && col == 0) return AppKey::kDigit4;
  if (row == 3 && col == 1) return AppKey::kDigit5;
  if (row == 3 && col == 2) return AppKey::kDigit6;
  if (row == 3 && col == 3) return AppKey::kMultiply;
  if (row == 4 && col == 0) return AppKey::kDigit1;
  if (row == 4 && col == 1) return AppKey::kDigit2;
  if (row == 4 && col == 2) return AppKey::kDigit3;
  if (row == 4 && col == 3) return AppKey::kSubtract;
  if (row == 5 && col == 0) return AppKey::kDigit0;
  if (row == 5 && col == 1) return AppKey::kDecimalPoint;
  if (row == 5 && col == 2) return AppKey::kToggleSign;
  if (row == 5 && col == 3) return AppKey::kAdd;
  if (row == 5 && col == 9) return AppKey::kEquals;
  if (row == 6 && col == 0) return AppKey::kEnter;
  if (row == 6 && col == 1) return AppKey::kSwap;
  if (row == 6 && col == 2) return AppKey::kDrop;
  if (row == 6 && col == 3) return AppKey::kDup;
  if (row == 6 && col == 4) return AppKey::kRollUp;
  if (row == 6 && col == 5) return AppKey::kRollDown;
  if (row == 6 && col == 6) return AppKey::kClearX;
  if (row == 6 && col == 7) return AppKey::kLastX;
  if (row == 1 && col == 2) return AppKey::kPanLeft;
  if (row == 1 && col == 4) return AppKey::kPanRight;
  if (row == 1 && col == 6) return AppKey::kZoomIn;
  if (row == 1 && col == 7) return AppKey::kZoomOut;
  if (row == 1 && col == 8) return AppKey::kWindowReset;
  if (row == 1 && col == 9) return AppKey::kPanDown;
  if (row == 9 && col == 3) return AppKey::kGraphMode;
  if (row == 9 && col == 4) return AppKey::kTextMode;
  if (row == 9 && col == 6) return AppKey::kPlotWindow;
  return AppKey::kUnknown;
}

void appendSessionLog(const char* text, unsigned long now_ms) {
  const storage_sd::ResultCode result = storage_sd::appendLogLine(text, now_ms);
  if (result != storage_sd::ResultCode::kOk) {
    g_status.last_error = mapStorageResult(result);
  }
}

bool commitInput(unsigned long now_ms) {
  if (g_input_buffer[0] == '\0' || strcmp(g_input_buffer, "-") == 0) {
    clearInputBuffer();
    return true;
  }

  char* end_ptr = nullptr;
  const double value = strtod(g_input_buffer, &end_ptr);
  if (end_ptr == g_input_buffer || (end_ptr != nullptr && *end_ptr != '\0')) {
    g_status.last_error = ErrorCode::kStackError;
    return false;
  }

  const calculator_core::ResultCode result = calculator_core::push(value);
  g_status.last_error = mapCalculatorResult(result);
  if (result != calculator_core::ResultCode::kOk) {
    return false;
  }

  appendSessionLog(g_input_buffer, now_ms);
  clearInputBuffer();
  return true;
}

void handleBinaryOperation(AppKey key, unsigned long now_ms) {
  if (!commitInput(now_ms)) {
    return;
  }

  calculator_core::ResultCode result = calculator_core::ResultCode::kOk;
  switch (key) {
    case AppKey::kAdd:
      result = calculator_core::add();
      break;
    case AppKey::kSubtract:
      result = calculator_core::subtract();
      break;
    case AppKey::kMultiply:
      result = calculator_core::multiply();
      break;
    case AppKey::kDivide:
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

void handleStackOperation(AppKey key, unsigned long now_ms) {
  calculator_core::ResultCode result = calculator_core::ResultCode::kOk;

  switch (key) {
    case AppKey::kEnter:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::enter();
      break;
    case AppKey::kDrop:
    case AppKey::kClearX:
      if (g_status.input_active) {
        clearInputBuffer();
        g_status.last_error = ErrorCode::kOk;
        return;
      }
      result = calculator_core::drop();
      break;
    case AppKey::kDup:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::dup();
      break;
    case AppKey::kSwap:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::swapXY();
      break;
    case AppKey::kRollUp:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::rollUp();
      break;
    case AppKey::kRollDown:
      if (!commitInput(now_ms)) {
        return;
      }
      result = calculator_core::rollDown();
      break;
    case AppKey::kLastX:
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

void handleKeyEvent(const keyboard_matrix_10x10::KeyEvent& event, unsigned long now_ms) {
  if (event.type != keyboard_matrix_10x10::KeyEventType::kPressed) {
    return;
  }

  const AppKey key = mapKey(event.row, event.col);
  if (g_status.mode == AppMode::kGraph && g_status.screen == AppScreen::kGraphWindow) {
    switch (key) {
      case AppKey::kTextMode:
        g_status.mode = AppMode::kScientific;
        g_status.screen = AppScreen::kTextHome;
        g_status.last_error = ErrorCode::kOk;
        return;
      case AppKey::kGraphMode:
      case AppKey::kBack:
      case AppKey::kOk:
        g_status.screen = AppScreen::kGraphHome;
        g_status.last_error = ErrorCode::kOk;
        return;
      case AppKey::kPlotWindow:
        g_status.screen = AppScreen::kGraphWindow;
        g_status.last_error = ErrorCode::kOk;
        return;
      case AppKey::kPanUp:
        selectPreviousGraphField();
        g_status.last_error = ErrorCode::kOk;
        return;
      case AppKey::kPanDown:
        selectNextGraphField();
        g_status.last_error = ErrorCode::kOk;
        return;
      case AppKey::kPanLeft:
        adjustSelectedGraphField(-g_status.graph_window_step);
        g_status.last_error = ErrorCode::kOk;
        return;
      case AppKey::kPanRight:
        adjustSelectedGraphField(g_status.graph_window_step);
        g_status.last_error = ErrorCode::kOk;
        return;
      case AppKey::kZoomIn:
        adjustGraphStep(0.1);
        g_status.last_error = ErrorCode::kOk;
        return;
      case AppKey::kZoomOut:
        adjustGraphStep(10.0);
        g_status.last_error = ErrorCode::kOk;
        return;
      case AppKey::kWindowReset:
        resetGraphWindow();
        resetGraphEditor();
        g_status.last_error = ErrorCode::kOk;
        return;
      default:
        break;
    }
  }

  switch (key) {
    case AppKey::kGraphMode:
      g_status.mode = AppMode::kGraph;
      g_status.screen = AppScreen::kGraphHome;
      g_status.last_error = ErrorCode::kOk;
      break;
    case AppKey::kPlotWindow:
      g_status.mode = AppMode::kGraph;
      g_status.screen = AppScreen::kGraphWindow;
      g_status.last_error = ErrorCode::kOk;
      break;
    case AppKey::kTextMode:
      g_status.mode = AppMode::kScientific;
      g_status.screen = AppScreen::kTextHome;
      g_status.last_error = ErrorCode::kOk;
      break;
    case AppKey::kBack:
      if (g_status.mode == AppMode::kGraph) {
        g_status.screen = AppScreen::kGraphHome;
        g_status.last_error = ErrorCode::kOk;
      }
      break;
    case AppKey::kOk:
      g_status.last_error = ErrorCode::kOk;
      break;
    case AppKey::kPanLeft:
      if (g_status.mode == AppMode::kGraph) {
        panGraphWindow(-(g_status.graph_x_max - g_status.graph_x_min) * 0.1, 0.0);
        g_status.last_error = ErrorCode::kOk;
      }
      break;
    case AppKey::kPanRight:
      if (g_status.mode == AppMode::kGraph) {
        panGraphWindow((g_status.graph_x_max - g_status.graph_x_min) * 0.1, 0.0);
        g_status.last_error = ErrorCode::kOk;
      }
      break;
    case AppKey::kPanUp:
      if (g_status.mode == AppMode::kGraph) {
        panGraphWindow(0.0, (g_status.graph_y_max - g_status.graph_y_min) * 0.1);
        g_status.last_error = ErrorCode::kOk;
      }
      break;
    case AppKey::kPanDown:
      if (g_status.mode == AppMode::kGraph) {
        panGraphWindow(0.0, -(g_status.graph_y_max - g_status.graph_y_min) * 0.1);
        g_status.last_error = ErrorCode::kOk;
      }
      break;
    case AppKey::kZoomIn:
      if (g_status.mode == AppMode::kGraph) {
        zoomGraphWindow(0.8);
        g_status.last_error = ErrorCode::kOk;
      }
      break;
    case AppKey::kZoomOut:
      if (g_status.mode == AppMode::kGraph) {
        zoomGraphWindow(1.25);
        g_status.last_error = ErrorCode::kOk;
      }
      break;
    case AppKey::kWindowReset:
      if (g_status.mode == AppMode::kGraph) {
        resetGraphWindow();
        g_status.last_error = ErrorCode::kOk;
      }
      break;
    case AppKey::kDigit0: appendInputChar('0'); break;
    case AppKey::kDigit1: appendInputChar('1'); break;
    case AppKey::kDigit2: appendInputChar('2'); break;
    case AppKey::kDigit3: appendInputChar('3'); break;
    case AppKey::kDigit4: appendInputChar('4'); break;
    case AppKey::kDigit5: appendInputChar('5'); break;
    case AppKey::kDigit6: appendInputChar('6'); break;
    case AppKey::kDigit7: appendInputChar('7'); break;
    case AppKey::kDigit8: appendInputChar('8'); break;
    case AppKey::kDigit9: appendInputChar('9'); break;
    case AppKey::kDecimalPoint:
      if (!hasDecimalPoint()) {
        if (g_input_buffer[0] == '\0' || strcmp(g_input_buffer, "-") == 0) {
          appendInputChar('0');
        }
        appendInputChar('.');
      }
      break;
    case AppKey::kToggleSign:
      toggleInputSign();
      break;
    case AppKey::kAdd:
    case AppKey::kSubtract:
    case AppKey::kMultiply:
    case AppKey::kDivide:
      handleBinaryOperation(key, now_ms);
      break;
    case AppKey::kEnter:
    case AppKey::kDrop:
    case AppKey::kDup:
    case AppKey::kSwap:
    case AppKey::kRollUp:
    case AppKey::kRollDown:
    case AppKey::kClearX:
    case AppKey::kLastX:
      handleStackOperation(key, now_ms);
      break;
    case AppKey::kEquals:
      commitInput(now_ms);
      break;
    case AppKey::kUnknown:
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

/*
 * 函数：initializeReservedPins
 * 说明：初始化预留和辅助功能引脚。
 * 为什么这样做：
 * 1. 预留引脚虽然暂时未全部投入业务，但上电后仍应进入明确状态，避免悬空或误动作。
 * 2. 蜂鸣器和状态灯先给出安全默认电平，减少上电瞬间异常输出的风险。
 */
void initializeReservedPins() {
  pinMode(pinout::kBuzzer, OUTPUT);
  digitalWrite(pinout::kBuzzer, LOW);

  pinMode(pinout::kStatusLed, OUTPUT);
  digitalWrite(pinout::kStatusLed, LOW);

  // 检测类输入先统一开启内部上拉，后续再根据实际硬件电路调整是否改为外部上拉方案。
  pinMode(pinout::kSdDetect, INPUT_PULLUP);
  pinMode(pinout::kMaintenanceDetect, INPUT_PULLUP);
  pinMode(pinout::kDebugInput, INPUT_PULLUP);
  pinMode(pinout::kSpare, INPUT_PULLUP);
}

/*
 * 函数：initializeKeyboardPins
 * 说明：初始化 10x10 键盘矩阵的行列引脚。
 */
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

/*
 * 函数：initializePeripheralStatus
 * 说明：同步当前阶段可直接得出的外设状态。
 */
void initializePeripheralStatus() {
  g_status.text_display_ready = display_text_lcd2004::isReady();
  g_status.graphics_display_ready = display_graphics_st7920::isReady();
  g_status.sd_ready = storage_sd::isReady();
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
  syncInputLine();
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

/*
 * 函数：updateHeartbeat
 * 说明：周期性翻转状态灯，作为最小运行心跳。
 */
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
  resetGraphWindow();
  resetGraphEditor();
  initializeReservedPins();
  initializeKeyboardPins();
  initializeModules();
  clearInputBuffer();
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
