/*
 * 文件：calculator_core.cpp
 * 说明：RPN 计算核心模块的最小骨架实现。
 * 设计意图：先建立栈状态存储位置，后续再补四则运算、科学函数和错误处理。
 */

#include "../include/calculator_core.h"

namespace calculator_core {
namespace {

bool g_ready = false;
StackState g_stack_state;

}  // namespace

void setup() {
  for (uint8_t index = 0; index < config::kRpnStackDepth; ++index) {
    g_stack_state.values[index] = 0.0;
  }
  g_stack_state.used = 0;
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

}  // namespace calculator_core
