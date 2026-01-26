#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <cstddef>
#include <cstdint>

namespace fam {

// ST7789 面板驱动（280x240，横向）。
class Lcd {
 public:
  Lcd();

  bool begin();
  void fill(uint16_t color);
  bool blit(int x, int y, int w, int h, const uint16_t* pixels);
  void drawGameFrame(const uint16_t* pixels);

 private:
  void sendCommand(uint8_t cmd);
  void sendData(const uint8_t* data, size_t length);
  void sendDataByte(uint8_t value);
  void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
  void streamPixels(int x, int y, int w, int h, const uint16_t* pixels);

  SPIClass spi_;
  SPISettings settings_;
  uint8_t txBuf_[1024];
};

}  // namespace fam
