/*
 * 文件：keymap.h
 * 说明：声明键盘矩阵到应用逻辑键的映射接口。
 * 设计意图：把物理行列和业务按键语义分离，避免 app.cpp 直接堆满 row/col 判断。
 */

#pragma once

#include <Arduino.h>

namespace keymap {

enum class AppKey : uint8_t {
  kUnknown = 0,
  kDigit0,
  kDigit1,
  kDigit2,
  kDigit3,
  kDigit4,
  kDigit5,
  kDigit6,
  kDigit7,
  kDigit8,
  kDigit9,
  kDecimalPoint,
  kToggleSign,
  kAdd,
  kSubtract,
  kMultiply,
  kDivide,
  kEnter,
  kDrop,
  kDup,
  kSwap,
  kRollUp,
  kRollDown,
  kClearX,
  kLastX,
  kEquals,
  kGraphMode,
  kTextMode,
  kFunctionEdit,
  kTraceMode,
  kWindowPage,
  kZeroSearch,
  kMinSearch,
  kMaxSearch,
  kOk,
  kBack,
  kDelete,
  kPanLeft,
  kPanRight,
  kPanUp,
  kPanDown,
  kZoomIn,
  kZoomOut,
  kWindowReset,
};

AppKey mapKey(uint8_t row, uint8_t col);

}  // namespace keymap
