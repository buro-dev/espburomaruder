#pragma once

#include "configs.h"

#ifdef MARAUDER_CUSTOM_S3_OVERRIDE

#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <WiFi.h>

class WebServer;

struct BuroDateTime {
  uint16_t year;   // 2000..2099
  uint8_t  month;  // 1..12
  uint8_t  day;    // 1..31
  uint8_t  hour;   // 0..23
  uint8_t  minute; // 0..59
  uint8_t  second; // 0..59
};

struct BuroMpuData {
  float ax;      // g
  float ay;      // g
  float az;      // g
  float gx;      // deg/s
  float gy;      // deg/s
  float gz;      // deg/s
  float temp_c;  // deg C
  bool  ok;
};

struct BuroTheme {
  const char* name;
  uint16_t bg;
  uint16_t panel;
  uint16_t accent;
  uint16_t secondary;
  uint16_t ok;
  uint16_t muted;
  uint16_t alert;
};

class BuroHardware {
  private:
    bool mpu_ready = false;
    bool siren_state = false;
    uint32_t siren_last_ms = 0;

    uint8_t theme_id = 0;  // 0:Tactical 1:Matrix 2:Crimson 3:Ice
    uint8_t splash_id = 0; // 0:Tactical 1:Shark 2:Skull

    bool web_active = false;
    WebServer* web_server = nullptr;
    Preferences prefs;

    static uint8_t decToBcd(uint8_t val);
    static uint8_t bcdToDec(uint8_t val);

    void rtcWriteByte(uint8_t data, bool release_dat = false);
    uint8_t rtcReadByte();
    void rtcWriteReg(uint8_t cmd, uint8_t val);
    uint8_t rtcReadReg(uint8_t cmd);
    bool rtcReadBurst(uint8_t* out_regs, uint8_t count);

  public:
    void begin();
    static uint8_t daysInMonth(uint16_t year, uint8_t month);

    // DS1302 RTC
    bool readTime(BuroDateTime& out);
    String timeStringHHMM();
    void setTime(const BuroDateTime& dt);
    bool isRtcRunning();

    // MPU6050 I2C (0x68)
    bool isMpuReady() const { return mpu_ready; }
    bool readMpu(BuroMpuData& out);

    // Buzzer (GPIO 18)
    void beep(uint16_t freq = 2200, uint16_t duration_ms = 80);
    void tickScroll();
    void tickSelect();
    void doubleChirp();
    void updateAlarmSiren(uint32_t now_ms, bool active);
    void silenceBuzzer();

    // Themes (0..3) & Boot Splash (0..2)
    uint8_t getThemeId() const { return theme_id; }
    void setThemeId(uint8_t id);
    const BuroTheme& theme() const;
    uint8_t getThemeCount() const { return 4; }

    uint8_t getSplashId() const { return splash_id; }
    void setSplashId(uint8_t id);
    const char* getSplashName(uint8_t id) const;
    uint8_t getSplashCount() const { return 3; }

    // Built-in Web UI (AP: BURO-MARAUDER / buro1234 @ 192.168.4.1)
    bool startWebUI();
    void stopWebUI();
    void handleWebUI();
    bool isWebUIActive() const { return web_active; }
    uint8_t getWebClientCount() const;
};

extern BuroHardware buro_hw;

#endif // MARAUDER_CUSTOM_S3_OVERRIDE
