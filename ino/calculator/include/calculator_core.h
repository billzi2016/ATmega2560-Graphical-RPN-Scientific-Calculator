/*
 * 文件：calculator_core.h
 * 说明：声明 RPN 计算核心模块接口。
 * 设计意图：把栈模型和运算逻辑与界面、输入、存储彻底分离。
 */

#pragma once

#include <Arduino.h>

#include "config.h"

namespace calculator_core {

// 计算核心返回状态。
// 这里区分“成功”“栈错误”“除零”“溢出”等情况，便于界面层后续直接映射错误提示。
enum class ResultCode : uint8_t {
  kOk = 0,
  kStackUnderflow,
  kStackOverflow,
  kDivisionByZero,
  kInvalidArgument,
  kOverflow,
};

struct StackState {
  double values[config::kRpnStackDepth] = {};
  uint8_t used = 0;
  double last_x = 0.0;
};

/*
 * 函数：setup
 * 说明：初始化 RPN 栈和内部错误状态。
 */
void setup();

/*
 * 函数：tick
 * 说明：为后续需要周期处理的功能预留入口，当前阶段无实际逻辑。
 */
void tick(unsigned long now_ms);

/*
 * 函数：isReady
 * 说明：返回计算核心是否完成初始化。
 */
bool isReady();

/*
 * 函数：stackState
 * 说明：返回当前栈状态只读引用。
 */
const StackState& stackState();

/*
 * 函数：lastResult
 * 说明：返回最近一次操作结果码。
 */
ResultCode lastResult();

/*
 * 函数：clear
 * 说明：清空整个栈并重置错误状态。
 */
void clear();

/*
 * 函数：push
 * 说明：把一个数值压入 X 寄存器位置。
 * 规则：当栈已满时，按经典四级栈思路丢弃最旧值并上卷。
 */
ResultCode push(double value);

/*
 * 函数：pop
 * 说明：弹出当前 X 寄存器的值。
 */
ResultCode pop(double& value);

/*
 * 函数：peekX
 * 说明：读取当前 X 寄存器的值但不弹栈。
 */
ResultCode peekX(double& value);

/*
 * 函数：enter
 * 说明：执行 ENTER，把当前 X 复制一份并压栈。
 */
ResultCode enter();

/*
 * 函数：drop
 * 说明：丢弃当前 X。
 */
ResultCode drop();

/*
 * 函数：dup
 * 说明：复制当前 X。
 */
ResultCode dup();

/*
 * 函数：swapXY
 * 说明：交换 X 和 Y。
 */
ResultCode swapXY();

/*
 * 函数：rollUp
 * 说明：执行栈上卷。
 */
ResultCode rollUp();

/*
 * 函数：rollDown
 * 说明：执行栈下卷。
 */
ResultCode rollDown();

/*
 * 函数：recallLastX
 * 说明：把 LASTX 压回栈顶。
 */
ResultCode recallLastX();

/*
 * 函数：add / subtract / multiply / divide
 * 说明：对 Y 和 X 执行二元运算，结果回写到 X。
 */
ResultCode add();
ResultCode subtract();
ResultCode multiply();
ResultCode divide();

}  // namespace calculator_core
