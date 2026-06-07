/*
 * 文件：display_graphics_st7920.cpp
 * 说明：ST7920 图形显示模块的第一版实现。
 * 设计意图：先把图形页“显示什么”的语义模型建立好，后续再把这些语义映射到 ST7920 并口绘图。
 */

#include "../include/display_graphics_st7920.h"

#include "../include/config.h"

#include <stdio.h>
#include <string.h>

namespace display_graphics_st7920 {
namespace {

bool g_ready = false;
unsigned long g_last_refresh_ms = 0;
GraphicsPage g_page;

void clearString(char* buffer, size_t length) {
  if (buffer == nullptr || length == 0) {
    return;
  }

  for (size_t index = 0; index + 1 < length; ++index) {
    buffer[index] = ' ';
  }
  buffer[length - 1] = '\0';
}

void writeString(char* destination, size_t length, const char* source) {
  if (destination == nullptr || source == nullptr || length == 0) {
    return;
  }

  clearString(destination, length);
  for (size_t index = 0; source[index] != '\0' && index + 1 < length; ++index) {
    destination[index] = source[index];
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

void clearPage() {
  clearString(g_page.title, sizeof(g_page.title));
  clearString(g_page.mode_label, sizeof(g_page.mode_label));
  clearString(g_page.error_label, sizeof(g_page.error_label));
  clearString(g_page.status_line, sizeof(g_page.status_line));
  clearString(g_page.stack_x, sizeof(g_page.stack_x));
  clearString(g_page.stack_y, sizeof(g_page.stack_y));
  g_page.sd_ready = false;
  g_page.keyboard_ready = false;
  g_page.text_ready = false;
  g_page.graphics_ready = false;
  g_page.last_render_ms = 0;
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

void buildGraphPage(const SystemStatus& status, unsigned long now_ms) {
  writeString(g_page.title, sizeof(g_page.title), "RPN GRAPH VIEW");
  writeString(g_page.mode_label, sizeof(g_page.mode_label), modeLabel(status.mode));
  writeString(g_page.error_label, sizeof(g_page.error_label), errorLabel(status.last_error));

  char status_line[17] = {};
  snprintf(status_line, sizeof(status_line), "SD:%c KEY:%c TXT:%c",
           status.sd_ready ? 'Y' : 'N',
           status.keyboard_ready ? 'Y' : 'N',
           status.text_display_ready ? 'Y' : 'N');
  writeString(g_page.status_line, sizeof(g_page.status_line), status_line);

  char stack_x[17] = {};
  char stack_y[17] = {};

  if (status.stack_used > 0) {
    char value_buffer[12] = {};
    formatValue(status.stack_values[0], value_buffer, sizeof(value_buffer));
    snprintf(stack_x, sizeof(stack_x), "X:%s", value_buffer);
  } else {
    snprintf(stack_x, sizeof(stack_x), "X:-");
  }

  if (status.stack_used > 1) {
    char value_buffer[12] = {};
    formatValue(status.stack_values[1], value_buffer, sizeof(value_buffer));
    snprintf(stack_y, sizeof(stack_y), "Y:%s", value_buffer);
  } else if (status.input_active && status.input_line[0] != '\0') {
    snprintf(stack_y, sizeof(stack_y), "IN:%s", status.input_line);
  } else {
    snprintf(stack_y, sizeof(stack_y), "IN:-");
  }

  writeString(g_page.stack_x, sizeof(g_page.stack_x), stack_x);
  writeString(g_page.stack_y, sizeof(g_page.stack_y), stack_y);

  g_page.sd_ready = status.sd_ready;
  g_page.keyboard_ready = status.keyboard_ready;
  g_page.text_ready = status.text_display_ready;
  // 这里表示“图形页面语义层已就绪”，不是底层并口真实初始化结果。
  g_page.graphics_ready = true;
  g_page.last_render_ms = now_ms;
}

}  // namespace

void setup() {
  // 当前阶段先把图形页面语义层初始化完成。
  // 真实并口时序与绘图命令后续再接，但页面结构已经可以独立更新。
  clearPage();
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

  buildGraphPage(status, now_ms);
  g_last_refresh_ms = now_ms;
}

bool isReady() {
  return g_ready;
}

const GraphicsPage& page() {
  return g_page;
}

}  // namespace display_graphics_st7920
