/*
 * 文件：storage_sd.h
 * 说明：声明 TF / MicroSD 存储模块接口。
 * 设计意图：把 SD 初始化、会话文件管理和日志追加入口统一收口。
 */

#pragma once

#include <Arduino.h>

namespace storage_sd {

void setup();
void tick(unsigned long now_ms);
bool isReady();

}  // namespace storage_sd
