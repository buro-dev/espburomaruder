#pragma once

#include "configs.h"

#ifdef MARAUDER_CUSTOM_S3_OVERRIDE

#include <Arduino.h>
#include <TFT_eSPI.h>

enum BuroExtraTool : uint8_t {
  BURO_TOOL_NONE   = 0,
  BURO_TOOL_LEVEL  = 1,
  BURO_TOOL_TIMER  = 2,
  BURO_TOOL_SYSMON = 3,
  BURO_TOOL_SOS    = 4,
  BURO_TOOL_SNAKE  = 5
};

namespace BuroTools {
  void enter(BuroExtraTool tool, TFT_eSPI& tft);
  BuroExtraTool active();
  // Returns true while a tool owns the screen; returns false once exited
  bool update(uint32_t now_ms, TFT_eSPI& tft);
}

#endif // MARAUDER_CUSTOM_S3_OVERRIDE
