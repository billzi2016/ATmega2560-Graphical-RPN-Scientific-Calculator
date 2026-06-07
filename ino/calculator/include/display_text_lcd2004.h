/*
 * 文件：display_text_lcd2004.h
 * 说明：声明 LCD2004 文本显示模块接口。
 * 设计意图：把文本屏的初始化与页面刷新和应用层分离。
 */

#pragma once

#include <Arduino.h>

#include "types.h"

namespace display_text_lcd2004 {

// LCD2004 页面缓冲。
// 每行固定 20 个可显示字符，再加结尾 '\0' 方便后续直接交给字符串接口。
struct PageBuffer {
  char lines[4][21] = {};
  unsigned long last_render_ms = 0;
};

/*
 * 函数：setup
 * 说明：初始化文本显示模块内部状态与页面缓冲。
 */
void setup();

/*
 * 函数：tick
 * 说明：按刷新周期更新当前页面缓冲内容。
 */
void tick(unsigned long now_ms, const SystemStatus& status);

/*
 * 函数：isReady
 * 说明：返回文本显示逻辑是否已经初始化完成。
 */
bool isReady();

/*
 * 函数：pageBuffer
 * 说明：返回当前页面缓冲只读引用。
 */
const PageBuffer& pageBuffer();

}  // namespace display_text_lcd2004
