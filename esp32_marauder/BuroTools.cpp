#include "BuroTools.h"

#ifdef MARAUDER_CUSTOM_S3_OVERRIDE

#include "BuroHardware.h"
#include "Switches.h"
#include <WiFi.h>
#include <Preferences.h>
#include <math.h>

extern Switches u_btn;
extern Switches d_btn;
extern Switches l_btn;
extern Switches r_btn;
extern Switches c_btn;

namespace {

BuroExtraTool s_tool = BURO_TOOL_NONE;
uint32_t s_last_ms = 0;

// Common footer helper
void drawFooter(TFT_eSPI& tft, const char* left_txt, const char* right_txt) {
  const BuroTheme& th = buro_hw.theme();
  const int16_t fy = SCREEN_HEIGHT - 12;
  tft.fillRect(0, fy, SCREEN_WIDTH, 12, th.bg);
  tft.drawFastHLine(0, fy, SCREEN_WIDTH, th.panel);
  tft.setFreeFont(NULL);
  tft.setTextSize(1);
  tft.setTextColor(th.secondary, th.bg);
  tft.drawString(left_txt, 4, fy + 2, 1);
  tft.setTextColor(th.muted, th.bg);
  tft.drawRightString(right_txt, SCREEN_WIDTH - 4, fy + 2, 1);
}

void drawHeader(TFT_eSPI& tft, const char* title) {
  const BuroTheme& th = buro_hw.theme();
  tft.fillRect(0, 0, SCREEN_WIDTH, 16, th.panel);
  tft.drawFastHLine(0, 16, SCREEN_WIDTH, th.secondary);
  tft.setFreeFont(NULL);
  tft.setTextSize(1);
  tft.setTextColor(th.accent, th.panel);
  tft.drawCentreString(title, SCREEN_WIDTH / 2, 4, 1);
}

// =========================================================================
// 1. DIGITAL LEVEL (Pitch / Roll artificial horizon)
// =========================================================================
bool s_level_aligned = false;

void enterLevel(TFT_eSPI& tft) {
  const BuroTheme& th = buro_hw.theme();
  s_level_aligned = false;
  s_last_ms = 0;
  tft.fillScreen(th.bg);
  drawHeader(tft, "DIGITAL LEVEL");
  tft.drawCircle(64, 66, 38, th.secondary);
  tft.drawFastHLine(28, 66, 72, th.panel);
  tft.drawFastVLine(64, 30, 72, th.panel);
  drawFooter(tft, "[<] BACK", "HOLD O");
}

bool updateLevel(uint32_t now_ms, TFT_eSPI& tft) {
  c_btn.justPressed(); // update hold tracking before checking isHeld()
  if (l_btn.justPressed() || c_btn.isHeld()) {
    buro_hw.silenceBuzzer();
    return false;
  }
  if (now_ms - s_last_ms < 80) return true;
  s_last_ms = now_ms;

  const BuroTheme& th = buro_hw.theme();
  BuroMpuData d;
  if (!buro_hw.readMpu(d)) {
    tft.fillCircle(64, 66, 36, th.bg);
    tft.setTextSize(1);
    tft.setTextColor(th.alert, th.bg);
    tft.drawCentreString("MPU ERROR", 64, 62, 1);
    return true;
  }

  float pitch = atan2f(d.ax, sqrtf(d.ay * d.ay + d.az * d.az)) * 57.29578f;
  float roll  = atan2f(d.ay, d.az) * 57.29578f;
  bool aligned = (fabsf(pitch) <= 1.5f && fabsf(roll) <= 1.5f);

  if (aligned && !s_level_aligned) {
    tone(BUZZER_PIN, 2400, 35);
  }
  s_level_aligned = aligned;

  uint16_t ring_col = aligned ? th.ok : th.secondary;
  // Redraw interior cleanly without wiping the whole screen
  tft.fillCircle(64, 66, 36, th.bg);
  tft.drawCircle(64, 66, 38, ring_col);
  tft.drawCircle(64, 66, 37, aligned ? th.ok : th.bg);
  tft.drawFastHLine(28, 66, 72, th.panel);
  tft.drawFastVLine(64, 30, 72, th.panel);

  // Horizon line tilted by roll, shifted by pitch
  float r_rad = roll * 0.0174533f;
  int16_t py = 66 + (int16_t)constrain(pitch * 0.6f, -20.0f, 20.0f);
  int16_t dx = (int16_t)(cosf(r_rad) * 26.0f);
  int16_t dy = (int16_t)(sinf(r_rad) * 26.0f);
  tft.drawLine(64 - dx, py - dy, 64 + dx, py + dy, aligned ? th.ok : th.secondary);

  // Moving bubble (clamped radially so outline stays inside r=36 inner circle)
  float bxf = constrain(roll * 0.8f, -28.0f, 28.0f);
  float byf = constrain(pitch * 0.8f, -28.0f, 28.0f);
  float bmag = sqrtf(bxf * bxf + byf * byf);
  if (bmag > 28.0f) {
    float scale = 28.0f / bmag;
    bxf *= scale;
    byf *= scale;
  }
  int16_t bx = 64 + (int16_t)bxf;
  int16_t by = 66 + (int16_t)byf;
  tft.fillCircle(bx, by, 4, aligned ? th.ok : th.accent);
  tft.drawCircle(bx, by, 4, TFT_WHITE);

  // Numeric readouts (CP437 GLCD font degree glyph = 248)
  char pbuf[16], rbuf[16];
  snprintf(pbuf, sizeof(pbuf), "P:%+5.1f%c", pitch, 248);
  snprintf(rbuf, sizeof(rbuf), "R:%+5.1f%c", roll, 248);
  tft.fillRect(0, 110, SCREEN_WIDTH, 32, th.bg);
  tft.setTextSize(1);
  tft.setTextColor(aligned ? th.ok : TFT_WHITE, th.bg);
  tft.drawCentreString(pbuf, 64, 114, 1);
  tft.drawCentreString(rbuf, 64, 128, 1);
  return true;
}

// =========================================================================
// 2. TACTICAL TIMER (Stopwatch & Countdown)
// =========================================================================
bool s_tm_countdown = false;
bool s_tm_running = false;
bool s_tm_alarm = false;
bool s_tm_flash = false;
uint32_t s_tm_start_ms = 0;
uint32_t s_tm_elapsed = 0;
uint32_t s_tm_target_ms = 60000; // default 1:00
uint32_t s_tm_laps[3] = {0, 0, 0};
uint8_t s_tm_lap_cnt = 0;

void drawTimerUI(TFT_eSPI& tft, bool full) {
  const BuroTheme& th = buro_hw.theme();
  if (full) {
    tft.fillScreen(th.bg);
    drawHeader(tft, "TACTICAL TIMER");
    drawFooter(tft, "L/R:MODE", "HOLD O:EXIT");
  }

  // Mode tabs
  tft.fillRect(4, 22, 120, 16, th.bg);
  tft.fillRoundRect(4, 22, 58, 15, 3, !s_tm_countdown ? th.accent : th.panel);
  tft.setTextColor(!s_tm_countdown ? th.bg : th.muted, !s_tm_countdown ? th.accent : th.panel);
  tft.drawCentreString("STOPW", 33, 26, 1);

  tft.fillRoundRect(66, 22, 58, 15, 3, s_tm_countdown ? th.accent : th.panel);
  tft.setTextColor(s_tm_countdown ? th.bg : th.muted, s_tm_countdown ? th.accent : th.panel);
  tft.drawCentreString("COUNT", 95, 26, 1);

  uint32_t show_ms = s_tm_running ? (s_tm_elapsed + (millis() - s_tm_start_ms)) : s_tm_elapsed;
  char tbuf[16];
  if (!s_tm_countdown) {
    uint32_t mins = show_ms / 60000;
    uint32_t secs = (show_ms / 1000) % 60;
    uint32_t deci = (show_ms / 100) % 10;
    snprintf(tbuf, sizeof(tbuf), "%02lu:%02lu.%lu", (unsigned long)mins, (unsigned long)secs, (unsigned long)deci);
  } else {
    uint32_t rem = (show_ms >= s_tm_target_ms) ? 0 : (s_tm_target_ms - show_ms);
    uint32_t mins = rem / 60000;
    uint32_t secs = (rem / 1000) % 60;
    snprintf(tbuf, sizeof(tbuf), "%02lu:%02lu", (unsigned long)mins, (unsigned long)secs);
  }

  uint16_t box_bg = s_tm_alarm ? (s_tm_flash ? th.alert : th.accent) : th.panel;
  uint16_t txt_col = s_tm_alarm ? TFT_WHITE : (s_tm_running ? th.ok : TFT_WHITE);
  tft.fillRoundRect(6, 46, 116, 36, 5, box_bg);
  tft.drawRoundRect(6, 46, 116, 36, 5, s_tm_running ? th.ok : th.secondary);
  tft.setTextSize(2);
  tft.setTextColor(txt_col, box_bg);
  tft.drawCentreString(tbuf, 64, 56, 1);
  tft.setTextSize(1);

  tft.fillRect(4, 88, 120, 56, th.bg);
  if (s_tm_alarm) {
    tft.setTextColor(th.alert, th.bg);
    tft.drawCentreString("TIME UP!", 64, 100, 1);
    tft.setTextColor(TFT_WHITE, th.bg);
    tft.drawCentreString("ANY KEY: SILENCE", 64, 116, 1);
  } else if (!s_tm_countdown) {
    tft.setTextColor(th.muted, th.bg);
    tft.drawCentreString("U:LAP  D:RST  O:GO", 64, 89, 1);
    for (uint8_t i = 0; i < s_tm_lap_cnt; ++i) {
      uint32_t lm = s_tm_laps[i];
      char lbuf[20];
      snprintf(lbuf, sizeof(lbuf), "L%u %02lu:%02lu.%lu", i + 1,
               (unsigned long)(lm / 60000), (unsigned long)((lm / 1000) % 60), (unsigned long)((lm / 100) % 10));
      tft.setTextColor(th.secondary, th.bg);
      tft.drawCentreString(lbuf, 64, 104 + i * 12, 1);
    }
  } else {
    tft.setTextColor(th.muted, th.bg);
    tft.drawCentreString("U/D:+/-30s  O:GO", 64, 96, 1);
    char sbuf[20];
    snprintf(sbuf, sizeof(sbuf), "TARGET: %02lu:%02lu",
             (unsigned long)(s_tm_target_ms / 60000), (unsigned long)((s_tm_target_ms / 1000) % 60));
    tft.setTextColor(th.secondary, th.bg);
    tft.drawCentreString(sbuf, 64, 114, 1);
  }
}

void enterTimer(TFT_eSPI& tft) {
  s_tm_countdown = false;
  s_tm_running = false;
  s_tm_alarm = false;
  s_tm_elapsed = 0;
  s_tm_lap_cnt = 0;
  s_last_ms = 0;
  drawTimerUI(tft, true);
}

bool updateTimer(uint32_t now_ms, TFT_eSPI& tft) {
  bool c_p = c_btn.justPressed();
  if (c_btn.isHeld()) {
    buro_hw.silenceBuzzer();
    return false;
  }
  bool u_p = u_btn.justPressed();
  bool d_p = d_btn.justPressed();
  bool l_p = l_btn.justPressed();
  bool r_p = r_btn.justPressed();

  if (s_tm_alarm) {
    if (c_p || u_p || d_p || l_p || r_p) {
      s_tm_alarm = false;
      s_tm_running = false;
      s_tm_elapsed = 0;
      buro_hw.silenceBuzzer();
      drawTimerUI(tft, false);
      return true;
    }
    if (now_ms - s_last_ms >= 200) {
      s_last_ms = now_ms;
      s_tm_flash = !s_tm_flash;
      tone(BUZZER_PIN, s_tm_flash ? 2600 : 1800, 140);
      drawTimerUI(tft, false);
    }
    return true;
  }

  bool dirty = false;
  if (l_p || r_p) {
    s_tm_countdown = !s_tm_countdown;
    s_tm_running = false;
    s_tm_elapsed = 0;
    s_tm_lap_cnt = 0;
    buro_hw.tickScroll();
    dirty = true;
  }
  if (c_p) {
    buro_hw.tickSelect();
    if (!s_tm_running) {
      s_tm_running = true;
      s_tm_start_ms = now_ms;
    } else {
      s_tm_elapsed += (now_ms - s_tm_start_ms);
      s_tm_running = false;
    }
    dirty = true;
  }
  if (!s_tm_countdown) {
    if (u_p && s_tm_running) {
      uint32_t cur = s_tm_elapsed + (now_ms - s_tm_start_ms);
      if (s_tm_lap_cnt < 3) {
        s_tm_laps[s_tm_lap_cnt++] = cur;
      } else {
        s_tm_laps[0] = s_tm_laps[1];
        s_tm_laps[1] = s_tm_laps[2];
        s_tm_laps[2] = cur;
      }
      tone(BUZZER_PIN, 2200, 20);
      dirty = true;
    }
    if (d_p) {
      s_tm_running = false;
      s_tm_elapsed = 0;
      s_tm_lap_cnt = 0;
      dirty = true;
    }
  } else if (!s_tm_running) {
    if (u_p) {
      s_tm_target_ms = min((uint32_t)(59 * 60000), s_tm_target_ms + 30000);
      s_tm_elapsed = 0;
      buro_hw.tickScroll();
      dirty = true;
    }
    if (d_p) {
      s_tm_target_ms = (s_tm_target_ms > 30000) ? (s_tm_target_ms - 30000) : 30000;
      s_tm_elapsed = 0;
      buro_hw.tickScroll();
      dirty = true;
    }
  }

  if (s_tm_countdown && s_tm_running) {
    uint32_t cur = s_tm_elapsed + (now_ms - s_tm_start_ms);
    if (cur >= s_tm_target_ms) {
      s_tm_elapsed = s_tm_target_ms;
      s_tm_alarm = true;
      s_tm_running = false;
      s_tm_flash = true;
      dirty = true;
    }
  }

  if (dirty || (s_tm_running && now_ms - s_last_ms >= 100)) {
    s_last_ms = now_ms;
    drawTimerUI(tft, false);
  }
  return true;
}

// =========================================================================
// 3. SYSTEM MONITOR (RAM / Uptime / CPU / Flash / MAC / Temp)
// =========================================================================
String s_cached_mac;

void enterSysMon(TFT_eSPI& tft) {
  const BuroTheme& th = buro_hw.theme();
  s_last_ms = 0;
  s_cached_mac = WiFi.macAddress();
  tft.fillScreen(th.bg);
  drawHeader(tft, "SYSTEM MONITOR");
  tft.setTextColor(th.secondary, th.bg);
  tft.drawString("RAM USAGE", 6, 22, 1);
  tft.drawRect(6, 33, 116, 12, th.secondary);
  drawFooter(tft, "[<] BACK", "[O] EXIT");
}

bool updateSysMon(uint32_t now_ms, TFT_eSPI& tft) {
  if (l_btn.justPressed() || c_btn.justPressed()) {
    return false;
  }
  if (now_ms - s_last_ms < 500 && s_last_ms != 0) return true;
  s_last_ms = now_ms;

  const BuroTheme& th = buro_hw.theme();
  uint32_t free_h = ESP.getFreeHeap();
  uint32_t total_h = ESP.getHeapSize();
  uint32_t used_h = (total_h > free_h) ? (total_h - free_h) : 0;
  uint8_t pct = total_h ? (uint8_t)((used_h * 100UL) / total_h) : 0;
  int16_t bar_w = (int16_t)((pct * 112) / 100);
  uint16_t bar_col = pct > 80 ? th.alert : (pct > 60 ? th.accent : th.ok);

  tft.fillRect(8, 35, 112, 8, th.bg);
  tft.fillRect(8, 35, bar_w, 8, bar_col);

  char buf[36];
  tft.fillRect(4, 49, 120, 92, th.bg);
  tft.setTextColor(TFT_WHITE, th.bg);
  snprintf(buf, sizeof(buf), "%u%%  %luK / %luK", pct,
           (unsigned long)(free_h / 1024), (unsigned long)(total_h / 1024));
  tft.drawString(buf, 6, 50, 1);

  uint32_t up = now_ms / 1000;
  snprintf(buf, sizeof(buf), "UP: %02lu:%02lu:%02lu",
           (unsigned long)(up / 3600), (unsigned long)((up / 60) % 60), (unsigned long)(up % 60));
  tft.setTextColor(th.ok, th.bg);
  tft.drawString(buf, 6, 68, 1);

  snprintf(buf, sizeof(buf), "CPU: %u MHz", ESP.getCpuFreqMHz());
  tft.setTextColor(th.secondary, th.bg);
  tft.drawString(buf, 6, 82, 1);

  snprintf(buf, sizeof(buf), "FLS: %lu MB", (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)));
  tft.setTextColor(th.muted, th.bg);
  tft.drawString(buf, 6, 96, 1);

  tft.setTextColor(th.accent, th.bg);
  tft.drawString("M:" + s_cached_mac, 6, 110, 1);

  BuroMpuData m;
  if (buro_hw.readMpu(m)) {
    snprintf(buf, sizeof(buf), "TEMP: %.1f C", m.temp_c);
    tft.setTextColor(th.secondary, th.bg);
  } else {
    snprintf(buf, sizeof(buf), "TEMP: N/A");
    tft.setTextColor(th.muted, th.bg);
  }
  tft.drawString(buf, 6, 126, 1);
  return true;
}

// =========================================================================
// 4. SOS BEACON & TONE GENERATOR
// =========================================================================
bool s_sos_tone_mode = false;
bool s_sos_active = true;
bool s_tone_on = false;
uint16_t s_tone_freq = 2000;
uint8_t s_sos_step = 0;
uint32_t s_sos_next_ms = 0;
// Morse SOS: dot=120ms, dash=360ms, gap=120ms, letter=240ms, end=700ms
static const uint16_t SOS_DURS[18] = {
  120, 120, 120, 120, 120, 240, // ...
  360, 120, 360, 120, 360, 240, // ---
  120, 120, 120, 120, 120, 700  // ...
};

void drawSosUI(TFT_eSPI& tft, bool full) {
  const BuroTheme& th = buro_hw.theme();
  if (full) {
    tft.fillScreen(th.bg);
    drawHeader(tft, s_sos_tone_mode ? "TONE GENERATOR" : "SOS BEACON");
    drawFooter(tft, "[<] BACK", "O:MODE");
  }

  if (!s_sos_tone_mode) {
    bool lit = s_sos_active && (s_sos_step % 2 == 0);
    uint16_t fc = lit ? TFT_WHITE : th.panel;
    tft.fillRoundRect(16, 30, 96, 60, 8, lit ? th.alert : th.panel);
    tft.drawRoundRect(16, 30, 96, 60, 8, lit ? TFT_WHITE : th.alert);
    tft.setTextSize(3);
    tft.setTextColor(fc, lit ? th.alert : th.panel);
    tft.drawCentreString("SOS", 64, 48, 1);
    tft.setTextSize(1);
    tft.fillRect(4, 102, 120, 36, th.bg);
    tft.setTextColor(s_sos_active ? th.ok : th.muted, th.bg);
    tft.drawCentreString(s_sos_active ? "... --- ... TX" : "PAUSED", 64, 106, 1);
    tft.setTextColor(th.muted, th.bg);
    tft.drawCentreString("R: ON/OFF  O: TONE", 64, 124, 1);
  } else {
    tft.fillRect(4, 24, 120, 118, th.bg);
    char fbuf[16];
    snprintf(fbuf, sizeof(fbuf), "%u Hz", s_tone_freq);
    tft.setTextSize(2);
    tft.setTextColor(s_tone_on ? th.accent : th.muted, th.bg);
    tft.drawCentreString(fbuf, 64, 38, 1);
    tft.setTextSize(1);

    // Simple visual waveform bar
    int16_t bar_w = (int16_t)map(s_tone_freq, 200, 5000, 8, 108);
    tft.drawRect(8, 72, 112, 14, th.secondary);
    tft.fillRect(10, 74, bar_w, 10, s_tone_on ? th.ok : th.panel);

    tft.setTextColor(s_tone_on ? th.ok : th.alert, th.bg);
    tft.drawCentreString(s_tone_on ? "OUTPUT: ON" : "OUTPUT: OFF", 64, 98, 1);
    tft.setTextColor(th.muted, th.bg);
    tft.drawCentreString("U/D:FREQ  R:ON/OFF", 64, 116, 1);
    tft.drawCentreString("O: SOS MODE", 64, 129, 1);
  }
}

void enterSos(TFT_eSPI& tft) {
  s_sos_tone_mode = false;
  s_sos_active = true;
  s_tone_on = false;
  s_sos_step = 0;
  s_sos_next_ms = millis();
  buro_hw.silenceBuzzer();
  drawSosUI(tft, true);
}

bool updateSos(uint32_t now_ms, TFT_eSPI& tft) {
  if (l_btn.justPressed()) {
    noTone(BUZZER_PIN);
    buro_hw.silenceBuzzer();
    return false;
  }
  if (c_btn.justPressed()) {
    noTone(BUZZER_PIN);
    s_sos_tone_mode = !s_sos_tone_mode;
    s_tone_on = false;
    s_sos_step = 0;
    s_sos_next_ms = now_ms;
    buro_hw.tickSelect();
    drawSosUI(tft, true);
    return true;
  }

  if (!s_sos_tone_mode) {
    if (r_btn.justPressed()) {
      s_sos_active = !s_sos_active;
      if (!s_sos_active) noTone(BUZZER_PIN);
      drawSosUI(tft, false);
    }
    if (s_sos_active && (int32_t)(now_ms - s_sos_next_ms) >= 0) {
      bool on = (s_sos_step % 2 == 0);
      if (on) tone(BUZZER_PIN, 2400);
      else noTone(BUZZER_PIN);
      drawSosUI(tft, false);
      s_sos_next_ms = now_ms + SOS_DURS[s_sos_step];
      s_sos_step = (s_sos_step + 1) % 18;
    }
  } else {
    bool dirty = false;
    if (u_btn.justPressed()) {
      s_tone_freq = (s_tone_freq >= 5000) ? 5000 : (s_tone_freq + 100);
      if (s_tone_on) tone(BUZZER_PIN, s_tone_freq);
      dirty = true;
    }
    if (d_btn.justPressed()) {
      s_tone_freq = (s_tone_freq <= 200) ? 200 : (s_tone_freq - 100);
      if (s_tone_on) tone(BUZZER_PIN, s_tone_freq);
      dirty = true;
    }
    if (r_btn.justPressed()) {
      s_tone_on = !s_tone_on;
      if (s_tone_on) tone(BUZZER_PIN, s_tone_freq);
      else noTone(BUZZER_PIN);
      dirty = true;
    }
    if (dirty) drawSosUI(tft, false);
  }
  return true;
}

// =========================================================================
// 5. CYBER SNAKE (8x8 px grid inside 128x160)
// =========================================================================
constexpr int8_t SN_COLS = 16; // 16 * 8 = 128
constexpr int8_t SN_ROWS = 16; // 16 * 8 = 128 (y: 16..144)
constexpr int16_t SN_TOP = 16;
constexpr int16_t SN_MAX = 128;

struct Pt { int8_t x, y; };
Pt s_sn_body[SN_MAX];
int16_t s_sn_len = 3;
int8_t s_sn_dx = 1, s_sn_dy = 0;
int8_t s_sn_last_dx = 1, s_sn_last_dy = 0;
Pt s_sn_food = {8, 8};
uint16_t s_sn_score = 0;
uint16_t s_sn_best = 0;
bool s_sn_over = false;

void spawnFood() {
  for (int tries = 0; tries < 60; ++tries) {
    Pt f = { (int8_t)random(0, SN_COLS), (int8_t)random(0, SN_ROWS) };
    bool hit = false;
    for (int i = 0; i < s_sn_len; ++i) {
      if (s_sn_body[i].x == f.x && s_sn_body[i].y == f.y) { hit = true; break; }
    }
    if (!hit) { s_sn_food = f; return; }
  }
  // Deterministic fallback so food never spawns inside the snake body
  int start = (int)random(0, SN_COLS * SN_ROWS);
  for (int off = 0; off < SN_COLS * SN_ROWS; ++off) {
    int idx = (start + off) % (SN_COLS * SN_ROWS);
    Pt f = { (int8_t)(idx % SN_COLS), (int8_t)(idx / SN_COLS) };
    bool hit = false;
    for (int i = 0; i < s_sn_len; ++i) {
      if (s_sn_body[i].x == f.x && s_sn_body[i].y == f.y) { hit = true; break; }
    }
    if (!hit) { s_sn_food = f; return; }
  }
}

void drawSnakeScore(TFT_eSPI& tft) {
  const BuroTheme& th = buro_hw.theme();
  tft.setFreeFont(NULL);
  tft.setTextSize(1);
  tft.fillRect(0, 0, SCREEN_WIDTH, 15, th.panel);
  tft.drawFastHLine(0, 15, SCREEN_WIDTH, th.secondary);
  char buf[28];
  snprintf(buf, sizeof(buf), "SCR:%u", s_sn_score);
  tft.setTextColor(th.ok, th.panel);
  tft.drawString(buf, 4, 4, 1);
  snprintf(buf, sizeof(buf), "BEST:%u", s_sn_best);
  tft.setTextColor(th.accent, th.panel);
  tft.drawRightString(buf, SCREEN_WIDTH - 4, 4, 1);
}

void drawSnakeCell(TFT_eSPI& tft, int8_t cx, int8_t cy, uint16_t col) {
  tft.fillRect(cx * 8 + 1, SN_TOP + cy * 8 + 1, 6, 6, col);
}

void resetSnake(TFT_eSPI& tft) {
  const BuroTheme& th = buro_hw.theme();
  Preferences p;
  p.begin("buro", true);
  s_sn_best = p.getUShort("snk_best", 0);
  p.end();

  s_sn_len = 3;
  s_sn_body[0] = {6, 8};
  s_sn_body[1] = {5, 8};
  s_sn_body[2] = {4, 8};
  s_sn_dx = 1; s_sn_dy = 0;
  s_sn_last_dx = 1; s_sn_last_dy = 0;
  s_sn_score = 0;
  s_sn_over = false;
  s_last_ms = millis();

  tft.fillScreen(th.bg);
  drawSnakeScore(tft);
  tft.drawRect(0, SN_TOP, 128, 128, th.panel);
  drawFooter(tft, "JOY:MOVE", "L(GO):EXIT");
  spawnFood();
  drawSnakeCell(tft, s_sn_food.x, s_sn_food.y, th.accent);
  drawSnakeCell(tft, s_sn_body[0].x, s_sn_body[0].y, th.secondary);
  for (int i = 1; i < s_sn_len; ++i) {
    drawSnakeCell(tft, s_sn_body[i].x, s_sn_body[i].y, th.ok);
  }
}

bool updateSnake(uint32_t now_ms, TFT_eSPI& tft) {
  const BuroTheme& th = buro_hw.theme();
  if (s_sn_over) {
    if (l_btn.justPressed()) return false;
    if (c_btn.justPressed()) {
      resetSnake(tft);
      return true;
    }
    return true;
  }

  if (u_btn.justPressed() && s_sn_last_dy == 0) { s_sn_dx = 0; s_sn_dy = -1; }
  if (d_btn.justPressed() && s_sn_last_dy == 0) { s_sn_dx = 0; s_sn_dy = 1; }
  if (l_btn.justPressed() && s_sn_last_dx == 0) { s_sn_dx = -1; s_sn_dy = 0; }
  if (r_btn.justPressed() && s_sn_last_dx == 0) { s_sn_dx = 1; s_sn_dy = 0; }
  c_btn.justPressed();
  if (c_btn.isHeld()) return false;

  uint16_t step_ms = (s_sn_score >= 15) ? 95 : (s_sn_score >= 8 ? 120 : 145);
  if (now_ms - s_last_ms < step_ms) return true;
  s_last_ms = now_ms;
  s_sn_last_dx = s_sn_dx;
  s_sn_last_dy = s_sn_dy;

  Pt head = { (int8_t)(s_sn_body[0].x + s_sn_dx), (int8_t)(s_sn_body[0].y + s_sn_dy) };
  bool ate = (head.x == s_sn_food.x && head.y == s_sn_food.y);
  bool hit = (head.x < 0 || head.x >= SN_COLS || head.y < 0 || head.y >= SN_ROWS);
  if (!hit) {
    int check_len = ate ? s_sn_len : (s_sn_len - 1);
    for (int i = 0; i < check_len; ++i) {
      if (s_sn_body[i].x == head.x && s_sn_body[i].y == head.y) { hit = true; break; }
    }
  }
  if (hit) {
    s_sn_over = true;
    tone(BUZZER_PIN, 300, 220);
    if (s_sn_score > s_sn_best) {
      s_sn_best = s_sn_score;
      Preferences p;
      p.begin("buro", false);
      p.putUShort("snk_best", s_sn_best);
      p.end();
      drawSnakeScore(tft);
    }
    tft.fillRoundRect(14, 52, 100, 52, 6, th.panel);
    tft.drawRoundRect(14, 52, 100, 52, 6, th.alert);
    tft.setTextColor(th.alert, th.panel);
    tft.drawCentreString("GAME OVER", 64, 62, 1);
    tft.setTextColor(TFT_WHITE, th.panel);
    tft.drawCentreString("O:RETRY  L:EXIT", 64, 82, 1);
    return true;
  }

  Pt tail = s_sn_body[s_sn_len - 1];
  if (!ate || s_sn_len >= SN_MAX) {
    drawSnakeCell(tft, tail.x, tail.y, th.bg);
  }
  if (ate && s_sn_len < SN_MAX) {
    s_sn_len++;
  }

  for (int i = s_sn_len - 1; i > 0; --i) {
    s_sn_body[i] = s_sn_body[i - 1];
  }
  s_sn_body[0] = head;

  // Draw old head as body green, new head as cyan
  if (s_sn_len > 1) drawSnakeCell(tft, s_sn_body[1].x, s_sn_body[1].y, th.ok);
  drawSnakeCell(tft, head.x, head.y, th.secondary);

  if (ate) {
    s_sn_score++;
    tone(BUZZER_PIN, 2200, 20);
    drawSnakeScore(tft);
    spawnFood();
    drawSnakeCell(tft, s_sn_food.x, s_sn_food.y, th.accent);
  }
  return true;
}

} // namespace

namespace BuroTools {

void enter(BuroExtraTool tool, TFT_eSPI& tft) {
  s_tool = tool;
  switch (tool) {
    case BURO_TOOL_LEVEL:  enterLevel(tft); break;
    case BURO_TOOL_TIMER:  enterTimer(tft); break;
    case BURO_TOOL_SYSMON: enterSysMon(tft); break;
    case BURO_TOOL_SOS:    enterSos(tft); break;
    case BURO_TOOL_SNAKE:  resetSnake(tft); break;
    default: s_tool = BURO_TOOL_NONE; break;
  }
}

BuroExtraTool active() {
  return s_tool;
}

bool update(uint32_t now_ms, TFT_eSPI& tft) {
  bool alive = false;
  switch (s_tool) {
    case BURO_TOOL_LEVEL:  alive = updateLevel(now_ms, tft); break;
    case BURO_TOOL_TIMER:  alive = updateTimer(now_ms, tft); break;
    case BURO_TOOL_SYSMON: alive = updateSysMon(now_ms, tft); break;
    case BURO_TOOL_SOS:    alive = updateSos(now_ms, tft); break;
    case BURO_TOOL_SNAKE:  alive = updateSnake(now_ms, tft); break;
    default: return false;
  }
  if (!alive) {
    buro_hw.silenceBuzzer();
    s_tool = BURO_TOOL_NONE;
  }
  return alive;
}

} // namespace BuroTools

#endif // MARAUDER_CUSTOM_S3_OVERRIDE
