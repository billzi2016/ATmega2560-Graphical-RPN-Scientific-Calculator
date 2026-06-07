/*
 * 文件：display_graphics_st7920.h
 * 说明：声明 ST7920 图形显示模块接口。
 * 设计意图：把图形屏初始化、时序控制和页面刷新入口独立出来。
 */

#pragma once

#include <Arduino.h>

#include "types.h"

namespace display_graphics_st7920 {

void setup();
void tick(unsigned long now_ms, const SystemStatus& status);
bool isReady();

}  // namespace display_graphics_st7920
