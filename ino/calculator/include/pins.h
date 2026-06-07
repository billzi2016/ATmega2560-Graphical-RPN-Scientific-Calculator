/*
 * 文件：pins.h
 * 说明：集中定义 Arduino Mega 2560 方案下的全部引脚映射。
 * 设计意图：避免把引脚号散落到业务代码中，便于后续统一调整硬件接线。
 * 使用约束：
 * 1. 业务代码禁止直接写裸引脚号。
 * 2. 后续若硬件接线调整，只改本文件，不在多个模块里搜索替换。
 */

#pragma once

#include <Arduino.h>

namespace pinout {

// LCD2004 文本显示引脚。
// 采用标准 4-bit 模式，原因是资料成熟、接线清晰，且足够满足文本显示需求。
constexpr uint8_t kLcdRs = 42;
constexpr uint8_t kLcdE = 43;
constexpr uint8_t kLcdD4 = 44;
constexpr uint8_t kLcdD5 = 45;
constexpr uint8_t kLcdD6 = 46;
constexpr uint8_t kLcdD7 = 47;

// ST7920 图形显示引脚。
// 当前文档已确定使用 8-bit 并口模式，优先保证图形刷新直观和后续驱动实现空间。
constexpr uint8_t kGlcdRs = A0;
constexpr uint8_t kGlcdRw = A1;
constexpr uint8_t kGlcdE = A2;
constexpr uint8_t kGlcdRst = A3;
constexpr uint8_t kGlcdD0 = A4;
constexpr uint8_t kGlcdD1 = A5;
constexpr uint8_t kGlcdD2 = A6;
constexpr uint8_t kGlcdD3 = A7;
constexpr uint8_t kGlcdD4 = A8;
constexpr uint8_t kGlcdD5 = A9;
constexpr uint8_t kGlcdD6 = A10;
constexpr uint8_t kGlcdD7 = A11;

// 10x10 键盘矩阵引脚。
// 行线配置为输出，列线配置为输入并上拉，后续扫描逻辑默认采用“行低有效、按下读低”。
constexpr uint8_t kKeyboardRowPins[10] = {22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
constexpr uint8_t kKeyboardColPins[10] = {32, 33, 34, 35, 36, 37, 38, 39, 40, 41};

// TF / MicroSD SPI 引脚。
// 这里保留硬件 SPI 定义，后续无论直接调用 SD 库还是再封装，都应统一从这里取值。
constexpr uint8_t kSdCs = 53;
constexpr uint8_t kSdMosi = 51;
constexpr uint8_t kSdMiso = 50;
constexpr uint8_t kSdSck = 52;

// 预留与辅助功能引脚。
// 这些引脚当前阶段主要用于蜂鸣器、状态指示、卡检测和维护输入，后续可在不破坏主结构的前提下扩展。
constexpr uint8_t kBuzzer = 48;
constexpr uint8_t kStatusLed = 49;
constexpr uint8_t kSdDetect = A12;
constexpr uint8_t kMaintenanceDetect = A13;
constexpr uint8_t kDebugInput = A14;
constexpr uint8_t kSpare = A15;

// 串口资源说明。
// D0/D1 对应 Serial，优先保留给下载与调试；Mega2560 还具备 Serial1/2/3 作为后续扩展余量。
constexpr uint8_t kSerial0Rx = 0;
constexpr uint8_t kSerial0Tx = 1;

}  // namespace pinout
