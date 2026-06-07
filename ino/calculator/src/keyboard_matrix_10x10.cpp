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

// 事件队列长度。
// 当前阶段用固定小队列即可满足输入层缓存需要，避免为了简单键盘事件引入动态内存。
constexpr uint8_t kEventQueueCapacity = 16;

// 去抖阈值，以“连续扫描次数”为单位。
// 这里先取 2，含义是原始读数连续两次一致且与稳定态不同，才确认状态发生变化。
constexpr uint8_t kDebounceStableSamples = 2;

KeyEvent g_event_queue[kEventQueueCapacity];
uint8_t g_event_head = 0;
uint8_t g_event_tail = 0;
uint8_t g_event_count = 0;

bool g_candidate_keys[config::kKeyboardRows][config::kKeyboardCols] = {};
uint8_t g_candidate_counts[config::kKeyboardRows][config::kKeyboardCols] = {};

void clearSnapshotKeys() {
  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    for (uint8_t col = 0; col < config::kKeyboardCols; ++col) {
      g_snapshot.keys[row][col] = false;
    }
  }
}

void clearCandidates() {
  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    for (uint8_t col = 0; col < config::kKeyboardCols; ++col) {
      g_candidate_keys[row][col] = false;
      g_candidate_counts[row][col] = 0;
    }
  }
}

void resetEventQueue() {
  g_event_head = 0;
  g_event_tail = 0;
  g_event_count = 0;
}

void pushEvent(KeyEventType type, uint8_t row, uint8_t col, unsigned long now_ms) {
  KeyEvent event;
  event.type = type;
  event.row = row;
  event.col = col;
  event.timestamp_ms = now_ms;

  // 队列满时丢弃最旧事件，优先保住最新输入，避免界面层长期滞后。
  if (g_event_count >= kEventQueueCapacity) {
    g_event_head = static_cast<uint8_t>((g_event_head + 1) % kEventQueueCapacity);
    --g_event_count;
  }

  g_event_queue[g_event_tail] = event;
  g_event_tail = static_cast<uint8_t>((g_event_tail + 1) % kEventQueueCapacity);
  ++g_event_count;
}

void readRawMatrix(bool raw_keys[config::kKeyboardRows][config::kKeyboardCols]) {
  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    for (uint8_t col = 0; col < config::kKeyboardCols; ++col) {
      raw_keys[row][col] = false;
    }
  }

  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    // 扫描前先恢复全部行为高电平，确保同一时刻只激活一行。
    for (uint8_t row_reset = 0; row_reset < config::kKeyboardRows; ++row_reset) {
      digitalWrite(pinout::kKeyboardRowPins[row_reset], HIGH);
    }

    // 当前行拉低，配合列上拉即可读出该行闭合按键。
    digitalWrite(pinout::kKeyboardRowPins[row], LOW);

    for (uint8_t col = 0; col < config::kKeyboardCols; ++col) {
      raw_keys[row][col] = (digitalRead(pinout::kKeyboardColPins[col]) == LOW);
    }
  }

  // 扫描结束后恢复空闲状态，避免长期激活某一行。
  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    digitalWrite(pinout::kKeyboardRowPins[row], HIGH);
  }
}

void rebuildPressedCount() {
  g_snapshot.pressed_count = 0;

  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    for (uint8_t col = 0; col < config::kKeyboardCols; ++col) {
      if (g_snapshot.keys[row][col]) {
        ++g_snapshot.pressed_count;
      }
    }
  }
}

void updateStableStateFromRaw(const bool raw_keys[config::kKeyboardRows][config::kKeyboardCols],
                              unsigned long now_ms) {
  for (uint8_t row = 0; row < config::kKeyboardRows; ++row) {
    for (uint8_t col = 0; col < config::kKeyboardCols; ++col) {
      const bool stable_state = g_snapshot.keys[row][col];
      const bool raw_state = raw_keys[row][col];

      if (raw_state == stable_state) {
        // 原始值回到稳定态，说明没有新的状态变化，候选计数直接清零。
        g_candidate_keys[row][col] = stable_state;
        g_candidate_counts[row][col] = 0;
        continue;
      }

      if (g_candidate_keys[row][col] != raw_state) {
        // 候选状态发生变化，重新开始计数，只在“连续多次相同”后才确认。
        g_candidate_keys[row][col] = raw_state;
        g_candidate_counts[row][col] = 1;
        continue;
      }

      if (g_candidate_counts[row][col] < kDebounceStableSamples) {
        ++g_candidate_counts[row][col];
      }

      if (g_candidate_counts[row][col] < kDebounceStableSamples) {
        continue;
      }

      // 到达去抖阈值，确认稳定态切换，并生成事件。
      g_snapshot.keys[row][col] = raw_state;
      g_candidate_counts[row][col] = 0;

      if (raw_state) {
        pushEvent(KeyEventType::kPressed, row, col, now_ms);
      } else {
        pushEvent(KeyEventType::kReleased, row, col, now_ms);
      }
    }
  }

  rebuildPressedCount();
}

}  // namespace

void setup() {
  clearSnapshotKeys();
  clearCandidates();
  resetEventQueue();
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

  bool raw_keys[config::kKeyboardRows][config::kKeyboardCols] = {};
  readRawMatrix(raw_keys);
  updateStableStateFromRaw(raw_keys, now_ms);
  g_snapshot.last_scan_ms = now_ms;
}

bool isReady() {
  return g_ready;
}

const Snapshot& snapshot() {
  return g_snapshot;
}

bool hasPendingEvent() {
  return g_event_count > 0;
}

bool popEvent(KeyEvent& event) {
  if (g_event_count == 0) {
    event = KeyEvent{};
    return false;
  }

  event = g_event_queue[g_event_head];
  g_event_head = static_cast<uint8_t>((g_event_head + 1) % kEventQueueCapacity);
  --g_event_count;
  return true;
}

}  // namespace keyboard_matrix_10x10
