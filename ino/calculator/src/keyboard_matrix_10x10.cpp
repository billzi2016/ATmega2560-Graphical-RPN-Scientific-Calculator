/*
 * 文件：keyboard_matrix_10x10.cpp
 * 说明：10x10 直连矩阵键盘扫描模块的最小骨架实现。
 * 设计意图：先站稳扫描节奏与状态缓存，后续再补去抖、长按、组合键和键值映射。
 */

#include "../include/keyboard_matrix_10x10.h"

#include "../include/pins.h"

namespace keyboard_matrix_10x10 {
namespace {

Snapshot g_snapshot;
bool g_ready = false;

void clearSnapshotKeys() {
  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    for (uint8_t col = 0; col < config::kKeyboardCols; ++col) {
      g_snapshot.keys[row][col] = false;
    }
  }
}

void scanMatrix() {
  clearSnapshotKeys();
  g_snapshot.pressed_count = 0;

  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    // 扫描前先恢复全部行为高电平，确保同一时刻只激活一行。
    for (uint8_t row_reset = 0; row_reset < config::kKeyboardRows; ++row_reset) {
      digitalWrite(pinout::kKeyboardRowPins[row_reset], HIGH);
    }

    // 当前行拉低，配合列上拉即可读出该行闭合按键。
    digitalWrite(pinout::kKeyboardRowPins[row], LOW);

    for (uint8_t col = 0; col < config::kKeyboardCols; ++col) {
      const bool pressed = (digitalRead(pinout::kKeyboardColPins[col]) == LOW);
      g_snapshot.keys[row][col] = pressed;
      if (pressed) {
        ++g_snapshot.pressed_count;
      }
    }
  }

  // 扫描结束后恢复空闲状态，避免长期激活某一行。
  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    digitalWrite(pinout::kKeyboardRowPins[row], HIGH);
  }
}

}  // namespace

void setup() {
  clearSnapshotKeys();
  g_snapshot.pressed_count = 0;
  g_snapshot.last_scan_ms = 0;
  g_ready = true;
}

void tick(unsigned long now_ms) {
  if (!g_ready) {
    return;
  }

  if (now_ms - g_snapshot.last_scan_ms < config::kKeyboardScanIntervalMs) {
    return;
  }

  scanMatrix();
  g_snapshot.last_scan_ms = now_ms;
}

bool isReady() {
  return g_ready;
}

const Snapshot& snapshot() {
  return g_snapshot;
}

}  // namespace keyboard_matrix_10x10
