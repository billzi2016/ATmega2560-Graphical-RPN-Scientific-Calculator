/*
 * 文件：keymap.cpp
 * 说明：实现 10x10 键盘矩阵到应用逻辑键的映射。
 */

#include "../include/keymap.h"

namespace keymap {

AppKey mapKey(uint8_t row, uint8_t col) {
  if (row == 0 && col == 2) return AppKey::kMinSearch;
  if (row == 0 && col == 3) return AppKey::kMaxSearch;
  if (row == 0 && col == 6) return AppKey::kWindowPage;
  if (row == 0 && col == 7) return AppKey::kZeroSearch;
  if (row == 0 && col == 8) return AppKey::kPanUp;
  if (row == 0 && col == 9) return AppKey::kDelete;
  if (row == 1 && col == 2) return AppKey::kPanLeft;
  if (row == 1 && col == 3) return AppKey::kOk;
  if (row == 1 && col == 4) return AppKey::kPanRight;
  if (row == 1 && col == 5) return AppKey::kBack;
  if (row == 1 && col == 6) return AppKey::kZoomIn;
  if (row == 1 && col == 7) return AppKey::kZoomOut;
  if (row == 1 && col == 8) return AppKey::kWindowReset;
  if (row == 1 && col == 9) return AppKey::kPanDown;

  if (row == 2 && col == 0) return AppKey::kDigit7;
  if (row == 2 && col == 1) return AppKey::kDigit8;
  if (row == 2 && col == 2) return AppKey::kDigit9;
  if (row == 2 && col == 3) return AppKey::kDivide;
  if (row == 3 && col == 0) return AppKey::kDigit4;
  if (row == 3 && col == 1) return AppKey::kDigit5;
  if (row == 3 && col == 2) return AppKey::kDigit6;
  if (row == 3 && col == 3) return AppKey::kMultiply;
  if (row == 4 && col == 0) return AppKey::kDigit1;
  if (row == 4 && col == 1) return AppKey::kDigit2;
  if (row == 4 && col == 2) return AppKey::kDigit3;
  if (row == 4 && col == 3) return AppKey::kSubtract;
  if (row == 5 && col == 0) return AppKey::kDigit0;
  if (row == 5 && col == 1) return AppKey::kDecimalPoint;
  if (row == 5 && col == 2) return AppKey::kToggleSign;
  if (row == 5 && col == 3) return AppKey::kAdd;
  if (row == 5 && col == 9) return AppKey::kEquals;

  if (row == 6 && col == 0) return AppKey::kEnter;
  if (row == 6 && col == 1) return AppKey::kSwap;
  if (row == 6 && col == 2) return AppKey::kDrop;
  if (row == 6 && col == 3) return AppKey::kDup;
  if (row == 6 && col == 4) return AppKey::kRollUp;
  if (row == 6 && col == 5) return AppKey::kRollDown;
  if (row == 6 && col == 6) return AppKey::kClearX;
  if (row == 6 && col == 7) return AppKey::kLastX;

  if (row == 9 && col == 3) return AppKey::kGraphMode;
  if (row == 9 && col == 4) return AppKey::kTextMode;
  if (row == 9 && col == 6) return AppKey::kFunctionEdit;
  if (row == 9 && col == 7) return AppKey::kTraceMode;

  return AppKey::kUnknown;
}

}  // namespace keymap
