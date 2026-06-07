/*
 * 文件：keyboard_matrix_10x10.h
 * 说明：声明 10x10 直连矩阵键盘扫描模块接口。
 * 设计意图：先把键盘硬件初始化、扫描调度和状态缓存从应用层拆出来。
 */

#pragma once

#include <Arduino.h>

#include "config.h"

namespace keyboard_matrix_10x10 {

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

}  // namespace keyboard_matrix_10x10
