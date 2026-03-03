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

 private:
  enum AddrMode : uint8_t {
    kImp, kAcc, kImm, kZp, kZpX, kZpY, kAbs, kAbsX, kAbsY,
    kIndX, kIndY, kRel, kInd
  };

  enum OpCode : uint8_t {
    kNop, kLda, kLdx, kLdy, kSta, kStx, kSty, kTax, kTay, kTxa, kTya,
    kTsx, kTxs, kAdc, kSbc, kAnd, kOra, kEor, kCmp, kCpx, kCpy, kBit,
    kAsl, kLsr, kRol, kRor, kInc, kDec, kInx, kIny, kDex, kDey,
    kClc, kSec, kCli, kSei, kClv, kCld, kSed,
    kBcc, kBcs, kBeq, kBne, kBmi, kBpl, kBvc, kBvs,
    kPha, kPhp, kPla, kPlp, kJmp, kJsr, kRts, kRti, kBrk,
    kLax, kSax, kDcp, kIsc, kSlo, kRla, kSre, kRra,
    kAnc, kAlr, kArr, kSbx
  };

  struct Entry {
    uint8_t op;
    uint8_t mode;
    uint8_t cycles;
    bool pageCross;
  };

  static void prepareTable();
  static Entry table_[256];
  static bool tableReady_;

  uint8_t fetchByte();
  uint16_t fetchWord();
  uint16_t readWord(uint16_t address);
  uint16_t readZeroPageWord(uint8_t base);
  void pushByte(uint8_t value);
  uint8_t popByte();

  void setFlag(uint8_t flag, bool on);
  void setZeroNeg(uint8_t value);
  void doAdc(uint8_t value);
  void doCompare(uint8_t reg, uint8_t value);
  void doBranch(bool taken, int8_t offset, uint32_t& cycles);
  void doInterrupt(uint16_t vector);

  CpuBus* bus_ = nullptr;
  uint8_t a_ = 0;
  uint8_t x_ = 0;
  uint8_t y_ = 0;
  uint8_t sp_ = 0xFD;
  uint8_t p_ = 0x24;
  uint16_t pc_ = 0;
};

}  // namespace fam
