/*
 * 文件：function_editor.cpp
 * 说明：实现图形函数表达式编辑与求值。
 */

#include "../include/function_editor.h"

#include "../include/config.h"
#include "../include/function_parser.h"

#include <string.h>

namespace function_editor {
namespace {

char g_expression[config::kFunctionBufferSize] = "sin(x)";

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
    case function_parser::ResultCode::kOverflow:
      return ErrorCode::kOverflow;
    case function_parser::ResultCode::kSyntaxError:
    case function_parser::ResultCode::kUnexpectedEnd:
    case function_parser::ResultCode::kUnknownIdentifier:
    default:
      return ErrorCode::kParseError;
  }
}

bool isSyntaxAcceptable(function_parser::ResultCode result) {
  return result == function_parser::ResultCode::kOk ||
         result == function_parser::ResultCode::kDivisionByZero ||
         result == function_parser::ResultCode::kDomainError;
}

void copyToStatus(SystemStatus& status) {
  strncpy(status.function_expression, g_expression, sizeof(status.function_expression) - 1);
  status.function_expression[sizeof(status.function_expression) - 1] = '\0';

  double probe_value = 0.0;
  const function_parser::ResultCode result = function_parser::evaluate(g_expression, 0.5, probe_value);
  status.function_valid = isSyntaxAcceptable(result);
}

}  // namespace

void setup(SystemStatus& status) {
  strncpy(g_expression, "sin(x)", sizeof(g_expression) - 1);
  g_expression[sizeof(g_expression) - 1] = '\0';
  copyToStatus(status);
}

void sync(SystemStatus& status) {
  copyToStatus(status);
}

const char* expression() {
  return g_expression;
}

bool evaluateAt(double x_value, double& y_value, SystemStatus* status_for_error) {
  const function_parser::ResultCode result = function_parser::evaluate(g_expression, x_value, y_value);
  if (status_for_error != nullptr) {
    status_for_error->last_error = mapFunctionResult(result);
  }
  return result == function_parser::ResultCode::kOk;
}

bool confirm(SystemStatus& status) {
  double probe_value = 0.0;
  const function_parser::ResultCode result = function_parser::evaluate(g_expression, 0.5, probe_value);
  status.function_valid = isSyntaxAcceptable(result);
  status.last_error = status.function_valid ? ErrorCode::kOk : mapFunctionResult(result);
  copyToStatus(status);
  return status.function_valid;
}

void clear(SystemStatus& status) {
  g_expression[0] = '\0';
  copyToStatus(status);
  status.last_error = ErrorCode::kOk;
}

bool backspace(SystemStatus& status) {
  const size_t length = strlen(g_expression);
  if (length == 0) {
    return false;
  }

  g_expression[length - 1] = '\0';
  copyToStatus(status);
  status.last_error = ErrorCode::kOk;
  return true;
}

bool appendToken(SystemStatus& status, const char* token) {
  if (token == nullptr) {
    return false;
  }

  const size_t current_length = strlen(g_expression);
  const size_t append_length = strlen(token);
  if (current_length + append_length >= sizeof(g_expression)) {
    status.last_error = ErrorCode::kOverflow;
    return false;
  }

  memcpy(g_expression + current_length, token, append_length + 1);
  copyToStatus(status);
  status.last_error = ErrorCode::kOk;
  return true;
}

bool handleEditKey(SystemStatus& status, keymap::AppKey key, uint8_t row, uint8_t col) {
  switch (key) {
    case keymap::AppKey::kDelete:
      return backspace(status);
    case keymap::AppKey::kWindowReset:
      clear(status);
      return true;
    case keymap::AppKey::kDigit0: return appendToken(status, "0");
    case keymap::AppKey::kDigit1: return appendToken(status, "1");
    case keymap::AppKey::kDigit2: return appendToken(status, "2");
    case keymap::AppKey::kDigit3: return appendToken(status, "3");
    case keymap::AppKey::kDigit4: return appendToken(status, "4");
    case keymap::AppKey::kDigit5: return appendToken(status, "5");
    case keymap::AppKey::kDigit6: return appendToken(status, "6");
    case keymap::AppKey::kDigit7: return appendToken(status, "7");
    case keymap::AppKey::kDigit8: return appendToken(status, "8");
    case keymap::AppKey::kDigit9: return appendToken(status, "9");
    case keymap::AppKey::kDecimalPoint: return appendToken(status, ".");
    case keymap::AppKey::kAdd: return appendToken(status, "+");
    case keymap::AppKey::kSubtract: return appendToken(status, "-");
    case keymap::AppKey::kMultiply: return appendToken(status, "*");
    case keymap::AppKey::kDivide: return appendToken(status, "/");
    case keymap::AppKey::kPanLeft: return appendToken(status, "(");
    case keymap::AppKey::kPanRight: return appendToken(status, ")");
    default:
      break;
  }

  if (row == 1 && col == 1) return appendToken(status, "x");
  if (row == 9 && col == 2) return appendToken(status, "x");
  if (row == 2 && col == 4) return appendToken(status, "sin(");
  if (row == 2 && col == 5) return appendToken(status, "cos(");
  if (row == 2 && col == 6) return appendToken(status, "tan(");
  if (row == 3 && col == 4) return appendToken(status, "ln(");
  if (row == 3 && col == 5) return appendToken(status, "log(");
  if (row == 3 && col == 6) return appendToken(status, "exp(");
  if (row == 4 && col == 4) return appendToken(status, "sqrt(");
  if (row == 4 && col == 5) return appendToken(status, "^2");
  if (row == 4 && col == 6) return appendToken(status, "^3");
  if (row == 4 && col == 7) return appendToken(status, "1/(");
  if (row == 3 && col == 8) return appendToken(status, "^");
  if (row == 5 && col == 6) return appendToken(status, "pi");
  if (row == 5 && col == 7) return appendToken(status, "e");

  return false;
}

}  // namespace function_editor
