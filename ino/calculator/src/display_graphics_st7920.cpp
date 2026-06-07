/*
 * 文件：display_graphics_st7920.cpp
 * 说明：ST7920 图形显示模块的最小骨架实现。
 * 设计意图：先把图形屏初始化和刷新调度接口站稳，后续再补并口时序与绘图实现。
 */

#include "../include/display_graphics_st7920.h"

#include "../include/config.h"

namespace display_graphics_st7920 {
namespace {

bool g_ready = false;
unsigned long g_last_refresh_ms = 0;

}  // namespace

void setup() {
  // 当前阶段尚未接入真实 ST7920 驱动，因此先保持未就绪状态。
  g_ready = false;
  g_last_refresh_ms = 0;
}

void tick(unsigned long now_ms, const SystemStatus& status) {
  (void)status;

  if (!g_ready) {
    return;
  }

  if (now_ms - g_last_refresh_ms < config::kDisplayRefreshIntervalMs) {
    return;
  }

  g_last_refresh_ms = now_ms;
}

bool isReady() {
  return g_ready;
}

}  // namespace display_graphics_st7920
