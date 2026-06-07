/*
 * 文件：graph_controller.cpp
 * 说明：实现图形模式控制逻辑。
 */

#include "../include/graph_controller.h"

#include "../include/function_editor.h"
#include "../include/function_parser.h"
#include "../include/input_buffer.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace graph_controller {
namespace {

void ensureGraphWindowValid(SystemStatus& status) {
  const double kMinimumSpan = 0.001;

  if (status.graph_x_max - status.graph_x_min < kMinimumSpan) {
    status.graph_x_max = status.graph_x_min + kMinimumSpan;
  }
  if (status.graph_y_max - status.graph_y_min < kMinimumSpan) {
    status.graph_y_max = status.graph_y_min + kMinimumSpan;
  }
}

void clampTraceToWindow(SystemStatus& status) {
  if (status.graph_trace_x < status.graph_x_min) {
    status.graph_trace_x = status.graph_x_min;
  }
  if (status.graph_trace_x > status.graph_x_max) {
    status.graph_trace_x = status.graph_x_max;
  }

  if (!function_editor::evaluateAt(status.graph_trace_x, status.graph_trace_y, nullptr)) {
    status.graph_trace_y = 0.0;
  }
}

void resetGraphEditor(SystemStatus& status) {
  status.graph_window_field = GraphWindowField::kXMin;
  status.graph_window_step = 1.0;
}

void resetGraphTrace(SystemStatus& status) {
  status.graph_trace_active = false;
  status.graph_trace_x = 0.0;
  status.graph_trace_y = 0.0;
  status.graph_trace_step = 0.5;
  status.graph_value_ready = false;
  status.graph_value_x = 0.0;
  status.graph_value_y = 0.0;
  status.graph_zero_ready = false;
  status.graph_zero_x = 0.0;
  status.graph_zero_y = 0.0;
  status.graph_min_ready = false;
  status.graph_min_x = 0.0;
  status.graph_min_y = 0.0;
  status.graph_max_ready = false;
  status.graph_max_x = 0.0;
  status.graph_max_y = 0.0;
}

void resetGraphWindow(SystemStatus& status) {
  status.graph_x_min = -10.0;
  status.graph_x_max = 10.0;
  status.graph_y_min = -10.0;
  status.graph_y_max = 10.0;
  clampTraceToWindow(status);
}

void zoomGraphWindow(SystemStatus& status, double factor) {
  const double center_x = (status.graph_x_min + status.graph_x_max) * 0.5;
  const double center_y = (status.graph_y_min + status.graph_y_max) * 0.5;
  const double half_width = (status.graph_x_max - status.graph_x_min) * 0.5 * factor;
  const double half_height = (status.graph_y_max - status.graph_y_min) * 0.5 * factor;

  status.graph_x_min = center_x - half_width;
  status.graph_x_max = center_x + half_width;
  status.graph_y_min = center_y - half_height;
  status.graph_y_max = center_y + half_height;
  ensureGraphWindowValid(status);
  clampTraceToWindow(status);
}

void panGraphWindow(SystemStatus& status, double delta_x, double delta_y) {
  status.graph_x_min += delta_x;
  status.graph_x_max += delta_x;
  status.graph_y_min += delta_y;
  status.graph_y_max += delta_y;
  clampTraceToWindow(status);
}

void selectPreviousGraphField(SystemStatus& status) {
  switch (status.graph_window_field) {
    case GraphWindowField::kXMin:
      status.graph_window_field = GraphWindowField::kYMax;
      break;
    case GraphWindowField::kXMax:
      status.graph_window_field = GraphWindowField::kXMin;
      break;
    case GraphWindowField::kYMin:
      status.graph_window_field = GraphWindowField::kXMax;
      break;
    case GraphWindowField::kYMax:
      status.graph_window_field = GraphWindowField::kYMin;
      break;
  }
}

void selectNextGraphField(SystemStatus& status) {
  switch (status.graph_window_field) {
    case GraphWindowField::kXMin:
      status.graph_window_field = GraphWindowField::kXMax;
      break;
    case GraphWindowField::kXMax:
      status.graph_window_field = GraphWindowField::kYMin;
      break;
    case GraphWindowField::kYMin:
      status.graph_window_field = GraphWindowField::kYMax;
      break;
    case GraphWindowField::kYMax:
      status.graph_window_field = GraphWindowField::kXMin;
      break;
  }
}

void adjustGraphStep(SystemStatus& status, double scale) {
  status.graph_window_step *= scale;
  if (status.graph_window_step < 0.001) {
    status.graph_window_step = 0.001;
  }
  if (status.graph_window_step > 1000.0) {
    status.graph_window_step = 1000.0;
  }
}

void adjustSelectedGraphField(SystemStatus& status, double delta) {
  switch (status.graph_window_field) {
    case GraphWindowField::kXMin:
      status.graph_x_min += delta;
      break;
    case GraphWindowField::kXMax:
      status.graph_x_max += delta;
      break;
    case GraphWindowField::kYMin:
      status.graph_y_min += delta;
      break;
    case GraphWindowField::kYMax:
      status.graph_y_max += delta;
      break;
  }

  ensureGraphWindowValid(status);
  clampTraceToWindow(status);
}

void adjustTraceStep(SystemStatus& status, double scale) {
  status.graph_trace_step *= scale;
  if (status.graph_trace_step < 0.001) {
    status.graph_trace_step = 0.001;
  }
  if (status.graph_trace_step > 100.0) {
    status.graph_trace_step = 100.0;
  }
}

void moveTraceCursor(SystemStatus& status, double delta) {
  status.graph_trace_active = true;
  status.graph_trace_x += delta;
  clampTraceToWindow(status);
}

ErrorCode mapFunctionResult(function_parser::ResultCode result) {
  switch (result) {
    case function_parser::ResultCode::kOk:
      return ErrorCode::kOk;
    case function_parser::ResultCode::kDivisionByZero:
      return ErrorCode::kDivisionByZero;
    case function_parser::ResultCode::kDomainError:
      return ErrorCode::kDomainError;
    case function_parser::ResultCode::kNoRootInRange:
      return ErrorCode::kRootNotFound;
    case function_parser::ResultCode::kNoExtremumInRange:
      return ErrorCode::kExtremumNotFound;
    case function_parser::ResultCode::kOverflow:
      return ErrorCode::kOverflow;
    case function_parser::ResultCode::kSyntaxError:
    case function_parser::ResultCode::kUnexpectedEnd:
    case function_parser::ResultCode::kUnknownIdentifier:
    default:
      return ErrorCode::kParseError;
  }
}

bool resolveGraphInputX(SystemStatus& status, const char* input_text, double& out_x) {
  if (input_text != nullptr && input_text[0] != '\0' && strcmp(input_text, "-") != 0) {
    char* end_ptr = nullptr;
    const double parsed = strtod(input_text, &end_ptr);
    if (end_ptr == input_text || (end_ptr != nullptr && *end_ptr != '\0')) {
      status.last_error = ErrorCode::kStackError;
      return false;
    }
    out_x = parsed;
    return true;
  }

  if (status.stack_used > 0) {
    out_x = status.stack_values[0];
    return true;
  }

  out_x = status.graph_trace_x;
  return true;
}

void computeGraphValue(SystemStatus& status, const char* input_text) {
  double x_value = 0.0;
  if (!resolveGraphInputX(status, input_text, x_value)) {
    return;
  }

  double y_value = 0.0;
  if (!function_editor::evaluateAt(x_value, y_value, &status)) {
    return;
  }

  status.graph_value_ready = true;
  status.graph_value_x = x_value;
  status.graph_value_y = y_value;
  status.graph_trace_active = true;
  status.graph_trace_x = x_value;
  status.graph_trace_y = y_value;
  status.screen = AppScreen::kGraphValueView;
  input_buffer::clear(status);
}

void computeGraphZero(SystemStatus& status) {
  double x_value = 0.0;
  double y_value = 0.0;
  const function_parser::ResultCode result = function_parser::findZeroInRange(
      function_editor::expression(),
      status.graph_x_min,
      status.graph_x_max,
      x_value,
      y_value);

  status.last_error = mapFunctionResult(result);
  if (result != function_parser::ResultCode::kOk) {
    return;
  }

  status.graph_zero_ready = true;
  status.graph_zero_x = x_value;
  status.graph_zero_y = y_value;
  status.graph_trace_active = true;
  status.graph_trace_x = x_value;
  status.graph_trace_y = y_value;
  status.screen = AppScreen::kGraphZeroView;
}

void computeGraphMinimum(SystemStatus& status) {
  double x_value = 0.0;
  double y_value = 0.0;
  const function_parser::ResultCode result = function_parser::findMinimumInRange(
      function_editor::expression(),
      status.graph_x_min,
      status.graph_x_max,
      x_value,
      y_value);

  status.last_error = mapFunctionResult(result);
  if (result != function_parser::ResultCode::kOk) {
    return;
  }

  status.graph_min_ready = true;
  status.graph_min_x = x_value;
  status.graph_min_y = y_value;
  status.graph_trace_active = true;
  status.graph_trace_x = x_value;
  status.graph_trace_y = y_value;
  status.screen = AppScreen::kGraphMinView;
}

void computeGraphMaximum(SystemStatus& status) {
  double x_value = 0.0;
  double y_value = 0.0;
  const function_parser::ResultCode result = function_parser::findMaximumInRange(
      function_editor::expression(),
      status.graph_x_min,
      status.graph_x_max,
      x_value,
      y_value);

  status.last_error = mapFunctionResult(result);
  if (result != function_parser::ResultCode::kOk) {
    return;
  }

  status.graph_max_ready = true;
  status.graph_max_x = x_value;
  status.graph_max_y = y_value;
  status.graph_trace_active = true;
  status.graph_trace_x = x_value;
  status.graph_trace_y = y_value;
  status.screen = AppScreen::kGraphMaxView;
}

bool handleFunctionEditPage(SystemStatus& status,
                            keymap::AppKey key,
                            uint8_t row,
                            uint8_t col) {
  switch (key) {
    case keymap::AppKey::kTextMode:
      status.mode = AppMode::kScientific;
      status.screen = AppScreen::kTextHome;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kGraphMode:
    case keymap::AppKey::kBack:
      status.screen = AppScreen::kGraphHome;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kOk:
      if (function_editor::confirm(status)) {
        status.screen = AppScreen::kGraphHome;
        clampTraceToWindow(status);
      }
      return true;
    default:
      break;
  }

  return function_editor::handleEditKey(status, key, row, col);
}

bool handleValueOrZeroPage(SystemStatus& status, keymap::AppKey key) {
  switch (key) {
    case keymap::AppKey::kTextMode:
      status.mode = AppMode::kScientific;
      status.screen = AppScreen::kTextHome;
      status.graph_trace_active = false;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kGraphMode:
    case keymap::AppKey::kBack:
    case keymap::AppKey::kOk:
      status.screen = AppScreen::kGraphHome;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kTraceMode:
      status.screen = AppScreen::kGraphTrace;
      status.graph_trace_active = true;
      clampTraceToWindow(status);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kFunctionEdit:
      status.screen = AppScreen::kGraphFunctionEdit;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kWindowPage:
      status.screen = AppScreen::kGraphWindow;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kMinSearch:
      computeGraphMinimum(status);
      return true;
    case keymap::AppKey::kMaxSearch:
      computeGraphMaximum(status);
      return true;
    default:
      return false;
  }
}

bool handleTracePage(SystemStatus& status, keymap::AppKey key) {
  switch (key) {
    case keymap::AppKey::kTextMode:
      status.mode = AppMode::kScientific;
      status.screen = AppScreen::kTextHome;
      status.graph_trace_active = false;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kGraphMode:
    case keymap::AppKey::kBack:
    case keymap::AppKey::kOk:
      status.screen = AppScreen::kGraphHome;
      status.graph_trace_active = false;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kTraceMode:
      status.screen = AppScreen::kGraphTrace;
      status.graph_trace_active = true;
      clampTraceToWindow(status);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kFunctionEdit:
      status.screen = AppScreen::kGraphFunctionEdit;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kWindowPage:
      status.screen = AppScreen::kGraphWindow;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kPanLeft:
      moveTraceCursor(status, -status.graph_trace_step);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kPanRight:
      moveTraceCursor(status, status.graph_trace_step);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kPanUp:
      moveTraceCursor(status, -status.graph_trace_step * 10.0);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kPanDown:
      moveTraceCursor(status, status.graph_trace_step * 10.0);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kZoomIn:
      adjustTraceStep(status, 0.5);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kZoomOut:
      adjustTraceStep(status, 2.0);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kWindowReset:
      status.graph_trace_active = true;
      status.graph_trace_x = 0.0;
      clampTraceToWindow(status);
      status.last_error = ErrorCode::kOk;
      return true;
    default:
      return false;
  }
}

bool handleWindowPage(SystemStatus& status, keymap::AppKey key) {
  switch (key) {
    case keymap::AppKey::kTextMode:
      status.mode = AppMode::kScientific;
      status.screen = AppScreen::kTextHome;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kGraphMode:
    case keymap::AppKey::kBack:
    case keymap::AppKey::kOk:
      status.screen = AppScreen::kGraphHome;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kFunctionEdit:
      status.screen = AppScreen::kGraphFunctionEdit;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kWindowPage:
      status.screen = AppScreen::kGraphWindow;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kTraceMode:
      status.screen = AppScreen::kGraphTrace;
      status.graph_trace_active = true;
      clampTraceToWindow(status);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kPanUp:
      selectPreviousGraphField(status);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kPanDown:
      selectNextGraphField(status);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kPanLeft:
      adjustSelectedGraphField(status, -status.graph_window_step);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kPanRight:
      adjustSelectedGraphField(status, status.graph_window_step);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kZoomIn:
      adjustGraphStep(status, 0.1);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kZoomOut:
      adjustGraphStep(status, 10.0);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kWindowReset:
      resetGraphWindow(status);
      resetGraphEditor(status);
      status.last_error = ErrorCode::kOk;
      return true;
    default:
      return false;
  }
}

bool handleGraphHome(SystemStatus& status, keymap::AppKey key, const char* input_text) {
  switch (key) {
    case keymap::AppKey::kGraphMode:
      status.mode = AppMode::kGraph;
      status.screen = AppScreen::kGraphHome;
      status.graph_trace_active = false;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kFunctionEdit:
      status.mode = AppMode::kGraph;
      status.screen = AppScreen::kGraphFunctionEdit;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kWindowPage:
      status.mode = AppMode::kGraph;
      status.screen = AppScreen::kGraphWindow;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kTraceMode:
      status.mode = AppMode::kGraph;
      status.screen = AppScreen::kGraphTrace;
      status.graph_trace_active = true;
      clampTraceToWindow(status);
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kTextMode:
      status.mode = AppMode::kScientific;
      status.screen = AppScreen::kTextHome;
      status.graph_trace_active = false;
      status.last_error = ErrorCode::kOk;
      return true;
    case keymap::AppKey::kBack:
      if (status.mode == AppMode::kGraph) {
        status.screen = AppScreen::kGraphHome;
        status.last_error = ErrorCode::kOk;
        return true;
      }
      return false;
    case keymap::AppKey::kOk:
      if (status.mode == AppMode::kGraph) {
        computeGraphValue(status, input_text);
        return true;
      }
      return false;
    case keymap::AppKey::kZeroSearch:
      if (status.mode == AppMode::kGraph) {
        computeGraphZero(status);
        return true;
      }
      return false;
    case keymap::AppKey::kMinSearch:
      if (status.mode == AppMode::kGraph) {
        computeGraphMinimum(status);
        return true;
      }
      return false;
    case keymap::AppKey::kMaxSearch:
      if (status.mode == AppMode::kGraph) {
        computeGraphMaximum(status);
        return true;
      }
      return false;
    case keymap::AppKey::kPanLeft:
      if (status.mode == AppMode::kGraph) {
        panGraphWindow(status, -(status.graph_x_max - status.graph_x_min) * 0.1, 0.0);
        status.last_error = ErrorCode::kOk;
        return true;
      }
      return false;
    case keymap::AppKey::kPanRight:
      if (status.mode == AppMode::kGraph) {
        panGraphWindow(status, (status.graph_x_max - status.graph_x_min) * 0.1, 0.0);
        status.last_error = ErrorCode::kOk;
        return true;
      }
      return false;
    case keymap::AppKey::kPanUp:
      if (status.mode == AppMode::kGraph) {
        panGraphWindow(status, 0.0, (status.graph_y_max - status.graph_y_min) * 0.1);
        status.last_error = ErrorCode::kOk;
        return true;
      }
      return false;
    case keymap::AppKey::kPanDown:
      if (status.mode == AppMode::kGraph) {
        panGraphWindow(status, 0.0, -(status.graph_y_max - status.graph_y_min) * 0.1);
        status.last_error = ErrorCode::kOk;
        return true;
      }
      return false;
    case keymap::AppKey::kZoomIn:
      if (status.mode == AppMode::kGraph) {
        zoomGraphWindow(status, 0.8);
        status.last_error = ErrorCode::kOk;
        return true;
      }
      return false;
    case keymap::AppKey::kZoomOut:
      if (status.mode == AppMode::kGraph) {
        zoomGraphWindow(status, 1.25);
        status.last_error = ErrorCode::kOk;
        return true;
      }
      return false;
    case keymap::AppKey::kWindowReset:
      if (status.mode == AppMode::kGraph) {
        resetGraphWindow(status);
        status.last_error = ErrorCode::kOk;
        return true;
      }
      return false;
    default:
      return false;
  }
}

}  // namespace

void setup(SystemStatus& status) {
  function_editor::setup(status);
  resetGraphEditor(status);
  resetGraphTrace(status);
  resetGraphWindow(status);
}

void sync(SystemStatus& status) {
  function_editor::sync(status);
}

bool handleKey(SystemStatus& status,
               keymap::AppKey key,
               uint8_t row,
               uint8_t col,
               const char* input_text) {
  if (status.mode != AppMode::kGraph &&
      key != keymap::AppKey::kGraphMode &&
      key != keymap::AppKey::kFunctionEdit &&
      key != keymap::AppKey::kWindowPage &&
      key != keymap::AppKey::kTraceMode) {
    return false;
  }

  switch (status.screen) {
    case AppScreen::kGraphFunctionEdit:
      handleFunctionEditPage(status, key, row, col);
      return true;
    case AppScreen::kGraphValueView:
    case AppScreen::kGraphZeroView:
    case AppScreen::kGraphMinView:
    case AppScreen::kGraphMaxView:
      handleValueOrZeroPage(status, key);
      return true;
    case AppScreen::kGraphTrace:
      handleTracePage(status, key);
      return true;
    case AppScreen::kGraphWindow:
      handleWindowPage(status, key);
      return true;
    case AppScreen::kGraphHome:
    default:
      return handleGraphHome(status, key, input_text);
  }
}

}  // namespace graph_controller
