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
ErrorCode g_last_error = ErrorCode::kOk;
uint32_t g_last_record_count = 0;

}  // namespace

void setup() {
  Serial.begin(115200);
  g_started = true;
  g_last_report_ms = 0;
  g_last_error = ErrorCode::kOk;
  g_last_record_count = 0;
}

void reportStartupStatus(const SystemStatus& status) {
  if (!g_started) {
    return;
  }

  Serial.println("[diag] startup");
  Serial.print("[diag] mode=");
  Serial.println(static_cast<int>(status.mode));
  Serial.print("[diag] text=");
  Serial.print(status.text_display_ready ? "Y" : "N");
  Serial.print(" gfx=");
  Serial.print(status.graphics_display_ready ? "Y" : "N");
  Serial.print(" key=");
  Serial.print(status.keyboard_ready ? "Y" : "N");
  Serial.print(" sd=");
  Serial.println(status.sd_ready ? "Y" : "N");
}

void tick(unsigned long now_ms, const SystemStatus& status) {
  if (!g_started) {
    return;
  }

  const bool error_changed = (status.last_error != g_last_error);
  const bool record_changed = (status.record_count != g_last_record_count);
  if (!error_changed && !record_changed && (now_ms - g_last_report_ms < 2000UL)) {
    return;
  }

  Serial.print("[diag] err=");
  Serial.print(static_cast<int>(status.last_error));
  Serial.print(" stack=");
  Serial.print(status.stack_used);
  Serial.print(" rec=");
  Serial.print(static_cast<unsigned long>(status.record_count));
  Serial.print(" input=");
  Serial.println(status.input_active ? status.input_line : "-");

  g_last_error = status.last_error;
  g_last_record_count = status.record_count;
  g_last_report_ms = now_ms;
}

}  // namespace diagnostics
