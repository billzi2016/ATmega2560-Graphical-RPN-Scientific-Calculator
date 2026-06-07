/*
 * 文件：config.h
 * 说明：集中定义工程基础配置项。
 * 设计意图：把后续可能频繁调整的参数收敛到同一处维护。
 * 使用约束：
 * 1. 可调参数优先放这里，而不是散落在业务实现里。
 * 2. 这里定义的是“默认工程参数”，不是最终定板值，后续可结合真实硬件测试调整。
 */

#pragma once

#include <Arduino.h>

namespace config {

// 键盘与寄存器相关基础规模定义。
// 这些常量决定了后续数组大小、扫描维度和寄存器数量，属于全局结构参数。
constexpr uint8_t kKeyboardRows = 10;
constexpr uint8_t kKeyboardCols = 10;
constexpr uint8_t kRpnStackDepth = 4;
constexpr uint8_t kMemoryRegisterCount = 6;

// 周期性任务时间参数。
// 键盘扫描与显示刷新拆分配置，是为了后续避免图形屏刷新阻塞输入响应。
constexpr unsigned long kKeyboardScanIntervalMs = 5;
constexpr unsigned long kDisplayRefreshIntervalMs = 33;
constexpr unsigned long kHeartbeatIntervalMs = 250;

// 缓冲区长度配置。
// 当前先按骨架阶段给出保守值，真实功能接入后再根据表达式长度、显示格式和日志路径需求调整。
constexpr size_t kInputBufferSize = 32;
constexpr size_t kFunctionBufferSize = 48;
constexpr size_t kDisplayLineBufferSize = 24;
constexpr size_t kHistoryPathBufferSize = 32;

// 存储相关默认命名配置。
// 日志文件采用顺延编号策略，因此目录和扩展名需要固定定义，避免多个模块各写一份。
constexpr char kLogDirectory[] = "/";
constexpr char kLogFileExtension[] = ".txt";

}  // namespace config
