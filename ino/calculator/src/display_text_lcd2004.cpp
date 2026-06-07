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
  snprintf(line0, sizeof(line0), "MODE:%-5s SD:%s", modeLabel(status.mode), status.sd_ready ? "OK" : "--");
  writeText(0, 0, line0);

  char line1[21] = {};
  snprintf(line1, sizeof(line1), "TXT:%s GFX:%s KEY:%s",
           status.text_display_ready ? "Y" : "N",
           status.graphics_display_ready ? "Y" : "N",
           status.keyboard_ready ? "Y" : "N");
  writeText(1, 0, line1);

  char line2[21] = {};
  snprintf(line2, sizeof(line2), "ERR:%-8s", errorLabel(status.last_error));
  writeText(2, 0, line2);

  char line3[21] = {};
  snprintf(line3, sizeof(line3), "UP %10lu ms", now_ms);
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
