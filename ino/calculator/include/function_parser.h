/*
 * 文件：function_parser.h
 * 说明：声明图形函数表达式解析与求值接口。
 * 设计意图：把“用户输入的函数表达式”从界面层剥离出来，统一供绘图、TRACE、VALUE、ZERO 共用。
 */

#pragma once

#include <Arduino.h>

namespace function_parser {

enum class ResultCode : uint8_t {
  kOk = 0,
  kSyntaxError,
  kUnexpectedEnd,
  kUnknownIdentifier,
  kDivisionByZero,
  kDomainError,
  kOverflow,
  kNoRootInRange,
  kNoExtremumInRange,
};

/*
 * 函数：evaluate
 * 说明：对给定表达式在指定 x 位置求值。
 */
ResultCode evaluate(const char* expression, double x_value, double& out_value);

/*
 * 函数：isValidExpression
 * 说明：快速校验表达式语法与基本可求值性。
 */
bool isValidExpression(const char* expression);

/*
 * 函数：findZeroInRange
 * 说明：在区间内搜索一个零点，优先找出当前窗口里最先遇到的符号变化点。
 */
ResultCode findZeroInRange(const char* expression,
                           double x_min,
                           double x_max,
                           double& out_x,
                           double& out_y);

/*
 * 函数：findMinimumInRange / findMaximumInRange
 * 说明：在区间内搜索一个极小值或极大值近似点。
 */
ResultCode findMinimumInRange(const char* expression,
                              double x_min,
                              double x_max,
                              double& out_x,
                              double& out_y);
ResultCode findMaximumInRange(const char* expression,
                              double x_min,
                              double x_max,
                              double& out_x,
                              double& out_y);

}  // namespace function_parser
