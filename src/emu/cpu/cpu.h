#pragma once

#include <cstdint>

namespace fam {

// CPU 与外部世界交互的最小接口。
class CpuBus {
 public:
  virtual ~CpuBus() = default;
  virtual uint8_t read(uint16_t address) = 0;
  virtual void write(uint16_t address, uint8_t value) = 0;
  virtual void advance(uint32_t cpuCycles) = 0;
  virtual bool irqActive() const = 0;
  virtual bool takeNmi() = 0;
};

class Cpu {
 public:
  explicit Cpu(CpuBus* bus = nullptr);

  void attach(CpuBus* bus) { bus_ = bus; }
  void reset();
  void step();

  uint16_t pc() const { return pc_; }
  uint8_t a() const { return a_; }
  uint8_t x() const { return x_; }
  uint8_t y() const { return y_; }
  uint8_t sp() const { return sp_; }
  uint8_t status() const { return p_; }
