/*
 * 文件：display_text_lcd2004.cpp
 * 说明：LCD2004 文本显示模块的第一版实现。
 * 设计意图：先把“页面上显示什么”这层逻辑做稳定，后续再接真实 LCD 驱动把缓冲刷到屏上。
 */

#include "../include/display_text_lcd2004.h"

#include "../include/config.h"

#include <stdio.h>
#include <string.h>

namespace display_text_lcd2004 {
namespace {

bool g_ready = false;
unsigned long g_last_refresh_ms = 0;
PageBuffer g_page_buffer;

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
  if (status.input_active && status.input_line[0] != '\0') {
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

}  // namespace

void setup() {
  // 这里先把“文本页面生成”链路初始化完成。
  // 真实 LCD 驱动后续再接，但页面层已经可以独立工作。
  clearBuffer();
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

  buildHomePage(status, now_ms);
  g_last_refresh_ms = now_ms;
}

bool isReady() {
  return g_ready;
}

const PageBuffer& pageBuffer() {
  return g_page_buffer;
}

}  // namespace display_text_lcd2004
