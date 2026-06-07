/*
 * 文件：input_buffer.cpp
 * 说明：实现数值输入缓冲。
 */

#include "../include/input_buffer.h"

#include "../include/config.h"

#include <stdlib.h>
#include <string.h>

namespace input_buffer {
namespace {

char g_buffer[config::kInputBufferSize] = {};

void copyToStatus(SystemStatus& status) {
  strncpy(status.input_line, g_buffer, sizeof(status.input_line) - 1);
  status.input_line[sizeof(status.input_line) - 1] = '\0';
  status.input_active = (g_buffer[0] != '\0');
}

}  // namespace

void setup(SystemStatus& status) {
  g_buffer[0] = '\0';
  copyToStatus(status);
}

void sync(SystemStatus& status) {
  copyToStatus(status);
}

void clear(SystemStatus& status) {
  g_buffer[0] = '\0';
  copyToStatus(status);
}

bool appendChar(SystemStatus& status, char character) {
  const size_t length = strlen(g_buffer);
  if (length + 1 >= sizeof(g_buffer)) {
    status.last_error = ErrorCode::kOverflow;
    return false;
  }

  g_buffer[length] = character;
  g_buffer[length + 1] = '\0';
  copyToStatus(status);
  status.last_error = ErrorCode::kOk;
  return true;
}

bool backspace(SystemStatus& status) {
  const size_t length = strlen(g_buffer);
  if (length == 0) {
    return false;
  }

  g_buffer[length - 1] = '\0';
  copyToStatus(status);
  status.last_error = ErrorCode::kOk;
  return true;
}

bool hasDecimalPoint() {
  return strchr(g_buffer, '.') != nullptr;
}

bool isEmpty() {
  return g_buffer[0] == '\0';
}

bool isMinusOnly() {
  return strcmp(g_buffer, "-") == 0;
}

void toggleSign(SystemStatus& status) {
  if (g_buffer[0] == '\0') {
    strncpy(g_buffer, "-", sizeof(g_buffer) - 1);
    g_buffer[sizeof(g_buffer) - 1] = '\0';
    copyToStatus(status);
    status.last_error = ErrorCode::kOk;
    return;
  }

  if (g_buffer[0] == '-') {
    memmove(g_buffer, g_buffer + 1, strlen(g_buffer));
  } else if (strlen(g_buffer) + 1 < sizeof(g_buffer)) {
    memmove(g_buffer + 1, g_buffer, strlen(g_buffer) + 1);
    g_buffer[0] = '-';
  }

  copyToStatus(status);
  status.last_error = ErrorCode::kOk;
}

bool parseValue(double& out_value) {
  out_value = 0.0;
  if (g_buffer[0] == '\0' || strcmp(g_buffer, "-") == 0) {
    return false;
  }

  char* end_ptr = nullptr;
  const double parsed = strtod(g_buffer, &end_ptr);
  if (end_ptr == g_buffer || (end_ptr != nullptr && *end_ptr != '\0')) {
    return false;
  }

  out_value = parsed;
  return true;
}

const char* text() {
  return g_buffer;
}

}  // namespace input_buffer
