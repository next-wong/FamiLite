#include "rom_store.h"

#include <algorithm>
#include <cctype>
#include <cstring>

#include <driver/spi_master.h>

#include "../../include/board_profile.h"
#include "../common/memory.h"

namespace fam {

namespace {

bool hasNesSuffix(const std::string& path) {
  if (path.size() < 4) {
    return false;
  }
  const size_t n = path.size();
  char c0 = static_cast<char>(std::tolower(static_cast<unsigned char>(path[n - 4])));
  char c1 = static_cast<char>(std::tolower(static_cast<unsigned char>(path[n - 3])));
  char c2 = static_cast<char>(std::tolower(static_cast<unsigned char>(path[n - 2])));
  char c3 = static_cast<char>(std::tolower(static_cast<unsigned char>(path[n - 1])));
  return c0 == '.' && c1 == 'n' && c2 == 'e' && c3 == 's';
}

bool lessNoCase(const std::string& a, const std::string& b) {
  const size_t n = a.size() < b.size() ? a.size() : b.size();
  for (size_t i = 0; i < n; ++i) {
    const int ca = std::tolower(static_cast<unsigned char>(a[i]));
    const int cb = std::tolower(static_cast<unsigned char>(b[i]));
    if (ca != cb) {
      return ca < cb;
    }
  }
  return a.size() < b.size();
}

}  // namespace

RomStore::RomStore() : sdPort_(SPI3_HOST) {}

bool RomStore::begin() {
  sdPort_.begin(board::kSdSck, board::kSdMiso, board::kSdMosi, board::kSdCs);
  mounted_ = SD.begin(board::kSdCs, sdPort_, board::kSdSpiHz);
  return mounted_;
}

std::vector<std::string> RomStore::listRoms() const {
  std::vector<std::string> result;
  if (!mounted_) {
    return result;
  }

  const char* dirs[] = {"/", "/roms"};
  for (const char* dirPath : dirs) {
    File dir = SD.open(dirPath);
    if (!dir) {
      continue;
    }
    File entry;
    while ((entry = dir.openNextFile())) {
      if (!entry.isDirectory()) {
        std::string path = entry.path();
        if (!path.empty() && path[0] != '/') {
          path.insert(path.begin(), '/');
        }
        if (hasNesSuffix(path) && result.size() < 200) {
          bool duplicate = false;
          for (const std::string& existing : result) {
            if (existing == path) {
              duplicate = true;
              break;
            }
          }
          if (!duplicate) {
            result.push_back(path);
          }
        }
      }
      entry.close();
    }
    dir.close();
  }

  std::sort(result.begin(), result.end(), lessNoCase);
  return result;
}

uint8_t* RomStore::loadRom(const std::string& path, size_t& outSize,
                           std::string* error) const {
  outSize = 0;
  if (error) {
    error->clear();
  }

  File file = SD.open(path.c_str(), FILE_READ);
  if (!file) {
    if (error) {
      *error = "cannot open file";
    }
    return nullptr;
  }

  const size_t size = file.size();
  if (size < 16) {
    file.close();
    if (error) {
      *error = "file too small";
    }
    return nullptr;
  }

  uint8_t* buffer = allocBig(size);
  if (buffer == nullptr) {
    file.close();
    if (error) {
      *error = "out of memory";
    }
    return nullptr;
  }

  const size_t got = file.read(buffer, size);
  file.close();
  if (got != size) {
    releaseBig(buffer);
    if (error) {
      *error = "read failed";
    }
    return nullptr;
  }

  outSize = size;
  return buffer;
}

std::string RomStore::savePathFor(const std::string& romPath) {
  const size_t slash = romPath.find_last_of('/');
  const size_t dot = romPath.find_last_of('.');
  if (dot != std::string::npos &&
      (slash == std::string::npos || dot > slash)) {
    return romPath.substr(0, dot) + ".sav";
  }
  return romPath + ".sav";
}

bool RomStore::loadBattery(const std::string& romPath, uint8_t* dst,
                           size_t size) const {
  if (!mounted_ || dst == nullptr || size == 0) {
    return false;
  }
  const std::string path = savePathFor(romPath);
  File file = SD.open(path.c_str(), FILE_READ);
  if (!file) {
    return false;
  }
  const size_t got = file.read(dst, size);
  file.close();
  return got > 0;
}

bool RomStore::saveBattery(const std::string& romPath, const uint8_t* src,
                           size_t size) const {
  if (!mounted_ || src == nullptr || size == 0) {
    return false;
  }
  const std::string path = savePathFor(romPath);
  File file = SD.open(path.c_str(), FILE_WRITE);
  if (!file) {
    return false;
  }
  const size_t written = file.write(src, size);
  file.close();
  return written == size;
}

}  // namespace fam
