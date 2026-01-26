#include "lcd.h"

#include <driver/spi_master.h>

#include "../../include/board_profile.h"

namespace fam {

namespace {

constexpr uint8_t kCmdSwReset = 0x01;
constexpr uint8_t kCmdSleepOut = 0x11;
constexpr uint8_t kCmdInvertOn = 0x21;
constexpr uint8_t kCmdDisplayOn = 0x29;
constexpr uint8_t kCmdColumnSet = 0x2A;
constexpr uint8_t kCmdRowSet = 0x2B;
constexpr uint8_t kCmdMemoryWrite = 0x2C;
constexpr uint8_t kCmdMadCtl = 0x36;
constexpr uint8_t kCmdPixelFormat = 0x3A;
