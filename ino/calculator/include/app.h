/*
 * 文件：app.h
 * 说明：声明应用层入口与系统状态访问接口。
 * 设计意图：让 .ino 入口与后续业务模块通过稳定接口衔接。
 */

#pragma once

#include "types.h"

namespace app {

/*
 * 函数：setup
 * 说明：执行应用级初始化。
 * 输入：无
 * 输出：无
 * 返回：无
 * 说明补充：后续会在这里串起显示、键盘、存储、计算核心和自检模块。
 */
void setup();

/*
 * 函数：loop
 * 说明：执行应用主循环。
 * 输入：无
 * 输出：无
 * 返回：无
 * 说明补充：后续会在这里组织周期性任务调度，而不是把任务直接堆在 .ino 文件中。
 */
void loop();

/*
 * 函数：status
 * 说明：返回系统状态只读引用，供其他模块或调试输出查看当前状态。
 * 输入：无
 * 输出：系统状态引用
 * 返回：const SystemStatus&
 * 边界：调用方不得修改返回对象内容。
 */
const SystemStatus& status();

}  // namespace app
