/*
 * 文件：diagnostics.h
 * 说明：声明诊断与自检模块接口。
 * 设计意图：把启动诊断、状态上报和后续调试输出集中管理。
 */

#pragma once

#include <Arduino.h>

#include "types.h"

namespace diagnostics {

void setup();
void reportStartupStatus(const SystemStatus& status);
void tick(unsigned long now_ms, const SystemStatus& status);

}  // namespace diagnostics
