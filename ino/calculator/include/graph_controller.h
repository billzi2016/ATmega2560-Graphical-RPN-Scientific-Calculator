/*
 * 文件：graph_controller.h
 * 说明：声明图形模式控制接口。
 * 设计意图：把 WINDOW、TRACE、VALUE、ZERO 和函数编辑等图形相关状态机从 app.cpp 中拆出来。
 */

#pragma once

#include "keymap.h"
#include "types.h"

namespace graph_controller {

void setup(SystemStatus& status);
void sync(SystemStatus& status);
bool handleKey(SystemStatus& status,
               keymap::AppKey key,
               uint8_t row,
               uint8_t col,
               const char* input_text);

}  // namespace graph_controller
