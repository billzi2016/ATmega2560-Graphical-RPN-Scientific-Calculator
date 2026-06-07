/*
 * 文件：display_graphics_st7920.h
 * 说明：声明 ST7920 图形显示模块接口。
 * 设计意图：把图形屏初始化、时序控制和页面刷新入口独立出来。
 */

#pragma once

#include <Arduino.h>

#include "types.h"

namespace display_graphics_st7920 {

// 图形页面缓冲。
// 当前阶段先不直接存整帧像素，而是先存页面语义数据，后续接 ST7920 并口驱动时再映射成实际绘图命令。
struct GraphicsPage {
  char title[17] = {};
  char mode_label[9] = {};
  char error_label[13] = {};
  char status_line[17] = {};
  char stack_x[17] = {};
  char stack_y[17] = {};
  char window_x[17] = {};
  char window_y[17] = {};
  char function_expression[config::kFunctionBufferSize] = {};
  char function_label[17] = {};
  char trace_value[17] = {};
  double x_min = -10.0;
  double x_max = 10.0;
  double y_min = -10.0;
  double y_max = 10.0;
  double trace_x = 0.0;
  double trace_y = 0.0;
  bool trace_active = false;
  bool sd_ready = false;
  bool keyboard_ready = false;
  bool text_ready = false;
  bool graphics_ready = false;
  unsigned long last_render_ms = 0;
};

/*
 * 函数：setup
 * 说明：初始化图形显示模块内部状态与页面缓冲。
 */
void setup();

/*
 * 函数：tick
 * 说明：按刷新周期更新当前图形页面语义数据。
 */
void tick(unsigned long now_ms, const SystemStatus& status);

/*
 * 函数：isReady
 * 说明：返回图形显示逻辑是否已经初始化完成。
 */
bool isReady();

/*
 * 函数：page
 * 说明：返回当前图形页面缓冲只读引用。
 */
const GraphicsPage& page();

}  // namespace display_graphics_st7920
