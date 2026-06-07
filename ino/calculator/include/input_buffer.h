/*
 * 文件：input_buffer.h
 * 说明：声明数值输入缓冲接口。
 * 设计意图：把“当前正在输入的数字串”从 app.cpp 中拆出来，独立维护。
 */

#pragma once

#include "types.h"

namespace input_buffer {

void setup(SystemStatus& status);
void sync(SystemStatus& status);
void clear(SystemStatus& status);
bool appendChar(SystemStatus& status, char character);
bool backspace(SystemStatus& status);
bool hasDecimalPoint();
bool isEmpty();
bool isMinusOnly();
void toggleSign(SystemStatus& status);
bool parseValue(double& out_value);
const char* text();

}  // namespace input_buffer
