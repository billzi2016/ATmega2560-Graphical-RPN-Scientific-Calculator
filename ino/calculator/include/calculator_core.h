/*
 * 文件：calculator_core.h
 * 说明：声明 RPN 计算核心模块接口。
 * 设计意图：把栈模型和运算逻辑与界面、输入、存储彻底分离。
 */

#pragma once

#include <Arduino.h>

#include "config.h"

namespace calculator_core {

struct StackState {
  double values[config::kRpnStackDepth] = {};
  uint8_t used = 0;
};

void setup();
void tick(unsigned long now_ms);
bool isReady();
const StackState& stackState();

}  // namespace calculator_core
