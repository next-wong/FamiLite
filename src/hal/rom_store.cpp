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
