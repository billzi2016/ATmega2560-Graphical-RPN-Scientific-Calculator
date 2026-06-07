/*
 * 文件：diagnostics.cpp
 * 说明：诊断与自检模块的最小骨架实现。
 * 设计意图：把后续串口日志、启动自检和运行期诊断集中管理。
 */

#include "../include/diagnostics.h"

namespace diagnostics {
namespace {

bool g_started = false;
unsigned long g_last_report_ms = 0;

}  // namespace

void setup() {
  g_started = true;
  g_last_report_ms = 0;
}

void reportStartupStatus(const SystemStatus& status) {
  (void)status;
}

void tick(unsigned long now_ms, const SystemStatus& status) {
  (void)status;

  if (!g_started) {
    return;
  }

  g_last_report_ms = now_ms;
}

}  // namespace diagnostics
