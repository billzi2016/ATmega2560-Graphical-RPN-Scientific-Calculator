/*
 * 文件：display_text_lcd2004.cpp
 * 说明：LCD2004 文本显示模块的真实驱动实现。
 * 设计意图：把页面缓冲内容真正刷到 20x4 字符屏上，同时尽量避免无意义的重复刷新。
 */

#include "../include/display_text_lcd2004.h"

#include "../include/config.h"
#include "../include/pins.h"

#include <LiquidCrystal.h>
#include <stdio.h>
#include <string.h>

namespace display_text_lcd2004 {
namespace {

LiquidCrystal g_lcd(pinout::kLcdRs,
                    pinout::kLcdE,
                    pinout::kLcdD4,
                    pinout::kLcdD5,
                    pinout::kLcdD6,
                    pinout::kLcdD7);

bool g_ready = false;
unsigned long g_last_refresh_ms = 0;
PageBuffer g_page_buffer;
char g_last_flushed_lines[4][21] = {};

void clearLine(char* line) {
  for (uint8_t index = 0; index < 20; ++index) {
    line[index] = ' ';
  }
  line[20] = '\0';
}

void clearBuffer() {
  for (uint8_t row = 0; row < 4; ++row) {
    clearLine(g_page_buffer.lines[row]);
  }
  g_page_buffer.last_render_ms = 0;
}

void clearFlushedCache() {
  for (uint8_t row = 0; row < 4; ++row) {
    clearLine(g_last_flushed_lines[row]);
  }
}

void writeText(uint8_t row, uint8_t col, const char* text) {
  if (row >= 4 || col >= 20 || text == nullptr) {
    return;
  }

  uint8_t write_index = col;
  for (uint8_t text_index = 0; text[text_index] != '\0' && write_index < 20; ++text_index, ++write_index) {
    g_page_buffer.lines[row][write_index] = text[text_index];
  }
}

void formatValue(double value, char* buffer, size_t length) {
  if (buffer == nullptr || length == 0) {
    return;
  }

  dtostrf(value, 1, 4, buffer);

  size_t first_non_space = 0;
  while (buffer[first_non_space] == ' ' && buffer[first_non_space] != '\0') {
    ++first_non_space;
  }

  if (first_non_space > 0) {
    size_t write_index = 0;
    while (buffer[first_non_space] != '\0' && write_index + 1 < length) {
      buffer[write_index++] = buffer[first_non_space++];
    }
    buffer[write_index] = '\0';
  }
}

const char* modeLabel(AppMode mode) {
  switch (mode) {
    case AppMode::kScientific:
      return "SCI";
    case AppMode::kProgrammer:
      return "PROG";
    case AppMode::kHistory:
      return "HIST";
    case AppMode::kGraph:
      return "GRAPH";
    case AppMode::kMaintenance:
      return "MAINT";
    default:
      return "UNK";
  }
}

const char* errorLabel(ErrorCode error) {
  switch (error) {
    case ErrorCode::kOk:
      return "OK";
    case ErrorCode::kSdInitFailed:
      return "SD ERR";
    case ErrorCode::kDisplayInitFailed:
      return "DISP ERR";
    case ErrorCode::kKeyboardInitFailed:
      return "KEY ERR";
    case ErrorCode::kStackError:
      return "STACK";
    case ErrorCode::kDivisionByZero:
      return "DIV0";
    case ErrorCode::kOverflow:
      return "OVER";
    case ErrorCode::kFileError:
      return "FILE";
    case ErrorCode::kParseError:
      return "PARSE";
    case ErrorCode::kDomainError:
      return "DOMAIN";
    case ErrorCode::kRootNotFound:
      return "NOZERO";
    case ErrorCode::kExtremumNotFound:
      return "NOEXT";
    case ErrorCode::kNotImplemented:
      return "TODO";
    default:
      return "ERR";
  }
}

void buildHomePage(const SystemStatus& status, unsigned long now_ms) {
  clearBuffer();

  char line0[21] = {};
  snprintf(line0,
           sizeof(line0),
           "%-5s SD:%s R:%lu",
           modeLabel(status.mode),
           status.sd_ready ? "OK" : "--",
           static_cast<unsigned long>(status.record_count));
  writeText(0, 0, line0);

  char line1[21] = {};
  if (status.mode == AppMode::kGraph) {
    snprintf(line1, sizeof(line1), "F:%s", status.function_expression);
  } else if (status.input_active && status.input_line[0] != '\0') {
    snprintf(line1, sizeof(line1), "IN:%s", status.input_line);
  } else {
    snprintf(line1, sizeof(line1), "ERR:%-8s", errorLabel(status.last_error));
  }
  writeText(1, 0, line1);

  char x_value[16] = {};
  char y_value[16] = {};
  if (status.stack_used > 0) {
    formatValue(status.stack_values[0], x_value, sizeof(x_value));
  } else {
    strncpy(x_value, "-", sizeof(x_value) - 1);
  }
  if (status.stack_used > 1) {
    formatValue(status.stack_values[1], y_value, sizeof(y_value));
  } else {
    strncpy(y_value, "-", sizeof(y_value) - 1);
  }

  char line2[21] = {};
  snprintf(line2, sizeof(line2), "X:%s", x_value);
  writeText(2, 0, line2);

  char line3[21] = {};
  snprintf(line3, sizeof(line3), "Y:%s S:%lu", y_value, static_cast<unsigned long>(status.session_id));
  writeText(3, 0, line3);

  g_page_buffer.last_render_ms = now_ms;
}

void buildGraphWindowPage(const SystemStatus& status, unsigned long now_ms) {
  clearBuffer();

  char step_value[12] = {};
  char x_min[12] = {};
  char x_max[12] = {};
  char y_min[12] = {};
  char y_max[12] = {};

  formatValue(status.graph_window_step, step_value, sizeof(step_value));
  formatValue(status.graph_x_min, x_min, sizeof(x_min));
  formatValue(status.graph_x_max, x_max, sizeof(x_max));
  formatValue(status.graph_y_min, y_min, sizeof(y_min));
  formatValue(status.graph_y_max, y_max, sizeof(y_max));

  char line0[21] = {};
  char line1[21] = {};
  char line2[21] = {};
  char line3[21] = {};

  snprintf(line0,
           sizeof(line0),
           "%cXN:%s d:%s",
           status.graph_window_field == GraphWindowField::kXMin ? '>' : ' ',
           x_min,
           step_value);
  snprintf(line1,
           sizeof(line1),
           "%cXX:%s",
           status.graph_window_field == GraphWindowField::kXMax ? '>' : ' ',
           x_max);
  snprintf(line2,
           sizeof(line2),
           "%cYN:%s",
           status.graph_window_field == GraphWindowField::kYMin ? '>' : ' ',
           y_min);
  snprintf(line3,
           sizeof(line3),
           "%cYX:%s",
           status.graph_window_field == GraphWindowField::kYMax ? '>' : ' ',
           y_max);

  writeText(0, 0, line0);
  writeText(1, 0, line1);
  writeText(2, 0, line2);
  writeText(3, 0, line3);

  g_page_buffer.last_render_ms = now_ms;
}

void buildGraphTracePage(const SystemStatus& status, unsigned long now_ms) {
  clearBuffer();

  char trace_x[12] = {};
  char trace_y[12] = {};
  char trace_step[12] = {};

  formatValue(status.graph_trace_x, trace_x, sizeof(trace_x));
  formatValue(status.graph_trace_y, trace_y, sizeof(trace_y));
  formatValue(status.graph_trace_step, trace_step, sizeof(trace_step));

  char line0[21] = {};
  char line1[21] = {};
  char line2[21] = {};
  char line3[21] = {};

  snprintf(line0, sizeof(line0), "TRACE y=sin(x)");
  snprintf(line1, sizeof(line1), "X:%s", trace_x);
  snprintf(line2, sizeof(line2), "Y:%s", trace_y);
  snprintf(line3, sizeof(line3), "dX:%s HOME->0", trace_step);

  writeText(0, 0, line0);
  writeText(1, 0, line1);
  writeText(2, 0, line2);
  writeText(3, 0, line3);

  g_page_buffer.last_render_ms = now_ms;
}

void buildGraphFunctionEditPage(const SystemStatus& status, unsigned long now_ms) {
  clearBuffer();

  char line0[21] = {};
  char line1[21] = {};
  char line2[21] = {};
  char line3[21] = {};

  snprintf(line0, sizeof(line0), "EDIT y=f(x)");
  snprintf(line1, sizeof(line1), "%s", status.function_expression);
  snprintf(line2, sizeof(line2), "OK save DEL back");
  snprintf(line3, sizeof(line3), "L/R=() A/X=x");

  writeText(0, 0, line0);
  writeText(1, 0, line1);
  writeText(2, 0, line2);
  writeText(3, 0, line3);

  g_page_buffer.last_render_ms = now_ms;
}

void buildGraphValuePage(const SystemStatus& status, unsigned long now_ms) {
  clearBuffer();

  char x_value[12] = {};
  char y_value[12] = {};
  formatValue(status.graph_value_x, x_value, sizeof(x_value));
  formatValue(status.graph_value_y, y_value, sizeof(y_value));

  char line0[21] = {};
  char line1[21] = {};
  char line2[21] = {};
  char line3[21] = {};

  snprintf(line0, sizeof(line0), "VALUE y=f(x)");
  snprintf(line1, sizeof(line1), "X:%s", x_value);
  snprintf(line2, sizeof(line2), "Y:%s", y_value);
  snprintf(line3, sizeof(line3), "OK/BACK return");

  writeText(0, 0, line0);
  writeText(1, 0, line1);
  writeText(2, 0, line2);
  writeText(3, 0, line3);

  g_page_buffer.last_render_ms = now_ms;
}

void buildGraphZeroPage(const SystemStatus& status, unsigned long now_ms) {
  clearBuffer();

  char x_value[12] = {};
  char y_value[12] = {};
  formatValue(status.graph_zero_x, x_value, sizeof(x_value));
  formatValue(status.graph_zero_y, y_value, sizeof(y_value));

  char line0[21] = {};
  char line1[21] = {};
  char line2[21] = {};
  char line3[21] = {};

  snprintf(line0, sizeof(line0), "ZERO in window");
  snprintf(line1, sizeof(line1), "X:%s", x_value);
  snprintf(line2, sizeof(line2), "Y:%s", y_value);
  snprintf(line3, sizeof(line3), "HELP search root");

  writeText(0, 0, line0);
  writeText(1, 0, line1);
  writeText(2, 0, line2);
  writeText(3, 0, line3);

  g_page_buffer.last_render_ms = now_ms;
}

void buildGraphMinPage(const SystemStatus& status, unsigned long now_ms) {
  clearBuffer();

  char x_value[12] = {};
  char y_value[12] = {};
  formatValue(status.graph_min_x, x_value, sizeof(x_value));
  formatValue(status.graph_min_y, y_value, sizeof(y_value));

  char line0[21] = {};
  char line1[21] = {};
  char line2[21] = {};
  char line3[21] = {};

  snprintf(line0, sizeof(line0), "MIN in window");
  snprintf(line1, sizeof(line1), "X:%s", x_value);
  snprintf(line2, sizeof(line2), "Y:%s", y_value);
  snprintf(line3, sizeof(line3), "MENU=min MODE=max");

  writeText(0, 0, line0);
  writeText(1, 0, line1);
  writeText(2, 0, line2);
  writeText(3, 0, line3);

  g_page_buffer.last_render_ms = now_ms;
}

void buildGraphMaxPage(const SystemStatus& status, unsigned long now_ms) {
  clearBuffer();

  char x_value[12] = {};
  char y_value[12] = {};
  formatValue(status.graph_max_x, x_value, sizeof(x_value));
  formatValue(status.graph_max_y, y_value, sizeof(y_value));

  char line0[21] = {};
  char line1[21] = {};
  char line2[21] = {};
  char line3[21] = {};

  snprintf(line0, sizeof(line0), "MAX in window");
  snprintf(line1, sizeof(line1), "X:%s", x_value);
  snprintf(line2, sizeof(line2), "Y:%s", y_value);
  snprintf(line3, sizeof(line3), "MENU=min MODE=max");

  writeText(0, 0, line0);
  writeText(1, 0, line1);
  writeText(2, 0, line2);
  writeText(3, 0, line3);

  g_page_buffer.last_render_ms = now_ms;
}

bool lineChanged(uint8_t row) {
  return strncmp(g_page_buffer.lines[row], g_last_flushed_lines[row], 20) != 0;
}

void flushLine(uint8_t row) {
  g_lcd.setCursor(0, row);
  g_lcd.print(g_page_buffer.lines[row]);

  strncpy(g_last_flushed_lines[row], g_page_buffer.lines[row], 20);
  g_last_flushed_lines[row][20] = '\0';
}

void flushDisplayIfNeeded() {
  for (uint8_t row = 0; row < 4; ++row) {
    if (lineChanged(row)) {
      flushLine(row);
    }
  }
}

}  // namespace

void setup() {
  // 真实初始化 LCD2004。
  // 当前按 20x4 固定规格初始化，后续若更换字符屏型号，再统一调整这里和页面布局。
  g_lcd.begin(20, 4);
  g_lcd.clear();

  clearBuffer();
  clearFlushedCache();

  // 首次上电先给屏幕写一份空白页，确保没有上电残影。
  flushDisplayIfNeeded();

  g_ready = true;
  g_last_refresh_ms = 0;
}

void tick(unsigned long now_ms, const SystemStatus& status) {
  if (!g_ready) {
    return;
  }

  if (now_ms - g_last_refresh_ms < config::kDisplayRefreshIntervalMs) {
    return;
  }

  if (status.screen == AppScreen::kGraphWindow) {
    buildGraphWindowPage(status, now_ms);
  } else if (status.screen == AppScreen::kGraphTrace) {
    buildGraphTracePage(status, now_ms);
  } else if (status.screen == AppScreen::kGraphFunctionEdit) {
    buildGraphFunctionEditPage(status, now_ms);
  } else if (status.screen == AppScreen::kGraphValueView) {
    buildGraphValuePage(status, now_ms);
  } else if (status.screen == AppScreen::kGraphZeroView) {
    buildGraphZeroPage(status, now_ms);
  } else if (status.screen == AppScreen::kGraphMinView) {
    buildGraphMinPage(status, now_ms);
  } else if (status.screen == AppScreen::kGraphMaxView) {
    buildGraphMaxPage(status, now_ms);
  } else {
    buildHomePage(status, now_ms);
  }
  flushDisplayIfNeeded();
  g_last_refresh_ms = now_ms;
}

bool isReady() {
  return g_ready;
}

const PageBuffer& pageBuffer() {
  return g_page_buffer;
}

}  // namespace display_text_lcd2004
