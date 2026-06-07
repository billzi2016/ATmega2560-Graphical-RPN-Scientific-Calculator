/*
 * 文件：display_manager.cpp
 * 说明：双显示调度模块的最小骨架实现。
 * 设计意图：统一调度文本屏与图形屏，避免应用层分别关心两个刷新节奏。
 */

#include "../include/display_manager.h"

#include "../include/display_graphics_st7920.h"
#include "../include/display_text_lcd2004.h"

namespace display_manager {

void setup() {
  display_text_lcd2004::setup();
  display_graphics_st7920::setup();
}

void tick(unsigned long now_ms, const SystemStatus& status) {
  display_text_lcd2004::tick(now_ms, status);
  display_graphics_st7920::tick(now_ms, status);
}

}  // namespace display_manager
