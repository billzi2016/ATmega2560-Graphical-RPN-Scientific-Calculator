/*
 * 文件：keyboard_matrix_10x10.h
 * 说明：声明 10x10 直连矩阵键盘扫描模块接口。
 * 设计意图：先把键盘硬件初始化、扫描调度和状态缓存从应用层拆出来。
 */

#pragma once

#include <Arduino.h>

#include "config.h"

namespace keyboard_matrix_10x10 {

// 按键事件类型。
// 当前阶段先区分“按下”和“释放”，后续若要支持长按、连发，可在这里继续扩展。
enum class KeyEventType : uint8_t {
  kNone = 0,
  kPressed,
  kReleased,
};

// 单个按键事件。
// row / col 使用矩阵坐标，不在本阶段直接绑定具体业务键值，便于先把输入层做稳。
struct KeyEvent {
  KeyEventType type = KeyEventType::kNone;
  uint8_t row = 0;
  uint8_t col = 0;
  unsigned long timestamp_ms = 0;
};

struct Snapshot {
  bool keys[config::kKeyboardRows][config::kKeyboardCols] = {};
  uint8_t pressed_count = 0;
  unsigned long last_scan_ms = 0;
};

/*
 * 函数：setup
 * 说明：初始化键盘模块内部状态。
 */
void setup();

/*
 * 函数：tick
 * 说明：按配置周期执行一次键盘扫描。
 */
void tick(unsigned long now_ms);

/*
 * 函数：isReady
 * 说明：返回键盘模块是否完成初始化。
 */
bool isReady();

/*
 * 函数：snapshot
 * 说明：返回当前缓存的键盘快照只读引用。
 */
const Snapshot& snapshot();

/*
 * 函数：hasPendingEvent
 * 说明：返回事件队列中是否存在尚未读取的按键事件。
 */
bool hasPendingEvent();

/*
 * 函数：popEvent
 * 说明：按先进先出的顺序弹出一个按键事件。
 * 返回：有事件时返回 true，并把事件写入 event；否则返回 false。
 */
bool popEvent(KeyEvent& event);

}  // namespace keyboard_matrix_10x10
