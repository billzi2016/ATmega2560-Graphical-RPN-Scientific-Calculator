/*
 * 文件：display_text_lcd2004.cpp
 * 说明：LCD2004 文本显示模块的最小骨架实现。
 * 设计意图：当前阶段只保留初始化和刷新节奏占位，后续再接真实驱动库。
 */

#include "../include/display_text_lcd2004.h"

#include "../include/config.h"

namespace display_text_lcd2004 {
namespace {

bool g_ready = false;
unsigned long g_last_refresh_ms = 0;

}  // namespace

void setup() {
  // 当前阶段尚未接入真实 LCD 驱动库，因此先保留为未就绪状态。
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

}  // namespace display_text_lcd2004
