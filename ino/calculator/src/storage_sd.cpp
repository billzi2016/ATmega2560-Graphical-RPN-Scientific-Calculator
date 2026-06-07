/*
 * 文件：storage_sd.cpp
 * 说明：TF / MicroSD 存储模块的最小骨架实现。
 * 设计意图：先把初始化、轮询和可用状态接口固定下来，后续再补实际文件系统逻辑。
 */

#include "../include/storage_sd.h"

namespace storage_sd {
namespace {

bool g_ready = false;

}  // namespace

void setup() {
  // 当前阶段尚未接入 SD 库和卡检测逻辑，因此先标记为未就绪。
  g_ready = false;
}

void tick(unsigned long now_ms) {
  (void)now_ms;
}

bool isReady() {
  return g_ready;
}

}  // namespace storage_sd
