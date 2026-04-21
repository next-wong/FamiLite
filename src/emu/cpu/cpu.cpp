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

  for (int i = 0; i < 256; ++i) {
    table_[i] = {static_cast<uint8_t>(kNop), static_cast<uint8_t>(kImp), 2,
                 false};
  }

  auto put = [](uint8_t code, OpCode op, AddrMode mode, uint8_t cycles,
                bool pageCross = false) {
    table_[code] = {static_cast<uint8_t>(op), static_cast<uint8_t>(mode),
                    cycles, pageCross};
  };

  // 官方指令集
  put(0x00, kBrk, kImp, 7);
  put(0x01, kOra, kIndX, 6);
  put(0x05, kOra, kZp, 3);
  put(0x06, kAsl, kZp, 5);
  put(0x08, kPhp, kImp, 3);
  put(0x09, kOra, kImm, 2);
  put(0x0A, kAsl, kAcc, 2);
  put(0x0D, kOra, kAbs, 4);
  put(0x0E, kAsl, kAbs, 6);
  put(0x10, kBpl, kRel, 2);
  put(0x11, kOra, kIndY, 5, true);
  put(0x15, kOra, kZpX, 4);
  put(0x16, kAsl, kZpX, 6);
  put(0x18, kClc, kImp, 2);
  put(0x19, kOra, kAbsY, 4, true);
  put(0x1D, kOra, kAbsX, 4, true);
  put(0x1E, kAsl, kAbsX, 7);

  put(0x20, kJsr, kAbs, 6);
  put(0x21, kAnd, kIndX, 6);
  put(0x24, kBit, kZp, 3);
  put(0x25, kAnd, kZp, 3);
  put(0x26, kRol, kZp, 5);
  put(0x28, kPlp, kImp, 4);
  put(0x29, kAnd, kImm, 2);
  put(0x2A, kRol, kAcc, 2);
  put(0x2C, kBit, kAbs, 4);
  put(0x2D, kAnd, kAbs, 4);
  put(0x2E, kRol, kAbs, 6);
  put(0x30, kBmi, kRel, 2);
  put(0x31, kAnd, kIndY, 5, true);
  put(0x35, kAnd, kZpX, 4);
  put(0x36, kRol, kZpX, 6);
  put(0x38, kSec, kImp, 2);
  put(0x39, kAnd, kAbsY, 4, true);
  put(0x3D, kAnd, kAbsX, 4, true);
  put(0x3E, kRol, kAbsX, 7);

  put(0x40, kRti, kImp, 6);
  put(0x41, kEor, kIndX, 6);
  put(0x45, kEor, kZp, 3);
  put(0x46, kLsr, kZp, 5);
  put(0x48, kPha, kImp, 3);
  put(0x49, kEor, kImm, 2);
  put(0x4A, kLsr, kAcc, 2);
  put(0x4C, kJmp, kAbs, 3);
  put(0x4D, kEor, kAbs, 4);
  put(0x4E, kLsr, kAbs, 6);
  put(0x50, kBvc, kRel, 2);
  put(0x51, kEor, kIndY, 5, true);
  put(0x55, kEor, kZpX, 4);
  put(0x56, kLsr, kZpX, 6);
  put(0x58, kCli, kImp, 2);
  put(0x59, kEor, kAbsY, 4, true);
  put(0x5D, kEor, kAbsX, 4, true);
  put(0x5E, kLsr, kAbsX, 7);

  put(0x60, kRts, kImp, 6);
  put(0x61, kAdc, kIndX, 6);
  put(0x65, kAdc, kZp, 3);
  put(0x66, kRor, kZp, 5);
  put(0x68, kPla, kImp, 4);
  put(0x69, kAdc, kImm, 2);
  put(0x6A, kRor, kAcc, 2);
  put(0x6C, kJmp, kInd, 5);
  put(0x6D, kAdc, kAbs, 4);
  put(0x6E, kRor, kAbs, 6);
  put(0x70, kBvs, kRel, 2);
  put(0x71, kAdc, kIndY, 5, true);
  put(0x75, kAdc, kZpX, 4);
  put(0x76, kRor, kZpX, 6);
  put(0x78, kSei, kImp, 2);
  put(0x79, kAdc, kAbsY, 4, true);
  put(0x7D, kAdc, kAbsX, 4, true);
  put(0x7E, kRor, kAbsX, 7);

  put(0x81, kSta, kIndX, 6);
  put(0x84, kSty, kZp, 3);
  put(0x85, kSta, kZp, 3);
  put(0x86, kStx, kZp, 3);
  put(0x88, kDey, kImp, 2);
  put(0x8A, kTxa, kImp, 2);
  put(0x8C, kSty, kAbs, 4);
  put(0x8D, kSta, kAbs, 4);
  put(0x8E, kStx, kAbs, 4);
  put(0x90, kBcc, kRel, 2);
  put(0x91, kSta, kIndY, 6);
  put(0x94, kSty, kZpX, 4);
  put(0x95, kSta, kZpX, 4);
  put(0x96, kStx, kZpY, 4);
  put(0x98, kTya, kImp, 2);
  put(0x99, kSta, kAbsY, 5);
  put(0x9A, kTxs, kImp, 2);
  put(0x9D, kSta, kAbsX, 5);

  put(0xA0, kLdy, kImm, 2);
  put(0xA1, kLda, kIndX, 6);
  put(0xA2, kLdx, kImm, 2);
  put(0xA4, kLdy, kZp, 3);
  put(0xA5, kLda, kZp, 3);
  put(0xA6, kLdx, kZp, 3);
  put(0xA8, kTay, kImp, 2);
  put(0xA9, kLda, kImm, 2);
  put(0xAA, kTax, kImp, 2);
  put(0xAC, kLdy, kAbs, 4);
  put(0xAD, kLda, kAbs, 4);
  put(0xAE, kLdx, kAbs, 4);
  put(0xB0, kBcs, kRel, 2);
  put(0xB1, kLda, kIndY, 5, true);
  put(0xB4, kLdy, kZpX, 4);
  put(0xB5, kLda, kZpX, 4);
  put(0xB6, kLdx, kZpY, 4);
  put(0xB8, kClv, kImp, 2);
  put(0xB9, kLda, kAbsY, 4, true);
  put(0xBA, kTsx, kImp, 2);
  put(0xBC, kLdy, kAbsX, 4, true);
  put(0xBD, kLda, kAbsX, 4, true);
  put(0xBE, kLdx, kAbsY, 4, true);

  put(0xC0, kCpy, kImm, 2);
  put(0xC1, kCmp, kIndX, 6);
  put(0xC4, kCpy, kZp, 3);
  put(0xC5, kCmp, kZp, 3);
  put(0xC6, kDec, kZp, 5);
  put(0xC8, kIny, kImp, 2);
  put(0xC9, kCmp, kImm, 2);
  put(0xCA, kDex, kImp, 2);
  put(0xCC, kCpy, kAbs, 4);
  put(0xCD, kCmp, kAbs, 4);
  put(0xCE, kDec, kAbs, 6);
  put(0xD0, kBne, kRel, 2);
  put(0xD1, kCmp, kIndY, 5, true);
  put(0xD5, kCmp, kZpX, 4);
  put(0xD6, kDec, kZpX, 6);
  put(0xD8, kCld, kImp, 2);
  put(0xD9, kCmp, kAbsY, 4, true);
  put(0xDD, kCmp, kAbsX, 4, true);
  put(0xDE, kDec, kAbsX, 7);

  put(0xE0, kCpx, kImm, 2);
  put(0xE1, kSbc, kIndX, 6);
  put(0xE4, kCpx, kZp, 3);
  put(0xE5, kSbc, kZp, 3);
  put(0xE6, kInc, kZp, 5);
  put(0xE8, kInx, kImp, 2);
  put(0xE9, kSbc, kImm, 2);
  put(0xEA, kNop, kImp, 2);
  put(0xEB, kSbc, kImm, 2);
  put(0xEC, kCpx, kAbs, 4);
  put(0xED, kSbc, kAbs, 4);
  put(0xEE, kInc, kAbs, 6);
  put(0xF0, kBeq, kRel, 2);
  put(0xF1, kSbc, kIndY, 5, true);
  put(0xF5, kSbc, kZpX, 4);
  put(0xF6, kInc, kZpX, 6);
  put(0xF8, kSed, kImp, 2);
  put(0xF9, kSbc, kAbsY, 4, true);
  put(0xFD, kSbc, kAbsX, 4, true);
  put(0xFE, kInc, kAbsX, 7);

  // 常见非官方指令
  put(0x03, kSlo, kIndX, 8);
  put(0x07, kSlo, kZp, 5);
  put(0x0F, kSlo, kAbs, 6);
  put(0x13, kSlo, kIndY, 8);
  put(0x17, kSlo, kZpX, 6);
  put(0x1B, kSlo, kAbsY, 7);
  put(0x1F, kSlo, kAbsX, 7);

  put(0x23, kRla, kIndX, 8);
  put(0x27, kRla, kZp, 5);
  put(0x2F, kRla, kAbs, 6);
  put(0x33, kRla, kIndY, 8);
  put(0x37, kRla, kZpX, 6);
  put(0x3B, kRla, kAbsY, 7);
  put(0x3F, kRla, kAbsX, 7);

  put(0x43, kSre, kIndX, 8);
  put(0x47, kSre, kZp, 5);
  put(0x4F, kSre, kAbs, 6);
  put(0x53, kSre, kIndY, 8);
  put(0x57, kSre, kZpX, 6);
  put(0x5B, kSre, kAbsY, 7);
  put(0x5F, kSre, kAbsX, 7);

  put(0x63, kRra, kIndX, 8);
  put(0x67, kRra, kZp, 5);
  put(0x6F, kRra, kAbs, 6);
  put(0x73, kRra, kIndY, 8);
  put(0x77, kRra, kZpX, 6);
  put(0x7B, kRra, kAbsY, 7);
  put(0x7F, kRra, kAbsX, 7);

  put(0x83, kSax, kIndX, 6);
  put(0x87, kSax, kZp, 3);
  put(0x8F, kSax, kAbs, 4);
  put(0x97, kSax, kZpY, 4);

  put(0xA3, kLax, kIndX, 6);
  put(0xA7, kLax, kZp, 3);
  put(0xAB, kLax, kImm, 2);
  put(0xAF, kLax, kAbs, 4);
  put(0xB3, kLax, kIndY, 5, true);
  put(0xB7, kLax, kZpY, 4);
  put(0xBF, kLax, kAbsY, 4, true);

  put(0xC3, kDcp, kIndX, 8);
  put(0xC7, kDcp, kZp, 5);
  put(0xCF, kDcp, kAbs, 6);
  put(0xD3, kDcp, kIndY, 8);
  put(0xD7, kDcp, kZpX, 6);
  put(0xDB, kDcp, kAbsY, 7);
  put(0xDF, kDcp, kAbsX, 7);

  put(0xE3, kIsc, kIndX, 8);
  put(0xE7, kIsc, kZp, 5);
  put(0xEF, kIsc, kAbs, 6);
  put(0xF3, kIsc, kIndY, 8);
  put(0xF7, kIsc, kZpX, 6);
  put(0xFB, kIsc, kAbsY, 7);
  put(0xFF, kIsc, kAbsX, 7);

  put(0x0B, kAnc, kImm, 2);
  put(0x2B, kAnc, kImm, 2);
  put(0x4B, kAlr, kImm, 2);
  put(0x6B, kArr, kImm, 2);
  put(0xCB, kSbx, kImm, 2);

  // 非官方 NOP 变体
  put(0x1A, kNop, kImp, 2);
  put(0x3A, kNop, kImp, 2);
  put(0x5A, kNop, kImp, 2);
  put(0x7A, kNop, kImp, 2);
  put(0xDA, kNop, kImp, 2);
  put(0xFA, kNop, kImp, 2);
  put(0x80, kNop, kImm, 2);
  put(0x82, kNop, kImm, 2);
  put(0x89, kNop, kImm, 2);
  put(0xC2, kNop, kImm, 2);
  put(0xE2, kNop, kImm, 2);
  put(0x04, kNop, kZp, 3);
  put(0x44, kNop, kZp, 3);
  put(0x64, kNop, kZp, 3);
  put(0x14, kNop, kZpX, 4);
  put(0x34, kNop, kZpX, 4);
  put(0x54, kNop, kZpX, 4);
  put(0x74, kNop, kZpX, 4);
  put(0xD4, kNop, kZpX, 4);
  put(0xF4, kNop, kZpX, 4);
  put(0x0C, kNop, kAbs, 4);
  put(0x1C, kNop, kAbsX, 4, true);
  put(0x3C, kNop, kAbsX, 4, true);
  put(0x5C, kNop, kAbsX, 4, true);
  put(0x7C, kNop, kAbsX, 4, true);
  put(0xDC, kNop, kAbsX, 4, true);
  put(0xFC, kNop, kAbsX, 4, true);
  put(0x9C, kNop, kAbsX, 5);
  put(0x9E, kNop, kAbsY, 5);
  put(0x8B, kNop, kImm, 2);
  put(0x93, kNop, kIndY, 6);
  put(0x9B, kNop, kAbsY, 5);
  put(0x9F, kNop, kAbsY, 5);
  put(0xBB, kNop, kAbsY, 4, true);

  tableReady_ = true;
}

uint8_t Cpu::fetchByte() {
  return bus_->read(pc_++);
}

uint16_t Cpu::fetchWord() {
  uint16_t lo = fetchByte();
  uint16_t hi = fetchByte();
  return static_cast<uint16_t>(lo | (hi << 8));
}

uint16_t Cpu::readWord(uint16_t address) {
  uint16_t lo = bus_->read(address);
  uint16_t hi = bus_->read(static_cast<uint16_t>(address + 1));
  return static_cast<uint16_t>(lo | (hi << 8));
}

uint16_t Cpu::readZeroPageWord(uint8_t base) {
  uint16_t lo = bus_->read(base);
  uint16_t hi = bus_->read(static_cast<uint8_t>(base + 1));
  return static_cast<uint16_t>(lo | (hi << 8));
}

void Cpu::pushByte(uint8_t value) {
  bus_->write(static_cast<uint16_t>(0x0100 | sp_), value);
  --sp_;
}

uint8_t Cpu::popByte() {
  ++sp_;
  return bus_->read(static_cast<uint16_t>(0x0100 | sp_));
}

void Cpu::setFlag(uint8_t flag, bool on) {
  if (on) {
    p_ |= flag;
  } else {
    p_ &= static_cast<uint8_t>(~flag);
  }
}

void Cpu::setZeroNeg(uint8_t value) {
  p_ &= static_cast<uint8_t>(~(kFlagZ | kFlagN));
  if (value == 0) {
    p_ |= kFlagZ;
  }
  p_ |= static_cast<uint8_t>(value & kFlagN);
}

void Cpu::doAdc(uint8_t value) {
  uint16_t sum = static_cast<uint16_t>(a_) + value + ((p_ & kFlagC) ? 1 : 0);
  uint8_t result = static_cast<uint8_t>(sum);
  bool overflow = ((~(a_ ^ value) & (a_ ^ result)) & 0x80) != 0;
  setFlag(kFlagC, sum > 0xFF);
  setFlag(kFlagV, overflow);
  a_ = result;
  setZeroNeg(a_);
}

void Cpu::doCompare(uint8_t reg, uint8_t value) {
  setFlag(kFlagC, reg >= value);
  setZeroNeg(static_cast<uint8_t>(reg - value));
}

void Cpu::doBranch(bool taken, int8_t offset, uint32_t& cycles) {
  if (!taken) {
    return;
  }
  ++cycles;
  uint16_t target = static_cast<uint16_t>(pc_ + offset);
  if ((target & 0xFF00) != (pc_ & 0xFF00)) {
    ++cycles;
  }
  pc_ = target;
}

void Cpu::doInterrupt(uint16_t vector) {
  pushByte(static_cast<uint8_t>(pc_ >> 8));
  pushByte(static_cast<uint8_t>(pc_ & 0xFF));
  pushByte(static_cast<uint8_t>((p_ | kFlagU) & ~kFlagB));
  setFlag(kFlagI, true);
  pc_ = readWord(vector);
  bus_->advance(7);
}

void Cpu::reset() {
  a_ = 0;
  x_ = 0;
  y_ = 0;
  sp_ = 0xFD;
  p_ = static_cast<uint8_t>(kFlagI | kFlagU);
  pc_ = bus_ ? readWord(0xFFFC) : 0;
  if (bus_) {
    bus_->advance(7);
  }
}

void Cpu::step() {
  if (!bus_) {
    return;
  }
  prepareTable();

  if (bus_->takeNmi()) {
    doInterrupt(0xFFFA);
    return;
  }
  if (!(p_ & kFlagI) && bus_->irqActive()) {
    doInterrupt(0xFFFE);
    return;
  }

  const uint8_t opcode = fetchByte();
  const Entry in = table_[opcode];
  uint32_t cycles = in.cycles;
  uint16_t addr = 0;
  int8_t rel = 0;
  bool crossed = false;

  switch (in.mode) {
    case kImp:
    case kAcc:
      break;
    case kImm:
      addr = pc_++;
      break;
    case kZp:
      addr = fetchByte();
      break;
    case kZpX:
      addr = static_cast<uint16_t>((fetchByte() + x_) & 0xFF);
      break;
    case kZpY:
      addr = static_cast<uint16_t>((fetchByte() + y_) & 0xFF);
      break;
    case kAbs:
      addr = fetchWord();
      break;
    case kAbsX: {
      uint16_t base = fetchWord();
      addr = static_cast<uint16_t>(base + x_);
      crossed = (base & 0xFF00) != (addr & 0xFF00);
      break;
    }
    case kAbsY: {
      uint16_t base = fetchWord();
      addr = static_cast<uint16_t>(base + y_);
      crossed = (base & 0xFF00) != (addr & 0xFF00);
      break;
    }
    case kIndX: {
      uint8_t zp = static_cast<uint8_t>(fetchByte() + x_);
      addr = readZeroPageWord(zp);
      break;
    }
    case kIndY: {
      uint16_t base = readZeroPageWord(fetchByte());
      addr = static_cast<uint16_t>(base + y_);
      crossed = (base & 0xFF00) != (addr & 0xFF00);
      break;
    }
    case kRel:
      rel = static_cast<int8_t>(fetchByte());
      break;
    case kInd:
      addr = fetchWord();
      break;
  }

  if (in.pageCross && crossed) {
    ++cycles;
  }

  switch (in.op) {
    case kNop:
      break;

    // 读取类
    case kLda: {
      uint8_t v = bus_->read(addr);
      a_ = v;
      setZeroNeg(a_);
      break;
    }
    case kLdx: {
      uint8_t v = bus_->read(addr);
      x_ = v;
      setZeroNeg(x_);
      break;
    }
    case kLdy: {
      uint8_t v = bus_->read(addr);
      y_ = v;
      setZeroNeg(y_);
      break;
    }
    case kLax: {
      uint8_t v = bus_->read(addr);
      a_ = v;
      x_ = v;
      setZeroNeg(v);
      break;
    }
    case kOra: {
      uint8_t v = bus_->read(addr);
      a_ |= v;
      setZeroNeg(a_);
      break;
    }
    case kAnd: {
      uint8_t v = bus_->read(addr);
      a_ &= v;
      setZeroNeg(a_);
      break;
    }
    case kEor: {
      uint8_t v = bus_->read(addr);
      a_ ^= v;
      setZeroNeg(a_);
      break;
    }
    case kAdc:
      doAdc(bus_->read(addr));
      break;
    case kSbc:
      doAdc(static_cast<uint8_t>(~bus_->read(addr)));
      break;
    case kCmp:
      doCompare(a_, bus_->read(addr));
      break;
    case kCpx:
      doCompare(x_, bus_->read(addr));
      break;
    case kCpy:
      doCompare(y_, bus_->read(addr));
      break;
    case kBit: {
      uint8_t v = bus_->read(addr);
      setFlag(kFlagZ, (a_ & v) == 0);
      setFlag(kFlagV, (v & 0x40) != 0);
      setFlag(kFlagN, (v & 0x80) != 0);
      break;
    }

    // 写入类
    case kSta:
      bus_->write(addr, a_);
      break;
    case kStx:
      bus_->write(addr, x_);
      break;
    case kSty:
      bus_->write(addr, y_);
      break;
    case kSax:
      bus_->write(addr, static_cast<uint8_t>(a_ & x_));
      break;

    // 移位与增减
    case kAsl:
    case kLsr:
    case kRol:
    case kRor:
    case kInc:
    case kDec: {
      uint8_t v;
      if (in.mode == kAcc) {
        v = a_;
      } else {
        v = bus_->read(addr);
      }

      switch (in.op) {
        case kAsl:
          setFlag(kFlagC, (v & 0x80) != 0);
          v = static_cast<uint8_t>(v << 1);
          break;
        case kLsr:
          setFlag(kFlagC, (v & 0x01) != 0);
          v = static_cast<uint8_t>(v >> 1);
          break;
        case kRol: {
          uint8_t carryIn = (p_ & kFlagC) ? 1 : 0;
          setFlag(kFlagC, (v & 0x80) != 0);
          v = static_cast<uint8_t>((v << 1) | carryIn);
          break;
        }
        case kRor: {
          uint8_t carryIn = (p_ & kFlagC) ? 0x80 : 0;
          setFlag(kFlagC, (v & 0x01) != 0);
          v = static_cast<uint8_t>((v >> 1) | carryIn);
          break;
        }
        case kInc:
          v = static_cast<uint8_t>(v + 1);
          break;
        case kDec:
          v = static_cast<uint8_t>(v - 1);
          break;
        default:
          break;
      }

      setZeroNeg(v);
      if (in.mode == kAcc) {
        a_ = v;
      } else {
        bus_->write(addr, v);
      }
      break;
    }
    case kInx:
      x_ = static_cast<uint8_t>(x_ + 1);
      setZeroNeg(x_);
      break;
    case kIny:
      y_ = static_cast<uint8_t>(y_ + 1);
      setZeroNeg(y_);
      break;
    case kDex:
      x_ = static_cast<uint8_t>(x_ - 1);
      setZeroNeg(x_);
      break;
    case kDey:
      y_ = static_cast<uint8_t>(y_ - 1);
      setZeroNeg(y_);
      break;

    // 寄存器传送
    case kTax:
      x_ = a_;
      setZeroNeg(x_);
      break;
    case kTay:
      y_ = a_;
      setZeroNeg(y_);
      break;
    case kTxa:
      a_ = x_;
      setZeroNeg(a_);
      break;
    case kTya:
      a_ = y_;
      setZeroNeg(a_);
      break;
    case kTsx:
      x_ = sp_;
      setZeroNeg(x_);
      break;
    case kTxs:
      sp_ = x_;
      break;

    // 标志位
    case kClc:
      setFlag(kFlagC, false);
      break;
    case kSec:
      setFlag(kFlagC, true);
      break;
    case kCli:
      setFlag(kFlagI, false);
      break;
    case kSei:
      setFlag(kFlagI, true);
      break;
    case kClv:
      setFlag(kFlagV, false);
      break;
    case kCld:
      setFlag(kFlagD, false);
      break;
    case kSed:
      setFlag(kFlagD, true);
      break;

    // 分支
    case kBcc:
      doBranch(!(p_ & kFlagC), rel, cycles);
      break;
    case kBcs:
      doBranch((p_ & kFlagC) != 0, rel, cycles);
      break;
    case kBeq:
      doBranch((p_ & kFlagZ) != 0, rel, cycles);
      break;
    case kBne:
      doBranch(!(p_ & kFlagZ), rel, cycles);
      break;
    case kBmi:
      doBranch((p_ & kFlagN) != 0, rel, cycles);
      break;
    case kBpl:
      doBranch(!(p_ & kFlagN), rel, cycles);
      break;
    case kBvc:
      doBranch(!(p_ & kFlagV), rel, cycles);
      break;
    case kBvs:
      doBranch((p_ & kFlagV) != 0, rel, cycles);
      break;

    // 栈与流程控制
    case kPha:
      pushByte(a_);
      break;
    case kPhp:
      pushByte(static_cast<uint8_t>(p_ | kFlagB | kFlagU));
      break;
    case kPla:
      a_ = popByte();
      setZeroNeg(a_);
      break;
    case kPlp:
      p_ = static_cast<uint8_t>((popByte() & ~kFlagB) | kFlagU);
      break;
    case kJmp:
      if (in.mode == kInd) {
        uint8_t lo = bus_->read(addr);
        uint8_t hi = bus_->read(
            static_cast<uint16_t>((addr & 0xFF00) | ((addr + 1) & 0x00FF)));
        pc_ = static_cast<uint16_t>(lo | (hi << 8));
      } else {
        pc_ = addr;
      }
      break;
    case kJsr: {
      uint16_t ret = static_cast<uint16_t>(pc_ - 1);
      pushByte(static_cast<uint8_t>(ret >> 8));
      pushByte(static_cast<uint8_t>(ret & 0xFF));
      pc_ = addr;
      break;
    }
    case kRts: {
      uint16_t lo = popByte();
      uint16_t hi = popByte();
      pc_ = static_cast<uint16_t>((lo | (hi << 8)) + 1);
      break;
    }
    case kRti: {
      p_ = static_cast<uint8_t>((popByte() & ~kFlagB) | kFlagU);
      uint16_t lo = popByte();
      uint16_t hi = popByte();
      pc_ = static_cast<uint16_t>(lo | (hi << 8));
      break;
    }
    case kBrk: {
      ++pc_;
      pushByte(static_cast<uint8_t>(pc_ >> 8));
      pushByte(static_cast<uint8_t>(pc_ & 0xFF));
      pushByte(static_cast<uint8_t>(p_ | kFlagB | kFlagU));
      setFlag(kFlagI, true);
      pc_ = readWord(0xFFFE);
      break;
    }

    // 组合型非官方指令
    case kDcp: {
      uint8_t v = static_cast<uint8_t>(bus_->read(addr) - 1);
      bus_->write(addr, v);
      doCompare(a_, v);
      break;
    }
    case kIsc: {
      uint8_t v = static_cast<uint8_t>(bus_->read(addr) + 1);
      bus_->write(addr, v);
      doAdc(static_cast<uint8_t>(~v));
      break;
    }
    case kSlo: {
      uint8_t v = bus_->read(addr);
      setFlag(kFlagC, (v & 0x80) != 0);
      v = static_cast<uint8_t>(v << 1);
      bus_->write(addr, v);
      a_ |= v;
      setZeroNeg(a_);
      break;
    }
    case kRla: {
      uint8_t v = bus_->read(addr);
      uint8_t carryIn = (p_ & kFlagC) ? 1 : 0;
      setFlag(kFlagC, (v & 0x80) != 0);
      v = static_cast<uint8_t>((v << 1) | carryIn);
      bus_->write(addr, v);
      a_ &= v;
      setZeroNeg(a_);
      break;
    }
    case kSre: {
      uint8_t v = bus_->read(addr);
      setFlag(kFlagC, (v & 0x01) != 0);
      v = static_cast<uint8_t>(v >> 1);
      bus_->write(addr, v);
      a_ ^= v;
      setZeroNeg(a_);
      break;
    }
    case kRra: {
      uint8_t v = bus_->read(addr);
      uint8_t carryIn = (p_ & kFlagC) ? 0x80 : 0;
      setFlag(kFlagC, (v & 0x01) != 0);
      v = static_cast<uint8_t>((v >> 1) | carryIn);
      bus_->write(addr, v);
      doAdc(v);
      break;
    }
    case kAnc: {
      uint8_t v = bus_->read(addr);
      a_ &= v;
      setZeroNeg(a_);
      setFlag(kFlagC, (a_ & 0x80) != 0);
      break;
    }
    case kAlr: {
      uint8_t v = bus_->read(addr);
      a_ &= v;
      setFlag(kFlagC, (a_ & 0x01) != 0);
      a_ = static_cast<uint8_t>(a_ >> 1);
      setZeroNeg(a_);
      break;
    }
    case kArr: {
      uint8_t v = bus_->read(addr);
      a_ &= v;
      uint8_t carryIn = (p_ & kFlagC) ? 0x80 : 0;
      a_ = static_cast<uint8_t>((a_ >> 1) | carryIn);
      setZeroNeg(a_);
      setFlag(kFlagC, (a_ & 0x40) != 0);
      setFlag(kFlagV, ((a_ >> 6) ^ (a_ >> 5)) & 1);
      break;
    }
    case kSbx: {
      uint8_t v = bus_->read(addr);
      uint8_t ax = static_cast<uint8_t>(a_ & x_);
      setFlag(kFlagC, ax >= v);
      x_ = static_cast<uint8_t>(ax - v);
      setZeroNeg(x_);
      break;
    }
  }

  bus_->advance(cycles);
}

}  // namespace fam
