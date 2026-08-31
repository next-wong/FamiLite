#include "cart.h"

#include <cstdio>
#include <cstring>

#include "../../common/memory.h"

namespace fam {

Cart::Cart() {
  std::memset(prgRam_, 0, sizeof(prgRam_));
}

Cart::~Cart() {
  unmount();
}

void Cart::unmount() {
  releaseBig(chrRamData_);
  releaseBig(data_);
  chrRamData_ = nullptr;
  data_ = nullptr;
  dataSize_ = 0;
  prg_ = nullptr;
  prgSize_ = 0;
  chrRom_ = nullptr;
  chrSize_ = 0;
  chrRam_ = false;
  battery_ = false;
  mapperId_ = 0;
}

void Cart::resetMapper() {
  mmcShift_ = 0;
  mmcCount_ = 0;
  mmcCtrl_ = 0x0C;
  mmcChr0_ = 0;
  mmcChr1_ = 0;
  mmcPrg_ = 0;
  uxPrg_ = 0;
  cnChr_ = 0;
  axPrg_ = 0;
  axMirror_ = false;
  mirror_ = headerMirror_;
  if (mapperId_ == 7) {
    mirror_ = Mirroring::Single0;
  }
}

void Cart::reset() {
  std::memset(prgRam_, 0, sizeof(prgRam_));
  resetMapper();
}

bool Cart::mount(uint8_t* data, size_t size, std::string* error) {
  unmount();
  if (error) {
    error->clear();
  }

  auto fail = [&](const char* message) {
    if (error) {
      *error = message;
    }
    releaseBig(data);
    return false;
  };

  if (data == nullptr || size < 16) {
    return fail("file too small");
  }
  if (data[0] != 'N' || data[1] != 'E' || data[2] != 'S' || data[3] != 0x1A) {
    return fail("not an iNES file");
  }

  const uint8_t* header = data;
  const uint8_t prgBanks = header[4];
  const uint8_t chrBanks = header[5];
  const uint8_t flags6 = header[6];
  const uint8_t flags7 = header[7];

  uint16_t mapper = static_cast<uint16_t>((flags6 >> 4) | (flags7 & 0xF0));
  if ((flags7 & 0x0C) == 0x08) {
    mapper = static_cast<uint16_t>(mapper | ((header[8] & 0x0F) << 8));
  }

  if (prgBanks == 0) {
    return fail("missing PRG data");
  }
  if (mapper != 0 && mapper != 1 && mapper != 2 && mapper != 3 && mapper != 7) {
    if (error) {
      char text[32];
      std::snprintf(text, sizeof(text), "unsupported mapper %u",
                    static_cast<unsigned>(mapper));
      *error = text;
    }
    releaseBig(data);
    return false;
  }

  const size_t prgSize = static_cast<size_t>(prgBanks) * 16384;
  const size_t chrSize = static_cast<size_t>(chrBanks) * 8192;
  size_t offset = 16;
  if (flags6 & 0x04) {
    offset += 512;  // 跳过 trainer
  }
  if (offset + prgSize + chrSize > size) {
    return fail("ROM file truncated");
  }

  uint8_t* chrRam = nullptr;
  bool chrIsRam = false;
  if (chrSize == 0) {
    chrRam = allocBig(8192);
    if (chrRam == nullptr) {
      return fail("out of memory for CHR RAM");
    }
    std::memset(chrRam, 0, 8192);
    chrIsRam = true;
  }

  data_ = data;
  dataSize_ = size;
  prg_ = data + offset;
  prgSize_ = prgSize;
  if (chrIsRam) {
    chrRamData_ = chrRam;
    chrRom_ = nullptr;
    chrSize_ = 8192;
  } else {
    chrRamData_ = nullptr;
    chrRom_ = data + offset + prgSize;
    chrSize_ = chrSize;
  }
  chrRam_ = chrIsRam;
  battery_ = (flags6 & 0x02) != 0;
  mapperId_ = static_cast<uint8_t>(mapper);
  headerMirror_ = (flags6 & 0x01) ? Mirroring::Vertical : Mirroring::Horizontal;
  if (flags6 & 0x08) {
    headerMirror_ = Mirroring::Vertical;  // 四屏卡带按垂直镜像处理
  }
  std::memset(prgRam_, 0, sizeof(prgRam_));
  resetMapper();
  return true;
}

uint8_t Cart::prgByte(size_t offset) const {
  if (prg_ == nullptr || prgSize_ == 0) {
    return 0;
  }
  return prg_[offset % prgSize_];
}

void Cart::updateMmc1Mirror() {
  switch (mmcCtrl_ & 0x03) {
    case 0:
      mirror_ = Mirroring::Single0;
      break;
    case 1:
      mirror_ = Mirroring::Single1;
      break;
    case 2:
      mirror_ = Mirroring::Vertical;
      break;
    default:
      mirror_ = Mirroring::Horizontal;
      break;
  }
}

uint8_t Cart::readPrg(uint16_t address) {
  if (prg_ == nullptr) {
    return 0;
  }
  if (address < 0x8000) {
    return prgRam_[address & 0x1FFF];
  }

  switch (mapperId_) {
    case 0:
      return prgByte(static_cast<size_t>(address - 0x8000));

    case 1: {
      const uint8_t mode = static_cast<uint8_t>((mmcCtrl_ >> 2) & 0x03);
      const size_t banks16 = prgSize_ / 16384;
      size_t bank = 0;
      if (mode == 0 || mode == 1) {
        bank = static_cast<size_t>(mmcPrg_ & 0x0E);
        return prgByte(bank * 16384 + static_cast<size_t>(address & 0x7FFF));
      }
      if (mode == 2) {
        if (address < 0xC000) {
          return prgByte(static_cast<size_t>(address - 0x8000));
        }
        bank = static_cast<size_t>(mmcPrg_ & 0x0F);
        return prgByte(bank * 16384 + static_cast<size_t>(address - 0xC000));
      }
      if (address < 0xC000) {
        bank = static_cast<size_t>(mmcPrg_ & 0x0F);
        return prgByte(bank * 16384 + static_cast<size_t>(address - 0x8000));
      }
      bank = banks16 > 0 ? banks16 - 1 : 0;
      return prgByte(bank * 16384 + static_cast<size_t>(address - 0xC000));
    }

    case 2: {
      const size_t banks16 = prgSize_ / 16384;
      size_t bank = banks16 > 0 ? banks16 - 1 : 0;
      if (address < 0xC000) {
        bank = static_cast<size_t>(uxPrg_) % (banks16 > 0 ? banks16 : 1);
      }
      return prgByte(bank * 16384 + static_cast<size_t>(address & 0x3FFF));
    }

    case 3:
      return prgByte(static_cast<size_t>(address - 0x8000));

    case 7: {
      const size_t bank = static_cast<size_t>(axPrg_ & 0x07);
      return prgByte(bank * 32768 + static_cast<size_t>(address - 0x8000));
    }

    default:
      return 0;
  }
}

void Cart::writePrg(uint16_t address, uint8_t value) {
  if (address < 0x8000) {
    prgRam_[address & 0x1FFF] = value;
    return;
  }
  if (prg_ == nullptr) {
    return;
  }

  switch (mapperId_) {
    case 1:
      if (value & 0x80) {
        mmcShift_ = 0;
        mmcCount_ = 0;
        mmcCtrl_ |= 0x0C;
        updateMmc1Mirror();
        return;
      }
      mmcShift_ = static_cast<uint8_t>((mmcShift_ >> 1) | ((value & 1) << 4));
      ++mmcCount_;
      if (mmcCount_ >= 5) {
        const uint8_t reg = static_cast<uint8_t>(mmcShift_ & 0x1F);
        switch ((address >> 13) & 0x03) {
          case 0:
            mmcCtrl_ = reg;
            updateMmc1Mirror();
            break;
          case 1:
            mmcChr0_ = reg;
            break;
          case 2:
            mmcChr1_ = reg;
            break;
          case 3:
            mmcPrg_ = reg;
            break;
          default:
            break;
        }
        mmcShift_ = 0;
        mmcCount_ = 0;
      }
      break;

    case 2:
      uxPrg_ = static_cast<uint8_t>(value & 0x0F);
      break;

    case 3:
      cnChr_ = static_cast<uint8_t>(value & 0x03);
      break;

    case 7:
      axPrg_ = static_cast<uint8_t>(value & 0x07);
      axMirror_ = (value & 0x10) != 0;
      mirror_ = axMirror_ ? Mirroring::Single1 : Mirroring::Single0;
      break;

    default:
      break;
  }
}

uint8_t Cart::readChrMapped(uint16_t address) {
  if (chrRam_) {
    return chrRamData_ ? chrRamData_[address & 0x1FFF] : 0;
  }
  if (chrRom_ == nullptr || chrSize_ == 0) {
    return 0;
  }

  size_t offset = address;
  switch (mapperId_) {
    case 1: {
      if (mmcCtrl_ & 0x10) {
        const size_t banks4 = chrSize_ / 4096;
        if (address < 0x1000) {
          const size_t bank = banks4 > 0 ? (mmcChr0_ % banks4) : 0;
          offset = bank * 4096 + address;
        } else {
          const size_t bank = banks4 > 0 ? (mmcChr1_ % banks4) : 0;
          offset = bank * 4096 + static_cast<size_t>(address - 0x1000);
        }
      } else {
        const size_t banks8 = chrSize_ / 8192;
        const size_t bank = banks8 > 0 ? ((mmcChr0_ >> 1) % banks8) : 0;
        offset = bank * 8192 + address;
      }
      break;
    }
    case 3: {
      const size_t banks8 = chrSize_ / 8192;
      const size_t bank = banks8 > 0 ? (cnChr_ % banks8) : 0;
      offset = bank * 8192 + address;
      break;
    }
    default:
      offset = address;
      break;
  }
  return chrRom_[offset % chrSize_];
}

uint8_t Cart::readChr(uint16_t address) {
  return readChrMapped(address);
}

void Cart::writeChr(uint16_t address, uint8_t value) {
  if (chrRam_ && chrRamData_ != nullptr) {
    chrRamData_[address & 0x1FFF] = value;
  }
}

}  // namespace fam
