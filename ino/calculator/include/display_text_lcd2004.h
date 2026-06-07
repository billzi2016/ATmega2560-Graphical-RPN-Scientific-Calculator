/*
 * 文件：display_text_lcd2004.h
 * 说明：声明 LCD2004 文本显示模块接口。
 * 设计意图：把文本屏的初始化与页面刷新和应用层分离。
 */

#pragma once

#include <Arduino.h>

#include "types.h"

namespace display_text_lcd2004 {

void setup();
void tick(unsigned long now_ms, const SystemStatus& status);
bool isReady();

}  // namespace display_text_lcd2004
