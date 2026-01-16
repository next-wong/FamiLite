#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdlib>

#if defined(ESP_PLATFORM)
#include <esp_heap_caps.h>
#endif

namespace fam {

// 大块数据优先放入外部 PSRAM，不可用时退回普通堆。
inline uint8_t* allocBig(size_t bytes) {
  if (bytes == 0) {
    return nullptr;
  }
#if defined(ESP_PLATFORM)
  void* p = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (p != nullptr) {
    return static_cast<uint8_t*>(p);
  }
#endif
  return static_cast<uint8_t*>(std::malloc(bytes));
}

inline void releaseBig(void* ptr) {
  if (ptr == nullptr) {
    return;
  }
#if defined(ESP_PLATFORM)
  heap_caps_free(ptr);
#else
  std::free(ptr);
#endif
}

}  // namespace fam
