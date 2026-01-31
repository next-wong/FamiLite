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

}  // namespace

Lcd::Lcd()
    : spi_(SPI2_HOST),
      settings_(board::kLcdSpiHz, MSBFIRST, SPI_MODE0) {}

void Lcd::sendCommand(uint8_t cmd) {
  spi_.beginTransaction(settings_);
  digitalWrite(board::kLcdCs, LOW);
  digitalWrite(board::kLcdDc, LOW);
  spi_.write(cmd);
  digitalWrite(board::kLcdDc, HIGH);
  digitalWrite(board::kLcdCs, HIGH);
  spi_.endTransaction();
}

void Lcd::sendDataByte(uint8_t value) {
  spi_.beginTransaction(settings_);
  digitalWrite(board::kLcdCs, LOW);
  digitalWrite(board::kLcdDc, HIGH);
  spi_.write(value);
  digitalWrite(board::kLcdCs, HIGH);
  spi_.endTransaction();
}

void Lcd::sendData(const uint8_t* data, size_t length) {
  spi_.beginTransaction(settings_);
  digitalWrite(board::kLcdCs, LOW);
  digitalWrite(board::kLcdDc, HIGH);
  spi_.writeBytes(data, static_cast<uint32_t>(length));
  digitalWrite(board::kLcdCs, HIGH);
  spi_.endTransaction();
}

bool Lcd::begin() {
  pinMode(board::kLcdCs, OUTPUT);
  pinMode(board::kLcdDc, OUTPUT);
  pinMode(board::kLcdRst, OUTPUT);

  digitalWrite(board::kLcdCs, HIGH);
  digitalWrite(board::kLcdDc, HIGH);

  spi_.begin(board::kLcdSck, -1, board::kLcdMosi, board::kLcdCs);

  digitalWrite(board::kLcdRst, HIGH);
  delay(20);
  digitalWrite(board::kLcdRst, LOW);
  delay(20);
  digitalWrite(board::kLcdRst, HIGH);
  delay(20);

  sendCommand(kCmdSwReset);
  delay(30);
  sendCommand(kCmdSleepOut);
  delay(50);

  sendCommand(kCmdPixelFormat);
  sendDataByte(0x55);  // 16 位 RGB565
  delay(5);

  sendCommand(kCmdMadCtl);
  sendDataByte(0x60);  // 横屏方向
  delay(5);

  sendCommand(kCmdInvertOn);
  delay(10);
  sendCommand(kCmdDisplayOn);
  delay(50);

  fill(0x0000);
  return true;
}

void Lcd::setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  const uint8_t col[4] = {
      static_cast<uint8_t>(x0 >> 8), static_cast<uint8_t>(x0 & 0xFF),
      static_cast<uint8_t>(x1 >> 8), static_cast<uint8_t>(x1 & 0xFF)};
  const uint8_t row[4] = {
      static_cast<uint8_t>(y0 >> 8), static_cast<uint8_t>(y0 & 0xFF),
      static_cast<uint8_t>(y1 >> 8), static_cast<uint8_t>(y1 & 0xFF)};

  sendCommand(kCmdColumnSet);
  sendData(col, sizeof(col));
  sendCommand(kCmdRowSet);
  sendData(row, sizeof(row));
  sendCommand(kCmdMemoryWrite);
}

void Lcd::fill(uint16_t color) {
  const uint8_t hi = static_cast<uint8_t>(color >> 8);
  const uint8_t lo = static_cast<uint8_t>(color & 0xFF);
  for (size_t i = 0; i < sizeof(txBuf_); i += 2) {
    txBuf_[i] = hi;
    txBuf_[i + 1] = lo;
  }

  setWindow(board::kPanelXOffset, 0,
            board::kPanelXOffset + board::kPanelWidth - 1,
            board::kPanelHeight - 1);

  spi_.beginTransaction(settings_);
  digitalWrite(board::kLcdCs, LOW);
  digitalWrite(board::kLcdDc, HIGH);

  uint32_t remaining =
      static_cast<uint32_t>(board::kPanelWidth) * board::kPanelHeight;
  while (remaining > 0) {
    const uint32_t chunk = remaining > 512 ? 512 : remaining;
    spi_.writeBytes(txBuf_, chunk * 2);
    remaining -= chunk;
  }

  digitalWrite(board::kLcdCs, HIGH);
  spi_.endTransaction();
}

void Lcd::streamPixels(int x, int y, int w, int h, const uint16_t* pixels) {
  setWindow(static_cast<uint16_t>(x + board::kPanelXOffset),
            static_cast<uint16_t>(y),
            static_cast<uint16_t>(x + w - 1 + board::kPanelXOffset),
            static_cast<uint16_t>(y + h - 1));

  spi_.beginTransaction(settings_);
  digitalWrite(board::kLcdCs, LOW);
  digitalWrite(board::kLcdDc, HIGH);

  const size_t total = static_cast<size_t>(w) * h;
  size_t index = 0;
  while (index < total) {
    const size_t chunk = (total - index) > 512 ? 512 : (total - index);
    for (size_t i = 0; i < chunk; ++i) {
      const uint16_t pixel = pixels[index + i];
      txBuf_[i * 2] = static_cast<uint8_t>(pixel >> 8);
      txBuf_[i * 2 + 1] = static_cast<uint8_t>(pixel & 0xFF);
    }
    spi_.writeBytes(txBuf_, static_cast<uint32_t>(chunk * 2));
    index += chunk;
  }

  digitalWrite(board::kLcdCs, HIGH);
  spi_.endTransaction();
}

bool Lcd::blit(int x, int y, int w, int h, const uint16_t* pixels) {
  if (pixels == nullptr || w <= 0 || h <= 0) {
    return false;
  }
  if (x < 0 || y < 0 || x + w > board::kPanelWidth ||
      y + h > board::kPanelHeight) {
    return false;
  }
  streamPixels(x, y, w, h, pixels);
  return true;
}

void Lcd::drawGameFrame(const uint16_t* pixels) {
  if (pixels == nullptr) {
    return;
  }
  streamPixels(board::kGameX, 0, board::kGameWidth, board::kGameHeight,
               pixels);
}

}  // namespace fam
