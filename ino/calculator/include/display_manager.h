/*
 * 文件：display_manager.h
 * 说明：声明双屏刷新调度模块接口。
 * 设计意图：统一安排 LCD2004 与 ST7920 的刷新节奏，避免应用层直接管每块屏的细节。
 */

#pragma once

#include <Arduino.h>

#include "types.h"

namespace display_manager {

void setup();
void tick(unsigned long now_ms, const SystemStatus& status);

}  // namespace display_manager
