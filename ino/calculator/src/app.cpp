/*
 * 文件：app.cpp
 * 说明：应用主入口的最小骨架实现。
 * 设计意图：先建立系统启动与周期调度框架，后续再逐步接入键盘、显示、存储和计算核心。
 * 当前阶段边界：
 * 1. 这里只完成最基础的系统状态与 GPIO 初始化。
 * 2. 显示、存储、计算逻辑暂未真正接入，因此相关状态先保留为“未完成”。
 * 3. 这样做是为了先把骨架站稳，再逐模块接功能，避免一次把太多未验证逻辑混在一起。
 */

#include "../include/app.h"

#include "../include/calculator_core.h"
#include "../include/config.h"
#include "../include/diagnostics.h"
#include "../include/display_graphics_st7920.h"
#include "../include/display_manager.h"
#include "../include/display_text_lcd2004.h"
#include "../include/keyboard_matrix_10x10.h"
#include "../include/pins.h"
#include "../include/storage_sd.h"

namespace app {
namespace {

// 全局系统状态。
// 当前作为应用层最小单例状态存在，后续若状态复杂度提升，可再拆分为更明确的状态对象。
SystemStatus g_status;

/*
 * 函数：initializeReservedPins
 * 说明：初始化预留和辅助功能引脚。
 * 为什么这样做：
 * 1. 预留引脚虽然暂时未全部投入业务，但上电后仍应进入明确状态，避免悬空或误动作。
 * 2. 蜂鸣器和状态灯先给出安全默认电平，减少上电瞬间异常输出的风险。
 */
void initializeReservedPins() {
  pinMode(pinout::kBuzzer, OUTPUT);
  digitalWrite(pinout::kBuzzer, LOW);

  pinMode(pinout::kStatusLed, OUTPUT);
  digitalWrite(pinout::kStatusLed, LOW);

  // 检测类输入先统一开启内部上拉，后续再根据实际硬件电路调整是否改为外部上拉方案。
  pinMode(pinout::kSdDetect, INPUT_PULLUP);
  pinMode(pinout::kMaintenanceDetect, INPUT_PULLUP);
  pinMode(pinout::kDebugInput, INPUT_PULLUP);
  pinMode(pinout::kSpare, INPUT_PULLUP);
}

/*
 * 函数：initializeKeyboardPins
 * 说明：初始化 10x10 键盘矩阵的行列引脚。
 * 为什么这样做：
 * 1. 行线初始化为输出高电平，是为了默认“不激活任何一行”。
 * 2. 列线初始化为输入上拉，是为了后续扫描时能稳定读到默认高电平。
 * 3. 这里只做硬件层预处理，不在此处执行真正的按键扫描。
 */
void initializeKeyboardPins() {
  for (uint8_t row_pin : pinout::kKeyboardRowPins) {
    pinMode(row_pin, OUTPUT);
    // 行线默认拉高，避免上电后误判为某一行被激活。
    digitalWrite(row_pin, HIGH);
  }

  for (uint8_t col_pin : pinout::kKeyboardColPins) {
    // 列线使用上拉输入，配合后续“按下读低”的矩阵扫描逻辑。
    pinMode(col_pin, INPUT_PULLUP);
  }

  g_status.keyboard_ready = true;
}

/*
 * 函数：initializePeripheralStatus
 * 说明：初始化当前阶段尚未接入真实驱动的外设状态。
 * 为什么这样做：
 * 1. 当前骨架阶段还没有实际初始化 LCD、ST7920、SD。
 * 2. 明确标记为未完成，比假装初始化成功更安全，后续调试时也更容易定位。
 */
void initializePeripheralStatus() {
  // 当前阶段由各模块自行维护 ready 状态，这里统一把结果同步到应用层状态。
  g_status.text_display_ready = display_text_lcd2004::isReady();
  g_status.graphics_display_ready = display_graphics_st7920::isReady();
  g_status.sd_ready = storage_sd::isReady();
  g_status.last_error = ErrorCode::kOk;

  if (!g_status.text_display_ready || !g_status.graphics_display_ready || !g_status.sd_ready) {
    g_status.last_error = ErrorCode::kNotImplemented;
  }
}

/*
 * 函数：initializeModules
 * 说明：初始化已拆分出的功能模块骨架。
 * 为什么这样做：
 * 1. 应用层只负责调度顺序，不直接写每个模块内部细节。
 * 2. 后续新增模块时，只需要在这里接入初始化和周期入口。
 */
void initializeModules() {
  calculator_core::setup();
  keyboard_matrix_10x10::setup();
  display_manager::setup();
  storage_sd::setup();
  diagnostics::setup();
}

/*
 * 函数：tickModules
 * 说明：按统一顺序轮询各模块。
 * 为什么这样做：
 * 1. 键盘先扫，再给显示和业务层用，是更自然的事件流方向。
 * 2. 显示与诊断都放在后面，避免它们抢占输入初始化路径。
 */
void tickModules(unsigned long now_ms) {
  keyboard_matrix_10x10::tick(now_ms);
  calculator_core::tick(now_ms);
  storage_sd::tick(now_ms);
  display_manager::tick(now_ms, g_status);
  diagnostics::tick(now_ms, g_status);
}

/*
 * 函数：refreshSystemStatus
 * 说明：把各模块状态回填到应用层总状态。
 * 为什么这样做：
 * 1. 业务层和显示层通常只关心一份统一状态，而不是分别询问每个模块。
 * 2. 后续如果要做状态页或串口诊断，这个总状态会更好用。
 */
void refreshSystemStatus() {
  g_status.keyboard_ready = keyboard_matrix_10x10::isReady();
  g_status.text_display_ready = display_text_lcd2004::isReady();
  g_status.graphics_display_ready = display_graphics_st7920::isReady();
  g_status.sd_ready = storage_sd::isReady();
}

/*
 * 函数：updateHeartbeat
 * 说明：周期性翻转状态灯，作为最小运行心跳。
 * 为什么这样做：
 * 1. 在显示和串口调试都还没接起来时，心跳灯是最便宜的“系统还活着”信号。
 * 2. 后续即使系统复杂了，这个机制仍然可保留为基础维护手段。
 */
void updateHeartbeat() {
  static unsigned long last_toggle_ms = 0;
  static bool led_on = false;
  const unsigned long now = millis();

  if (now - last_toggle_ms < config::kHeartbeatIntervalMs) {
    return;
  }

  last_toggle_ms = now;
  led_on = !led_on;
  digitalWrite(pinout::kStatusLed, led_on ? HIGH : LOW);
}

}  // namespace

void setup() {
  // 初始化顺序先从“不会依赖其他模块的底层引脚”开始，避免后续外设接入时互相覆盖状态。
  initializeReservedPins();
  initializeKeyboardPins();
  initializeModules();
  initializePeripheralStatus();
  refreshSystemStatus();
  diagnostics::reportStartupStatus(g_status);
}

void loop() {
  // 当前阶段先只保留最基础的活性指示，后续在这里补键盘扫描、界面刷新和存储轮询。
  const unsigned long now = millis();
  tickModules(now);
  refreshSystemStatus();
  updateHeartbeat();
}

const SystemStatus& status() {
  // 返回只读引用，避免调用方随意篡改应用层状态。
  return g_status;
}

}  // namespace app
