/*
 * 文件：function_parser.cpp
 * 说明：图形函数表达式解析与求值实现。
 * 设计意图：提供一套足够轻量但可扩展的表达式求值器，支撑函数绘图、TRACE、VALUE 与 ZERO。
 */

#include "../include/function_parser.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace function_parser {
namespace {

struct ParserState {
  const char* cursor = nullptr;
  ResultCode result = ResultCode::kOk;
  double x_value = 0.0;
};

void skipSpaces(ParserState& state) {
  while (state.cursor != nullptr && *state.cursor == ' ') {
    ++state.cursor;
  }
}

bool isIdentifierChar(char ch) {
  return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

bool isDigitChar(char ch) {
  return ch >= '0' && ch <= '9';
}

double parseExpression(ParserState& state);

void setError(ParserState& state, ResultCode result) {
  if (state.result == ResultCode::kOk) {
    state.result = result;
  }
}

bool ensureFinite(ParserState& state, double value) {
  if (!isfinite(value)) {
    setError(state, ResultCode::kOverflow);
    return false;
  }
  return true;
}

bool matchLiteral(ParserState& state, const char* literal) {
  const size_t length = strlen(literal);
  if (strncmp(state.cursor, literal, length) == 0) {
    state.cursor += length;
    return true;
  }
  return false;
}

double parseNumber(ParserState& state) {
  skipSpaces(state);

  char* end_ptr = nullptr;
  const double value = strtod(state.cursor, &end_ptr);
  if (end_ptr == state.cursor) {
    setError(state, ResultCode::kSyntaxError);
    return 0.0;
  }

  state.cursor = end_ptr;
  ensureFinite(state, value);
  return value;
}

double applyFunction(ParserState& state, const char* identifier, double argument) {
  if (strcmp(identifier, "sin") == 0) return sin(argument);
  if (strcmp(identifier, "cos") == 0) return cos(argument);
  if (strcmp(identifier, "tan") == 0) return tan(argument);
  if (strcmp(identifier, "ln") == 0) {
    if (argument <= 0.0) {
      setError(state, ResultCode::kDomainError);
      return 0.0;
    }
    return log(argument);
  }
  if (strcmp(identifier, "log") == 0) {
    if (argument <= 0.0) {
      setError(state, ResultCode::kDomainError);
      return 0.0;
    }
    return log10(argument);
  }
  if (strcmp(identifier, "exp") == 0) return exp(argument);
  if (strcmp(identifier, "sqrt") == 0) {
    if (argument < 0.0) {
      setError(state, ResultCode::kDomainError);
      return 0.0;
    }
    return sqrt(argument);
  }
  if (strcmp(identifier, "abs") == 0) return fabs(argument);

  setError(state, ResultCode::kUnknownIdentifier);
  return 0.0;
}

double parsePrimary(ParserState& state) {
  skipSpaces(state);
  if (state.cursor == nullptr || *state.cursor == '\0') {
    setError(state, ResultCode::kUnexpectedEnd);
    return 0.0;
  }

  if (*state.cursor == '(') {
    ++state.cursor;
    const double value = parseExpression(state);
    skipSpaces(state);
    if (*state.cursor != ')') {
      setError(state, ResultCode::kSyntaxError);
      return 0.0;
    }
    ++state.cursor;
    return value;
  }

  if (isDigitChar(*state.cursor) || *state.cursor == '.') {
    return parseNumber(state);
  }

  if (isIdentifierChar(*state.cursor)) {
    char identifier[12] = {};
    uint8_t index = 0;
    while (isIdentifierChar(*state.cursor) && index + 1 < sizeof(identifier)) {
      identifier[index++] = static_cast<char>(*state.cursor);
      ++state.cursor;
    }
    identifier[index] = '\0';

    if (strcmp(identifier, "x") == 0 || strcmp(identifier, "X") == 0) {
      return state.x_value;
    }
    if (strcmp(identifier, "pi") == 0 || strcmp(identifier, "PI") == 0) {
      return 3.14159265358979323846;
    }
    if (strcmp(identifier, "e") == 0) {
      return 2.71828182845904523536;
    }

    skipSpaces(state);
    if (*state.cursor != '(') {
      setError(state, ResultCode::kUnknownIdentifier);
      return 0.0;
    }

    ++state.cursor;
    const double argument = parseExpression(state);
    skipSpaces(state);
    if (*state.cursor != ')') {
      setError(state, ResultCode::kSyntaxError);
      return 0.0;
    }
    ++state.cursor;

    const double result = applyFunction(state, identifier, argument);
    ensureFinite(state, result);
    return result;
  }

  setError(state, ResultCode::kSyntaxError);
  return 0.0;
}

double parseUnary(ParserState& state) {
  skipSpaces(state);
  if (*state.cursor == '+') {
    ++state.cursor;
    return parseUnary(state);
  }
  if (*state.cursor == '-') {
    ++state.cursor;
    return -parseUnary(state);
  }
  return parsePrimary(state);
}

double parsePower(ParserState& state) {
  double value = parseUnary(state);
  skipSpaces(state);
  if (*state.cursor == '^') {
    ++state.cursor;
    const double exponent = parsePower(state);
    value = pow(value, exponent);
    ensureFinite(state, value);
  }
  return value;
}

double parseTerm(ParserState& state) {
  double value = parsePower(state);
  while (state.result == ResultCode::kOk) {
    skipSpaces(state);
    if (*state.cursor == '*') {
      ++state.cursor;
      value *= parsePower(state);
      ensureFinite(state, value);
    } else if (*state.cursor == '/') {
      ++state.cursor;
      const double divisor = parsePower(state);
      if (divisor == 0.0) {
        setError(state, ResultCode::kDivisionByZero);
        return 0.0;
      }
      value /= divisor;
      ensureFinite(state, value);
    } else {
      break;
    }
  }
  return value;
}

double parseExpression(ParserState& state) {
  double value = parseTerm(state);
  while (state.result == ResultCode::kOk) {
    skipSpaces(state);
    if (*state.cursor == '+') {
      ++state.cursor;
      value += parseTerm(state);
      ensureFinite(state, value);
    } else if (*state.cursor == '-') {
      ++state.cursor;
      value -= parseTerm(state);
      ensureFinite(state, value);
    } else {
      break;
    }
  }
  return value;
}

}  // namespace

ResultCode evaluate(const char* expression, double x_value, double& out_value) {
  out_value = 0.0;
  if (expression == nullptr || expression[0] == '\0') {
    return ResultCode::kSyntaxError;
  }

  ParserState state;
  state.cursor = expression;
  state.result = ResultCode::kOk;
  state.x_value = x_value;

  const double value = parseExpression(state);
  skipSpaces(state);
  if (state.result != ResultCode::kOk) {
    return state.result;
  }
  if (state.cursor == nullptr || *state.cursor != '\0') {
    return ResultCode::kSyntaxError;
  }
  if (!isfinite(value)) {
    return ResultCode::kOverflow;
  }

  out_value = value;
  return ResultCode::kOk;
}

bool isValidExpression(const char* expression) {
  double value = 0.0;
  return evaluate(expression, 0.5, value) == ResultCode::kOk;
}

ResultCode findZeroInRange(const char* expression,
                           double x_min,
                           double x_max,
                           double& out_x,
                           double& out_y) {
  out_x = 0.0;
  out_y = 0.0;

  if (expression == nullptr || expression[0] == '\0' || x_max <= x_min) {
    return ResultCode::kSyntaxError;
  }

  constexpr uint16_t kSamples = 128;
  constexpr double kZeroTolerance = 1e-6;

  double previous_x = x_min;
  double previous_y = 0.0;
  ResultCode result = evaluate(expression, previous_x, previous_y);
  if (result != ResultCode::kOk) {
    return result;
  }
  if (fabs(previous_y) <= kZeroTolerance) {
    out_x = previous_x;
    out_y = previous_y;
    return ResultCode::kOk;
  }

  for (uint16_t sample = 1; sample <= kSamples; ++sample) {
    const double current_x = x_min + (x_max - x_min) * sample / static_cast<double>(kSamples);
    double current_y = 0.0;
    result = evaluate(expression, current_x, current_y);
    if (result != ResultCode::kOk) {
      return result;
    }

    if (fabs(current_y) <= kZeroTolerance) {
      out_x = current_x;
      out_y = current_y;
      return ResultCode::kOk;
    }

    if ((previous_y < 0.0 && current_y > 0.0) || (previous_y > 0.0 && current_y < 0.0)) {
      double left_x = previous_x;
      double right_x = current_x;
      double left_y = previous_y;
      double right_y = current_y;

      for (uint8_t iteration = 0; iteration < 32; ++iteration) {
        const double middle_x = (left_x + right_x) * 0.5;
        double middle_y = 0.0;
        result = evaluate(expression, middle_x, middle_y);
        if (result != ResultCode::kOk) {
          return result;
        }

        if (fabs(middle_y) <= kZeroTolerance) {
          out_x = middle_x;
          out_y = middle_y;
          return ResultCode::kOk;
        }

        if ((left_y < 0.0 && middle_y > 0.0) || (left_y > 0.0 && middle_y < 0.0)) {
          right_x = middle_x;
          right_y = middle_y;
        } else {
          left_x = middle_x;
          left_y = middle_y;
        }
      }

      out_x = (left_x + right_x) * 0.5;
      out_y = (left_y + right_y) * 0.5;
      return ResultCode::kOk;
    }

    previous_x = current_x;
    previous_y = current_y;
  }

  return ResultCode::kNoRootInRange;
}

ResultCode findMinimumInRange(const char* expression,
                              double x_min,
                              double x_max,
                              double& out_x,
                              double& out_y) {
  out_x = 0.0;
  out_y = 0.0;

  if (expression == nullptr || expression[0] == '\0' || x_max <= x_min) {
    return ResultCode::kSyntaxError;
  }

  constexpr uint16_t kSamples = 128;
  bool found_any = false;
  double best_x = x_min;
  double best_y = 0.0;

  for (uint16_t sample = 0; sample <= kSamples; ++sample) {
    const double current_x = x_min + (x_max - x_min) * sample / static_cast<double>(kSamples);
    double current_y = 0.0;
    const ResultCode result = evaluate(expression, current_x, current_y);
    if (result != ResultCode::kOk) {
      continue;
    }

    if (!found_any || current_y < best_y) {
      found_any = true;
      best_x = current_x;
      best_y = current_y;
    }
  }

  if (!found_any) {
    return ResultCode::kNoExtremumInRange;
  }

  const double step = (x_max - x_min) / static_cast<double>(kSamples);
  double left = best_x - step;
  double right = best_x + step;
  if (left < x_min) left = x_min;
  if (right > x_max) right = x_max;

  for (uint8_t iteration = 0; iteration < 24; ++iteration) {
    const double span = right - left;
    const double p1 = left + span / 3.0;
    const double p2 = right - span / 3.0;
    double y1 = 0.0;
    double y2 = 0.0;
    const ResultCode r1 = evaluate(expression, p1, y1);
    const ResultCode r2 = evaluate(expression, p2, y2);
    if (r1 != ResultCode::kOk || r2 != ResultCode::kOk) {
      break;
    }

    if (y1 < y2) {
      right = p2;
    } else {
      left = p1;
    }
  }

  out_x = (left + right) * 0.5;
  return evaluate(expression, out_x, out_y);
}

ResultCode findMaximumInRange(const char* expression,
                              double x_min,
                              double x_max,
                              double& out_x,
                              double& out_y) {
  out_x = 0.0;
  out_y = 0.0;

  if (expression == nullptr || expression[0] == '\0' || x_max <= x_min) {
    return ResultCode::kSyntaxError;
  }

  constexpr uint16_t kSamples = 128;
  bool found_any = false;
  double best_x = x_min;
  double best_y = 0.0;

  for (uint16_t sample = 0; sample <= kSamples; ++sample) {
    const double current_x = x_min + (x_max - x_min) * sample / static_cast<double>(kSamples);
    double current_y = 0.0;
    const ResultCode result = evaluate(expression, current_x, current_y);
    if (result != ResultCode::kOk) {
      continue;
    }

    if (!found_any || current_y > best_y) {
      found_any = true;
      best_x = current_x;
      best_y = current_y;
    }
  }

  if (!found_any) {
    return ResultCode::kNoExtremumInRange;
  }

  const double step = (x_max - x_min) / static_cast<double>(kSamples);
  double left = best_x - step;
  double right = best_x + step;
  if (left < x_min) left = x_min;
  if (right > x_max) right = x_max;

  for (uint8_t iteration = 0; iteration < 24; ++iteration) {
    const double span = right - left;
    const double p1 = left + span / 3.0;
    const double p2 = right - span / 3.0;
    double y1 = 0.0;
    double y2 = 0.0;
    const ResultCode r1 = evaluate(expression, p1, y1);
    const ResultCode r2 = evaluate(expression, p2, y2);
    if (r1 != ResultCode::kOk || r2 != ResultCode::kOk) {
      break;
    }

    if (y1 > y2) {
      right = p2;
    } else {
      left = p1;
    }
  }

  out_x = (left + right) * 0.5;
  return evaluate(expression, out_x, out_y);
}

}  // namespace function_parser
