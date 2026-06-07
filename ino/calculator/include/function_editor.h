/*
 * 文件：function_editor.h
 * 说明：声明图形函数表达式编辑接口。
 * 设计意图：把函数字符串的维护、校验和编辑规则从 app.cpp 中拆出。
 */

#pragma once

#include "keymap.h"
#include "types.h"

namespace function_editor {

void setup(SystemStatus& status);
void sync(SystemStatus& status);
const char* expression();
bool evaluateAt(double x_value, double& y_value, SystemStatus* status_for_error = nullptr);
bool confirm(SystemStatus& status);
void clear(SystemStatus& status);
bool backspace(SystemStatus& status);
bool appendToken(SystemStatus& status, const char* token);
bool handleEditKey(SystemStatus& status, keymap::AppKey key, uint8_t row, uint8_t col);

}  // namespace function_editor
