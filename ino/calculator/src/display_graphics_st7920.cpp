/*
 * 文件：display_graphics_st7920.cpp
 * 说明：ST7920 图形显示模块的真实并口驱动实现。
 * 设计意图：直接通过 8-bit 并口驱动 12864 图形屏，把页面语义数据真正渲染到 GDRAM。
 */

#include "../include/display_graphics_st7920.h"

#include "../include/config.h"
#include "../include/function_parser.h"
#include "../include/pins.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace display_graphics_st7920 {
namespace {

constexpr uint8_t kDisplayWidth = 128;
constexpr uint8_t kDisplayHeight = 64;
constexpr uint8_t kRowBytes = 16;

bool g_ready = false;
unsigned long g_last_refresh_ms = 0;
GraphicsPage g_page;
uint8_t g_framebuffer[kDisplayHeight][kRowBytes] = {};

constexpr uint8_t kDataPins[8] = {
    pinout::kGlcdD0, pinout::kGlcdD1, pinout::kGlcdD2, pinout::kGlcdD3,
    pinout::kGlcdD4, pinout::kGlcdD5, pinout::kGlcdD6, pinout::kGlcdD7};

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

void clearPage() {
  clearString(g_page.title, sizeof(g_page.title));
  clearString(g_page.mode_label, sizeof(g_page.mode_label));
  clearString(g_page.error_label, sizeof(g_page.error_label));
  clearString(g_page.status_line, sizeof(g_page.status_line));
  clearString(g_page.stack_x, sizeof(g_page.stack_x));
  clearString(g_page.stack_y, sizeof(g_page.stack_y));
  clearString(g_page.window_x, sizeof(g_page.window_x));
  clearString(g_page.window_y, sizeof(g_page.window_y));
  clearString(g_page.function_expression, sizeof(g_page.function_expression));
  clearString(g_page.function_label, sizeof(g_page.function_label));
  clearString(g_page.trace_value, sizeof(g_page.trace_value));
  g_page.x_min = -10.0;
  g_page.x_max = 10.0;
  g_page.y_min = -10.0;
  g_page.y_max = 10.0;
  g_page.trace_x = 0.0;
  g_page.trace_y = 0.0;
  g_page.trace_active = false;
  g_page.sd_ready = false;
  g_page.keyboard_ready = false;
  g_page.text_ready = false;
  g_page.graphics_ready = false;
  g_page.last_render_ms = 0;
}

void setDataBus(uint8_t value) {
  for (uint8_t bit = 0; bit < 8; ++bit) {
    digitalWrite(kDataPins[bit], (value & (1U << bit)) ? HIGH : LOW);
  }
}

void pulseEnable() {
  digitalWrite(pinout::kGlcdE, HIGH);
  delayMicroseconds(1);
  digitalWrite(pinout::kGlcdE, LOW);
}

void writeBus(uint8_t value, bool is_data) {
  digitalWrite(pinout::kGlcdRs, is_data ? HIGH : LOW);
  digitalWrite(pinout::kGlcdRw, LOW);
  setDataBus(value);
  pulseEnable();
  delayMicroseconds(80);
}

void writeCommand(uint8_t command) {
  writeBus(command, false);
}

void writeData(uint8_t data) {
  writeBus(data, true);
}

void clearFramebuffer() {
  for (uint8_t row = 0; row < kDisplayHeight; ++row) {
    for (uint8_t byte_index = 0; byte_index < kRowBytes; ++byte_index) {
      g_framebuffer[row][byte_index] = 0x00;
    }
  }
}

void drawPixel(uint8_t x, uint8_t y, bool on = true) {
  if (x >= kDisplayWidth || y >= kDisplayHeight) {
    return;
  }

  const uint8_t byte_index = static_cast<uint8_t>(x / 8);
  const uint8_t bit_mask = static_cast<uint8_t>(0x80 >> (x % 8));

  if (on) {
    g_framebuffer[y][byte_index] |= bit_mask;
  } else {
    g_framebuffer[y][byte_index] &= static_cast<uint8_t>(~bit_mask);
  }
}

void drawHorizontalLine(uint8_t x, uint8_t y, uint8_t length) {
  for (uint8_t offset = 0; offset < length; ++offset) {
    drawPixel(static_cast<uint8_t>(x + offset), y, true);
  }
}

void drawVerticalLine(uint8_t x, uint8_t y, uint8_t height) {
  for (uint8_t offset = 0; offset < height; ++offset) {
    drawPixel(x, static_cast<uint8_t>(y + offset), true);
  }
}

void drawRect(uint8_t x, uint8_t y, uint8_t width, uint8_t height) {
  if (width == 0 || height == 0) {
    return;
  }

  drawHorizontalLine(x, y, width);
  drawHorizontalLine(x, static_cast<uint8_t>(y + height - 1), width);
  drawVerticalLine(x, y, height);
  drawVerticalLine(static_cast<uint8_t>(x + width - 1), y, height);
}

void drawCrosshair(uint8_t x, uint8_t y) {
  for (int8_t offset = -2; offset <= 2; ++offset) {
    const int16_t pixel_x = static_cast<int16_t>(x) + offset;
    const int16_t pixel_y = static_cast<int16_t>(y) + offset;
    if (pixel_x >= 0 && pixel_x < kDisplayWidth) {
      drawPixel(static_cast<uint8_t>(pixel_x), y, true);
    }
    if (pixel_y >= 0 && pixel_y < kDisplayHeight) {
      drawPixel(x, static_cast<uint8_t>(pixel_y), true);
    }
  }
}

bool glyphForChar(char character, uint8_t glyph[5]) {
  switch (character) {
    case 'A': { const uint8_t data[5] = {0x7E, 0x11, 0x11, 0x11, 0x7E}; memcpy(glyph, data, 5); return true; }
    case 'B': { const uint8_t data[5] = {0x7F, 0x49, 0x49, 0x49, 0x36}; memcpy(glyph, data, 5); return true; }
    case 'C': { const uint8_t data[5] = {0x3E, 0x41, 0x41, 0x41, 0x22}; memcpy(glyph, data, 5); return true; }
    case 'D': { const uint8_t data[5] = {0x7F, 0x41, 0x41, 0x22, 0x1C}; memcpy(glyph, data, 5); return true; }
    case 'E': { const uint8_t data[5] = {0x7F, 0x49, 0x49, 0x49, 0x41}; memcpy(glyph, data, 5); return true; }
    case 'F': { const uint8_t data[5] = {0x7F, 0x09, 0x09, 0x09, 0x01}; memcpy(glyph, data, 5); return true; }
    case 'G': { const uint8_t data[5] = {0x3E, 0x41, 0x49, 0x49, 0x7A}; memcpy(glyph, data, 5); return true; }
    case 'H': { const uint8_t data[5] = {0x7F, 0x08, 0x08, 0x08, 0x7F}; memcpy(glyph, data, 5); return true; }
    case 'I': { const uint8_t data[5] = {0x00, 0x41, 0x7F, 0x41, 0x00}; memcpy(glyph, data, 5); return true; }
    case 'J': { const uint8_t data[5] = {0x20, 0x40, 0x41, 0x3F, 0x01}; memcpy(glyph, data, 5); return true; }
    case 'K': { const uint8_t data[5] = {0x7F, 0x08, 0x14, 0x22, 0x41}; memcpy(glyph, data, 5); return true; }
    case 'L': { const uint8_t data[5] = {0x7F, 0x40, 0x40, 0x40, 0x40}; memcpy(glyph, data, 5); return true; }
    case 'M': { const uint8_t data[5] = {0x7F, 0x02, 0x0C, 0x02, 0x7F}; memcpy(glyph, data, 5); return true; }
    case 'N': { const uint8_t data[5] = {0x7F, 0x04, 0x08, 0x10, 0x7F}; memcpy(glyph, data, 5); return true; }
    case 'O': { const uint8_t data[5] = {0x3E, 0x41, 0x41, 0x41, 0x3E}; memcpy(glyph, data, 5); return true; }
    case 'P': { const uint8_t data[5] = {0x7F, 0x09, 0x09, 0x09, 0x06}; memcpy(glyph, data, 5); return true; }
    case 'Q': { const uint8_t data[5] = {0x3E, 0x41, 0x51, 0x21, 0x5E}; memcpy(glyph, data, 5); return true; }
    case 'R': { const uint8_t data[5] = {0x7F, 0x09, 0x19, 0x29, 0x46}; memcpy(glyph, data, 5); return true; }
    case 'S': { const uint8_t data[5] = {0x46, 0x49, 0x49, 0x49, 0x31}; memcpy(glyph, data, 5); return true; }
    case 'T': { const uint8_t data[5] = {0x01, 0x01, 0x7F, 0x01, 0x01}; memcpy(glyph, data, 5); return true; }
    case 'U': { const uint8_t data[5] = {0x3F, 0x40, 0x40, 0x40, 0x3F}; memcpy(glyph, data, 5); return true; }
    case 'V': { const uint8_t data[5] = {0x1F, 0x20, 0x40, 0x20, 0x1F}; memcpy(glyph, data, 5); return true; }
    case 'W': { const uint8_t data[5] = {0x7F, 0x20, 0x18, 0x20, 0x7F}; memcpy(glyph, data, 5); return true; }
    case 'X': { const uint8_t data[5] = {0x63, 0x14, 0x08, 0x14, 0x63}; memcpy(glyph, data, 5); return true; }
    case 'Y': { const uint8_t data[5] = {0x03, 0x04, 0x78, 0x04, 0x03}; memcpy(glyph, data, 5); return true; }
    case 'Z': { const uint8_t data[5] = {0x61, 0x51, 0x49, 0x45, 0x43}; memcpy(glyph, data, 5); return true; }
    case '0': { const uint8_t data[5] = {0x3E, 0x45, 0x49, 0x51, 0x3E}; memcpy(glyph, data, 5); return true; }
    case '1': { const uint8_t data[5] = {0x00, 0x21, 0x7F, 0x01, 0x00}; memcpy(glyph, data, 5); return true; }
    case '2': { const uint8_t data[5] = {0x21, 0x43, 0x45, 0x49, 0x31}; memcpy(glyph, data, 5); return true; }
    case '3': { const uint8_t data[5] = {0x42, 0x41, 0x51, 0x69, 0x46}; memcpy(glyph, data, 5); return true; }
    case '4': { const uint8_t data[5] = {0x0C, 0x14, 0x24, 0x7F, 0x04}; memcpy(glyph, data, 5); return true; }
    case '5': { const uint8_t data[5] = {0x72, 0x51, 0x51, 0x51, 0x4E}; memcpy(glyph, data, 5); return true; }
    case '6': { const uint8_t data[5] = {0x1E, 0x29, 0x49, 0x49, 0x06}; memcpy(glyph, data, 5); return true; }
    case '7': { const uint8_t data[5] = {0x40, 0x47, 0x48, 0x50, 0x60}; memcpy(glyph, data, 5); return true; }
    case '8': { const uint8_t data[5] = {0x36, 0x49, 0x49, 0x49, 0x36}; memcpy(glyph, data, 5); return true; }
    case '9': { const uint8_t data[5] = {0x30, 0x49, 0x49, 0x4A, 0x3C}; memcpy(glyph, data, 5); return true; }
    case '-': { const uint8_t data[5] = {0x08, 0x08, 0x08, 0x08, 0x08}; memcpy(glyph, data, 5); return true; }
    case ':': { const uint8_t data[5] = {0x00, 0x36, 0x36, 0x00, 0x00}; memcpy(glyph, data, 5); return true; }
    case '.': { const uint8_t data[5] = {0x00, 0x40, 0x60, 0x00, 0x00}; memcpy(glyph, data, 5); return true; }
    case '/': { const uint8_t data[5] = {0x20, 0x10, 0x08, 0x04, 0x02}; memcpy(glyph, data, 5); return true; }
    case ' ': { const uint8_t data[5] = {0x00, 0x00, 0x00, 0x00, 0x00}; memcpy(glyph, data, 5); return true; }
    default:
      return false;
  }
}

void drawChar(uint8_t x, uint8_t y, char character) {
  uint8_t glyph[5] = {};
  if (!glyphForChar(character, glyph)) {
    character = '?';
    if (!glyphForChar(' ', glyph)) {
      return;
    }
  }

  for (uint8_t column = 0; column < 5; ++column) {
    for (uint8_t row = 0; row < 7; ++row) {
      const bool on = (glyph[column] & (1U << row)) != 0;
      if (on) {
        drawPixel(static_cast<uint8_t>(x + column), static_cast<uint8_t>(y + row), true);
      }
    }
  }
}

void drawText(uint8_t x, uint8_t y, const char* text) {
  if (text == nullptr) {
    return;
  }

  uint8_t cursor_x = x;
  for (uint8_t index = 0; text[index] != '\0'; ++index) {
    if (cursor_x + 5 >= kDisplayWidth) {
      return;
    }
    drawChar(cursor_x, y, text[index]);
    cursor_x = static_cast<uint8_t>(cursor_x + 6);
  }
}

bool mapGraphPoint(double x_value,
                   double y_value,
                   double x_min,
                   double x_max,
                   double y_min,
                   double y_max,
                   uint8_t origin_x,
                   uint8_t origin_y,
                   uint8_t width,
                   uint8_t height,
                   uint8_t& out_x,
                   uint8_t& out_y) {
  const double x_range = x_max - x_min;
  const double y_range = y_max - y_min;
  if (x_range <= 0.0 || y_range <= 0.0) {
    return false;
  }

  if (x_value < x_min || x_value > x_max || y_value < y_min || y_value > y_max) {
    return false;
  }

  const double normalized_x = (x_value - x_min) / x_range;
  const double normalized_y = (y_value - y_min) / y_range;

  out_x = static_cast<uint8_t>(origin_x + normalized_x * (width - 1));
  out_y = static_cast<uint8_t>(origin_y + (height - 1) - normalized_y * (height - 1));
  return true;
}

void drawFunctionPlot(double x_min,
                      double x_max,
                      double y_min,
                      double y_max,
                      const char* expression,
                      bool trace_active,
                      double trace_x,
                      double trace_y,
                      uint8_t origin_x,
                      uint8_t origin_y,
                      uint8_t width,
                      uint8_t height) {
  // 先画坐标轴。
  uint8_t axis_x0 = 0;
  uint8_t axis_y0 = 0;
  uint8_t mapped_x = 0;
  uint8_t mapped_y = 0;

  if (mapGraphPoint(x_min, 0.0, x_min, x_max, y_min, y_max, origin_x, origin_y, width, height, mapped_x, axis_y0)) {
    drawHorizontalLine(origin_x, axis_y0, width);
  }
  if (mapGraphPoint(0.0, y_min, x_min, x_max, y_min, y_max, origin_x, origin_y, width, height, axis_x0, mapped_y)) {
    drawVerticalLine(axis_x0, origin_y, height);
  }

  // 当前按用户函数表达式逐列采样绘图。
  bool has_previous = false;
  uint8_t previous_x = 0;
  uint8_t previous_y = 0;

  for (uint8_t pixel_x = 0; pixel_x < width; ++pixel_x) {
    const double math_x = x_min + (x_max - x_min) * pixel_x / static_cast<double>(width - 1);
    double math_y = 0.0;
    if (function_parser::evaluate(expression, math_x, math_y) != function_parser::ResultCode::kOk) {
      has_previous = false;
      continue;
    }

    uint8_t screen_x = 0;
    uint8_t screen_y = 0;
    if (!mapGraphPoint(math_x, math_y, x_min, x_max, y_min, y_max, origin_x, origin_y, width, height, screen_x, screen_y)) {
      has_previous = false;
      continue;
    }

    drawPixel(screen_x, screen_y, true);
    if (has_previous) {
      // 简单连线，优先保证曲线连续性。
      const int16_t dx = static_cast<int16_t>(screen_x) - static_cast<int16_t>(previous_x);
      const int16_t dy = static_cast<int16_t>(screen_y) - static_cast<int16_t>(previous_y);
      const int16_t steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
      for (int16_t step = 1; step < steps; ++step) {
        const uint8_t px = static_cast<uint8_t>(previous_x + dx * step / steps);
        const uint8_t py = static_cast<uint8_t>(previous_y + dy * step / steps);
        drawPixel(px, py, true);
      }
    }

    has_previous = true;
    previous_x = screen_x;
    previous_y = screen_y;
  }

  if (trace_active) {
    uint8_t trace_screen_x = 0;
    uint8_t trace_screen_y = 0;
    if (mapGraphPoint(trace_x,
                      trace_y,
                      x_min,
                      x_max,
                      y_min,
                      y_max,
                      origin_x,
                      origin_y,
                      width,
                      height,
                      trace_screen_x,
                      trace_screen_y)) {
      drawVerticalLine(trace_screen_x, origin_y, height);
      drawHorizontalLine(origin_x, trace_screen_y, width);
      drawCrosshair(trace_screen_x, trace_screen_y);
    }
  }
}

void flushFramebuffer() {
  // 进入扩展指令集并开启图形模式。
  writeCommand(0x34);
  writeCommand(0x36);

  // ST7920 的 GDRAM 以 32 行为一个块，上下半屏共用垂直地址。
  for (uint8_t row = 0; row < 32; ++row) {
    writeCommand(static_cast<uint8_t>(0x80 | row));
    writeCommand(0x80);
    for (uint8_t byte_index = 0; byte_index < kRowBytes; ++byte_index) {
      writeData(g_framebuffer[row][byte_index]);
    }

    writeCommand(static_cast<uint8_t>(0x80 | row));
    writeCommand(0x88);
    for (uint8_t byte_index = 0; byte_index < kRowBytes; ++byte_index) {
      writeData(g_framebuffer[row + 32][byte_index]);
    }
  }
}

void renderPageToFramebuffer() {
  clearFramebuffer();

  drawRect(0, 0, 128, 64);
  drawRect(2, 2, 124, 12);
  drawRect(2, 16, 76, 46);
  drawRect(80, 16, 46, 46);

  drawText(6, 4, g_page.title);
  drawText(6, 20, g_page.mode_label);
  drawText(6, 30, g_page.error_label);
  drawText(6, 40, g_page.status_line);
  drawText(6, 50, g_page.stack_x);
  drawText(6, 58, g_page.stack_y);
  drawText(82, 4, g_page.window_x);
  drawText(82, 12, g_page.window_y);
  drawText(82, 18, g_page.function_label);
  drawText(82, 56, g_page.trace_value);

  // 右侧图窗：坐标系 + 当前函数曲线。
  drawRect(84, 20, 38, 34);
  drawFunctionPlot(g_page.x_min,
                   g_page.x_max,
                   g_page.y_min,
                   g_page.y_max,
                   g_page.function_expression,
                   g_page.trace_active,
                   g_page.trace_x,
                   g_page.trace_y,
                   85,
                   21,
                   36,
                   32);
}

void configurePins() {
  pinMode(pinout::kGlcdRs, OUTPUT);
  pinMode(pinout::kGlcdRw, OUTPUT);
  pinMode(pinout::kGlcdE, OUTPUT);
  pinMode(pinout::kGlcdRst, OUTPUT);

  digitalWrite(pinout::kGlcdRs, LOW);
  digitalWrite(pinout::kGlcdRw, LOW);
  digitalWrite(pinout::kGlcdE, LOW);

  for (uint8_t index = 0; index < 8; ++index) {
    pinMode(kDataPins[index], OUTPUT);
    digitalWrite(kDataPins[index], LOW);
  }
}

void hardwareReset() {
  digitalWrite(pinout::kGlcdRst, LOW);
  delay(2);
  digitalWrite(pinout::kGlcdRst, HIGH);
  delay(20);
}

void initializeController() {
  // 按 ST7920 上电时序进入基本指令集。
  writeCommand(0x30);
  delayMicroseconds(110);
  writeCommand(0x30);
  delayMicroseconds(110);
  writeCommand(0x0C);  // Display ON
  writeCommand(0x01);  // Clear
  delayMicroseconds(1600);
  writeCommand(0x06);  // Entry mode
  writeCommand(0x34);  // Extended instruction set
  writeCommand(0x36);  // Graphics ON
}

void buildGraphPage(const SystemStatus& status, unsigned long now_ms) {
  if (status.screen == AppScreen::kGraphTrace) {
    writeString(g_page.title, sizeof(g_page.title), "RPN TRACE VIEW");
  } else if (status.screen == AppScreen::kGraphFunctionEdit) {
    writeString(g_page.title, sizeof(g_page.title), "RPN FUNC EDIT");
  } else if (status.screen == AppScreen::kGraphValueView) {
    writeString(g_page.title, sizeof(g_page.title), "RPN VALUE VIEW");
  } else if (status.screen == AppScreen::kGraphZeroView) {
    writeString(g_page.title, sizeof(g_page.title), "RPN ZERO VIEW");
  } else if (status.screen == AppScreen::kGraphMinView) {
    writeString(g_page.title, sizeof(g_page.title), "RPN MIN VIEW");
  } else if (status.screen == AppScreen::kGraphMaxView) {
    writeString(g_page.title, sizeof(g_page.title), "RPN MAX VIEW");
  } else {
    writeString(g_page.title, sizeof(g_page.title), "RPN GRAPH VIEW");
  }
  writeString(g_page.mode_label, sizeof(g_page.mode_label), modeLabel(status.mode));
  writeString(g_page.error_label, sizeof(g_page.error_label), errorLabel(status.last_error));

  char status_line[17] = {};
  snprintf(status_line, sizeof(status_line), "SD:%c KEY:%c TR:%c",
           status.sd_ready ? 'Y' : 'N',
           status.keyboard_ready ? 'Y' : 'N',
           status.graph_trace_active ? 'Y' : 'N');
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

  char window_x[17] = {};
  char window_y[17] = {};
  char function_label[17] = {};
  char trace_value[17] = {};
  snprintf(window_x, sizeof(window_x), "X%.1f..%.1f", status.graph_x_min, status.graph_x_max);
  snprintf(window_y, sizeof(window_y), "Y%.1f..%.1f", status.graph_y_min, status.graph_y_max);
  snprintf(function_label, sizeof(function_label), "F:%s", status.function_expression);
  snprintf(trace_value, sizeof(trace_value), "T%.2f %.2f", status.graph_trace_x, status.graph_trace_y);
  writeString(g_page.window_x, sizeof(g_page.window_x), window_x);
  writeString(g_page.window_y, sizeof(g_page.window_y), window_y);
  writeString(g_page.function_expression, sizeof(g_page.function_expression), status.function_expression);
  writeString(g_page.function_label, sizeof(g_page.function_label), function_label);
  writeString(g_page.trace_value, sizeof(g_page.trace_value), trace_value);
  g_page.x_min = status.graph_x_min;
  g_page.x_max = status.graph_x_max;
  g_page.y_min = status.graph_y_min;
  g_page.y_max = status.graph_y_max;
  g_page.trace_x = status.graph_trace_x;
  g_page.trace_y = status.graph_trace_y;
  g_page.trace_active = status.graph_trace_active;

  g_page.sd_ready = status.sd_ready;
  g_page.keyboard_ready = status.keyboard_ready;
  g_page.text_ready = status.text_display_ready;
  g_page.graphics_ready = true;
  g_page.last_render_ms = now_ms;
}

}  // namespace

void setup() {
  clearPage();
  clearFramebuffer();
  configurePins();
  hardwareReset();
  initializeController();
  flushFramebuffer();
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
  renderPageToFramebuffer();
  flushFramebuffer();
  g_last_refresh_ms = now_ms;
}

bool isReady() {
  return g_ready;
}

const GraphicsPage& page() {
  return g_page;
}

}  // namespace display_graphics_st7920
