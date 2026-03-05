#include "cpu.h"

namespace fam {

namespace {

constexpr uint8_t kFlagC = 0x01;
constexpr uint8_t kFlagZ = 0x02;
constexpr uint8_t kFlagI = 0x04;
constexpr uint8_t kFlagD = 0x08;
constexpr uint8_t kFlagB = 0x10;
constexpr uint8_t kFlagU = 0x20;
constexpr uint8_t kFlagV = 0x40;
constexpr uint8_t kFlagN = 0x80;

}  // namespace

Cpu::Entry Cpu::table_[256];
bool Cpu::tableReady_ = false;

Cpu::Cpu(CpuBus* bus) : bus_(bus) {
  prepareTable();
}

void Cpu::prepareTable() {
  if (tableReady_) {
    return;
  }
