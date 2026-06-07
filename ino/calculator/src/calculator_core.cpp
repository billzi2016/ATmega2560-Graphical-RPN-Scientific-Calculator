/*
 * 文件：calculator_core.cpp
 * 说明：RPN 计算核心模块的第一版实现。
 * 设计意图：先把四级栈、基础栈操作和四则运算站稳，后续再扩展科学函数和表达式输入。
 */

#include "../include/calculator_core.h"

#include <math.h>

namespace calculator_core {
namespace {

bool g_ready = false;
StackState g_stack_state;
ResultCode g_last_result = ResultCode::kOk;

void setLastResult(ResultCode result) {
  g_last_result = result;
}

void clearValues() {
  for (uint8_t index = 0; index < config::kRpnStackDepth; ++index) {
    g_stack_state.values[index] = 0.0;
  }
}

void shiftUpAndInsertAtX(double value) {
  for (int8_t index = static_cast<int8_t>(config::kRpnStackDepth) - 1; index > 0; --index) {
    g_stack_state.values[index] = g_stack_state.values[index - 1];
  }
  g_stack_state.values[0] = value;
}

void shiftDownFromX() {
  for (uint8_t index = 0; index + 1 < config::kRpnStackDepth; ++index) {
    g_stack_state.values[index] = g_stack_state.values[index + 1];
  }
  g_stack_state.values[config::kRpnStackDepth - 1] = 0.0;
}

bool hasAtLeast(uint8_t count) {
  return g_stack_state.used >= count;
}

bool isFiniteResult(double value) {
  return isfinite(value) != 0;
}

ResultCode applyBinary(double (*operation)(double y, double x), bool check_division_by_zero) {
  if (!hasAtLeast(2)) {
    setLastResult(ResultCode::kStackUnderflow);
    return g_last_result;
  }

  const double x = g_stack_state.values[0];
  const double y = g_stack_state.values[1];

  if (check_division_by_zero && x == 0.0) {
    setLastResult(ResultCode::kDivisionByZero);
    return g_last_result;
  }

  const double result = operation(y, x);
  if (!isFiniteResult(result)) {
    setLastResult(ResultCode::kOverflow);
    return g_last_result;
  }

  g_stack_state.last_x = x;
  g_stack_state.values[1] = result;
  shiftDownFromX();
  --g_stack_state.used;
  setLastResult(ResultCode::kOk);
  return g_last_result;
}

double addOp(double y, double x) {
  return y + x;
}

double subOp(double y, double x) {
  return y - x;
}

double mulOp(double y, double x) {
  return y * x;
}

double divOp(double y, double x) {
  return y / x;
}

}  // namespace

void setup() {
  clear();
  g_ready = true;
}

void tick(unsigned long now_ms) {
  (void)now_ms;
}

bool isReady() {
  return g_ready;
}

const StackState& stackState() {
  return g_stack_state;
}

ResultCode lastResult() {
  return g_last_result;
}

void clear() {
  clearValues();
  g_stack_state.used = 0;
  g_stack_state.last_x = 0.0;
  setLastResult(ResultCode::kOk);
}

ResultCode push(double value) {
  if (!isFiniteResult(value)) {
    setLastResult(ResultCode::kInvalidArgument);
    return g_last_result;
  }

  shiftUpAndInsertAtX(value);
  if (g_stack_state.used < config::kRpnStackDepth) {
    ++g_stack_state.used;
  }

  setLastResult(ResultCode::kOk);
  return g_last_result;
}

ResultCode pop(double& value) {
  if (!hasAtLeast(1)) {
    value = 0.0;
    setLastResult(ResultCode::kStackUnderflow);
    return g_last_result;
  }

  value = g_stack_state.values[0];
  g_stack_state.last_x = value;
  shiftDownFromX();
  --g_stack_state.used;
  setLastResult(ResultCode::kOk);
  return g_last_result;
}

ResultCode peekX(double& value) {
  if (!hasAtLeast(1)) {
    value = 0.0;
    setLastResult(ResultCode::kStackUnderflow);
    return g_last_result;
  }

  value = g_stack_state.values[0];
  setLastResult(ResultCode::kOk);
  return g_last_result;
}

ResultCode enter() {
  if (!hasAtLeast(1)) {
    setLastResult(ResultCode::kStackUnderflow);
    return g_last_result;
  }

  return push(g_stack_state.values[0]);
}

ResultCode drop() {
  double discarded = 0.0;
  return pop(discarded);
}

ResultCode dup() {
  if (!hasAtLeast(1)) {
    setLastResult(ResultCode::kStackUnderflow);
    return g_last_result;
  }

  return push(g_stack_state.values[0]);
}

ResultCode swapXY() {
  if (!hasAtLeast(2)) {
    setLastResult(ResultCode::kStackUnderflow);
    return g_last_result;
  }

  const double temp = g_stack_state.values[0];
  g_stack_state.values[0] = g_stack_state.values[1];
  g_stack_state.values[1] = temp;
  setLastResult(ResultCode::kOk);
  return g_last_result;
}

ResultCode rollUp() {
  if (!hasAtLeast(2)) {
    setLastResult(ResultCode::kStackUnderflow);
    return g_last_result;
  }

  const double top = g_stack_state.values[g_stack_state.used - 1];
  for (int8_t index = static_cast<int8_t>(g_stack_state.used) - 1; index > 0; --index) {
    g_stack_state.values[index] = g_stack_state.values[index - 1];
  }
  g_stack_state.values[0] = top;

  setLastResult(ResultCode::kOk);
  return g_last_result;
}

ResultCode rollDown() {
  if (!hasAtLeast(2)) {
    setLastResult(ResultCode::kStackUnderflow);
    return g_last_result;
  }

  const double x = g_stack_state.values[0];
  for (uint8_t index = 0; index + 1 < g_stack_state.used; ++index) {
    g_stack_state.values[index] = g_stack_state.values[index + 1];
  }
  g_stack_state.values[g_stack_state.used - 1] = x;

  setLastResult(ResultCode::kOk);
  return g_last_result;
}

ResultCode recallLastX() {
  return push(g_stack_state.last_x);
}

ResultCode add() {
  return applyBinary(addOp, false);
}

ResultCode subtract() {
  return applyBinary(subOp, false);
}

ResultCode multiply() {
  return applyBinary(mulOp, false);
}

ResultCode divide() {
  return applyBinary(divOp, true);
}

}  // namespace calculator_core
