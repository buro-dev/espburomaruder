#include "BuroHardware.h"

#ifdef MARAUDER_CUSTOM_S3_OVERRIDE

#include <FS.h>
#include <WebServer.h>

#define MPU6050_ADDR 0x68

BuroHardware buro_hw;

static const BuroTheme BURO_THEMES[4] = {
  // 0: Cyber-Tactical (default requested palette)
  { "Cyber-Tactical", BURO_BG, BURO_PANEL, BURO_ORANGE, BURO_CYAN,   BURO_GREEN, BURO_MUTED, BURO_ALERT },
  // 1: Matrix Green
  { "Matrix",         0x0000,  0x0180,     0x07E0,      0x05E0,      0x07FF,     0x3B06,     0xF800     },
  // 2: Crimson Alert
  { "Crimson",        0x0000,  0x1800,     0xF800,      0xFD20,      0x07E0,     0x7BEF,     0xFFE0     },
  // 3: Ice Cyber
  { "Ice Blue",       0x0000,  0x00C6,     0x07FF,      0x3C7F,      0x07E0,     0x7BEF,     0xF800     }
};

static const char* BURO_SPLASH_NAMES[3] = {
  "BURO Tactical",
  "Cyber Shark",
  "BURO Skull"
};

uint8_t BuroHardware::decToBcd(uint8_t val) {
  return (uint8_t)(((val / 10) << 4) | (val % 10));
}

uint8_t BuroHardware::bcdToDec(uint8_t val) {
  return (uint8_t)(((val >> 4) * 10) + (val & 0x0F));
}

uint8_t BuroHardware::daysInMonth(uint16_t year, uint8_t month) {
  static const uint8_t kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12) return 31;
  if (month == 2) {
    bool leap = ((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0);
    return leap ? 29 : 28;
  }
  return kDays[month - 1];
}

void BuroHardware::rtcWriteByte(uint8_t data) {
  pinMode(RTC_DAT, OUTPUT);
  for (uint8_t i = 0; i < 8; ++i) {
    digitalWrite(RTC_DAT, (data & 0x01) ? HIGH : LOW);
    delayMicroseconds(2);
    digitalWrite(RTC_CLK, HIGH);
    delayMicroseconds(2);
    digitalWrite(RTC_CLK, LOW);
    delayMicroseconds(2);
    data >>= 1;
  }
}

uint8_t BuroHardware::rtcReadByte() {
  uint8_t val = 0;
  pinMode(RTC_DAT, INPUT);
  for (uint8_t i = 0; i < 8; ++i) {
    if (digitalRead(RTC_DAT)) {
      val |= (1 << i);
    }
    digitalWrite(RTC_CLK, HIGH);
    delayMicroseconds(2);
    digitalWrite(RTC_CLK, LOW);
    delayMicroseconds(2);
  }
  return val;
}

void BuroHardware::rtcWriteReg(uint8_t cmd, uint8_t val) {
  digitalWrite(RTC_CLK, LOW);
  digitalWrite(RTC_RST, HIGH);
  delayMicroseconds(4);
  rtcWriteByte(cmd);
  rtcWriteByte(val);
  digitalWrite(RTC_RST, LOW);
  delayMicroseconds(4);
}

uint8_t BuroHardware::rtcReadReg(uint8_t cmd) {
  digitalWrite(RTC_CLK, LOW);
  digitalWrite(RTC_RST, HIGH);
  delayMicroseconds(4);
  rtcWriteByte(cmd);
  uint8_t val = rtcReadByte();
  digitalWrite(RTC_RST, LOW);
  delayMicroseconds(4);
  return val;
}

static BuroDateTime s_cached_dt = {2026, 12, 24, 23, 0, 0};
static bool s_cached_dt_valid = false;
static uint32_t s_cached_dt_ms = 0;

void BuroHardware::begin() {
  // Load saved UI preferences (theme + boot splash)
  prefs.begin("buro", false);
  theme_id = prefs.getUChar("theme", 0);
  if (theme_id >= 4) theme_id = 0;
  splash_id = prefs.getUChar("splash", 0);
  if (splash_id >= 3) splash_id = 0;

  // Power virtual rails
  pinMode(JOY_VCC, OUTPUT);
  digitalWrite(JOY_VCC, HIGH);
  pinMode(MPU_VCC, OUTPUT);
  digitalWrite(MPU_VCC, HIGH);
  pinMode(RTC_VCC, OUTPUT);
  digitalWrite(RTC_VCC, HIGH);
  // Note: GPIO 20 is ESP32-S3 native USB D+; safe when using UART bridge
  pinMode(RTC_GND, OUTPUT);
  digitalWrite(RTC_GND, LOW);

  // DS1302 pin setup
  pinMode(RTC_CLK, OUTPUT);
  digitalWrite(RTC_CLK, LOW);
  pinMode(RTC_RST, OUTPUT);
  digitalWrite(RTC_RST, LOW);
  pinMode(RTC_DAT, INPUT);

  // Buzzer setup
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Analog Joystick ADC
  analogReadResolution(12);

  // Allow peripherals to stabilize
  delay(30);

  // Wake MPU6050 (0x68) on 400 kHz I2C Fast Mode
  Wire.begin(MPU_SDA, MPU_SCL);
  Wire.setClock(400000);
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  uint8_t err = Wire.endTransmission(true);
  if (err == 0) {
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x1C);
    Wire.write(0x00);
    Wire.endTransmission(true);
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x1B);
    Wire.write(0x00);
    Wire.endTransmission(true);
    mpu_ready = true;
    Serial.println(F("[BURO] MPU6050 initialized (0x68)"));
  } else {
    mpu_ready = false;
    Serial.printf("[BURO] MPU6050 not detected (err=%u)\n", err);
  }

  // Check DS1302 oscillator / validity
  uint8_t sec_raw = rtcReadReg(0x81);
  BuroDateTime dt;
  bool valid = readTime(dt);
  if ((sec_raw & 0x80) || !valid) {
    BuroDateTime def = {2026, 12, 24, 23, 0, 0};
    setTime(def);
    Serial.println(F("[BURO] DS1302 initialized to default: 2026-12-24 23:00:00"));
  } else {
    Serial.printf("[BURO] DS1302 ready: %04u-%02u-%02u %02u:%02u:%02u\n",
                  dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second);
  }
}

bool BuroHardware::isRtcRunning() {
  return (rtcReadReg(0x81) & 0x80) == 0;
}

bool BuroHardware::readTime(BuroDateTime& out) {
  uint32_t now_ms = millis();
  if (s_cached_dt_valid && (now_ms - s_cached_dt_ms < 500)) {
    out = s_cached_dt;
    return true;
  }

  uint8_t sec_raw  = rtcReadReg(0x81);
  uint8_t min_raw  = rtcReadReg(0x83);
  uint8_t hour_raw = rtcReadReg(0x85);
  uint8_t day_raw  = rtcReadReg(0x87);
  uint8_t mon_raw  = rtcReadReg(0x89);
  uint8_t yr_raw   = rtcReadReg(0x8D);

  out.second = bcdToDec(sec_raw & 0x7F);
  out.minute = bcdToDec(min_raw & 0x7F);
  if (hour_raw & 0x80) {
    uint8_t h = bcdToDec(hour_raw & 0x1F);
    if (hour_raw & 0x20) {
      if (h < 12) h += 12;
    } else if (h == 12) {
      h = 0;
    }
    out.hour = h;
  } else {
    out.hour = bcdToDec(hour_raw & 0x3F);
  }
  out.day   = bcdToDec(day_raw & 0x3F);
  out.month = bcdToDec(mon_raw & 0x1F);
  out.year  = (uint16_t)(2000 + bcdToDec(yr_raw));

  if (out.second > 59 || out.minute > 59 || out.hour > 23 ||
      out.month < 1 || out.month > 12 || out.year < 2000 || out.year > 2099 ||
      out.day < 1 || out.day > daysInMonth(out.year, out.month)) {
    s_cached_dt_valid = false;
    return false;
  }
  s_cached_dt = out;
  s_cached_dt_valid = true;
  s_cached_dt_ms = now_ms;
  return true;
}

void BuroHardware::setTime(const BuroDateTime& dt) {
  uint16_t full_yr = (dt.year >= 2000 && dt.year <= 2099) ? dt.year : 2026;
  uint8_t yr = (uint8_t)(full_yr - 2000);
  uint8_t mo = constrain(dt.month, 1, 12);
  uint8_t da = constrain(dt.day, 1, daysInMonth(full_yr, mo));
  uint8_t ho = (dt.hour <= 23) ? dt.hour : 0;
  uint8_t mi = (dt.minute <= 59) ? dt.minute : 0;
  uint8_t se = (dt.second <= 59) ? dt.second : 0;

  rtcWriteReg(0x8E, 0x00);
  rtcWriteReg(0x80, decToBcd(se) & 0x7F);
  rtcWriteReg(0x82, decToBcd(mi));
  rtcWriteReg(0x84, decToBcd(ho) & 0x3F);
  rtcWriteReg(0x86, decToBcd(da));
  rtcWriteReg(0x88, decToBcd(mo));
  rtcWriteReg(0x8C, decToBcd(yr));
  rtcWriteReg(0x8E, 0x80);
  s_cached_dt_valid = false;
}

bool BuroHardware::readMpu(BuroMpuData& out) {
  out.ok = false;
  if (!mpu_ready) return false;

  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;

  uint8_t got = Wire.requestFrom((uint8_t)MPU6050_ADDR, (uint8_t)14, (uint8_t)true);
  if (got < 14) return false;

  int16_t raw_ax = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t raw_ay = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t raw_az = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t raw_t  = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t raw_gx = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t raw_gy = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t raw_gz = (int16_t)((Wire.read() << 8) | Wire.read());

  out.ax = raw_ax / 16384.0f;
  out.ay = raw_ay / 16384.0f;
  out.az = raw_az / 16384.0f;
  out.temp_c = raw_t / 340.0f + 36.53f;
  out.gx = raw_gx / 131.0f;
  out.gy = raw_gy / 131.0f;
  out.gz = raw_gz / 131.0f;
  out.ok = true;
  return true;
}

void BuroHardware::beep(uint16_t freq, uint16_t duration_ms) {
  tone(BUZZER_PIN, freq, duration_ms);
  delay(duration_ms + 10);
  noTone(BUZZER_PIN);
}

void BuroHardware::tickScroll() {
  tone(BUZZER_PIN, 1800, 12);
}

void BuroHardware::tickSelect() {
  tone(BUZZER_PIN, 2600, 25);
}

void BuroHardware::doubleChirp() {
  tone(BUZZER_PIN, 2000, 45);
  delay(75);
  tone(BUZZER_PIN, 2700, 55);
  delay(65);
  noTone(BUZZER_PIN);
}

void BuroHardware::updateAlarmSiren(uint32_t now_ms, bool active) {
  if (!active) {
    if (siren_state) {
      silenceBuzzer();
    }
    return;
  }
  if (now_ms - siren_last_ms >= 180) {
    siren_last_ms = now_ms;
    siren_state = !siren_state;
    tone(BUZZER_PIN, siren_state ? 2600 : 1750);
  }
}

void BuroHardware::silenceBuzzer() {
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, LOW);
  siren_state = false;
}

void BuroHardware::setThemeId(uint8_t id) {
  theme_id = id % 4;
  prefs.putUChar("theme", theme_id);
}

const BuroTheme& BuroHardware::theme() const {
  return BURO_THEMES[theme_id < 4 ? theme_id : 0];
}

void BuroHardware::setSplashId(uint8_t id) {
  splash_id = id % 3;
  prefs.putUChar("splash", splash_id);
}

const char* BuroHardware::getSplashName(uint8_t id) const {
  return BURO_SPLASH_NAMES[id < 3 ? id : 0];
}

// ---------- Built-in Web UI ----------
static const char BURO_WEB_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BURO Marauder</title>
<style>
body{background:#000;color:#0ff;font-family:monospace;margin:0;padding:16px;text-align:center}
.card{background:#101418;border:1px solid #ff9900;border-radius:10px;padding:14px;margin:10px auto;max-width:380px}
h1{color:#ff9900;margin:4px 0;letter-spacing:3px}
.sub{color:#0f0;font-size:12px}
button{background:#101418;color:#0ff;border:1px solid #0ff;border-radius:6px;padding:8px 12px;margin:4px;cursor:pointer}
button:hover{background:#ff9900;color:#000;border-color:#ff9900}
.val{color:#fff}
</style></head><body>
<h1>BURO</h1><div class="sub">MARAUDER S3 | MODDED BY BURAK</div>
<div class="card"><b>CLOCK:</b> <span class="val" id="clk">--:--:--</span><br>
<b>DATE:</b> <span class="val" id="dt">----/--/--</span></div>
<div class="card"><b>ACCEL (g):</b> <span class="val" id="acc">-</span><br>
<b>GYRO (d/s):</b> <span class="val" id="gyr">-</span><br>
<b>TEMP:</b> <span class="val" id="tmp">-</span> C</div>
<div class="card"><b>THEME</b><br>
<button onclick="fetch('/api/theme?id=0')">Tactical</button>
<button onclick="fetch('/api/theme?id=1')">Matrix</button>
<button onclick="fetch('/api/theme?id=2')">Crimson</button>
<button onclick="fetch('/api/theme?id=3')">Ice</button></div>
<div class="card"><b>BOOT SPLASH</b><br>
<button onclick="fetch('/api/splash?id=0')">Tactical</button>
<button onclick="fetch('/api/splash?id=1')">Shark</button>
<button onclick="fetch('/api/splash?id=2')">Skull</button></div>
<div class="card"><button onclick="fetch('/api/beep')">BUZZER TEST</button></div>
<script>
async function poll(){
 try{
  const r=await fetch('/api/status');const j=await r.json();
  document.getElementById('clk').textContent=j.time;
  document.getElementById('dt').textContent=j.date;
  document.getElementById('acc').textContent=j.ax+', '+j.ay+', '+j.az;
  document.getElementById('gyr').textContent=j.gx+', '+j.gy+', '+j.gz;
  document.getElementById('tmp').textContent=j.temp;
 }catch(e){}
}
poll();setInterval(poll,1000);
</script></body></html>
)HTML";

bool BuroHardware::startWebUI() {
  if (web_active) return true;
  WiFi.disconnect(true);
  delay(50);
  if (!WiFi.mode(WIFI_AP)) return false;
  bool ok = WiFi.softAP("BURO-MARAUDER", "buro1234");
  if (!ok) {
    WiFi.mode(WIFI_OFF);
    return false;
  }

  if (!web_server) {
    web_server = new WebServer(80);
  }
  web_server->on("/", [this]() {
    web_server->send_P(200, "text/html", BURO_WEB_HTML);
  });
  web_server->on("/api/status", [this]() {
    BuroDateTime dt = {2026, 12, 24, 0, 0, 0};
    readTime(dt);
    BuroMpuData m = {};
    readMpu(m);
    char json[220];
    snprintf(json, sizeof(json),
      "{\"time\":\"%02u:%02u:%02u\",\"date\":\"%04u-%02u-%02u\","
      "\"ax\":\"%.2f\",\"ay\":\"%.2f\",\"az\":\"%.2f\","
      "\"gx\":\"%.0f\",\"gy\":\"%.0f\",\"gz\":\"%.0f\",\"temp\":\"%.1f\","
      "\"theme\":%u,\"splash\":%u}",
      dt.hour, dt.minute, dt.second, dt.year, dt.month, dt.day,
      m.ax, m.ay, m.az, m.gx, m.gy, m.gz, m.temp_c, theme_id, splash_id);
    web_server->send(200, "application/json", json);
  });
  web_server->on("/api/theme", [this]() {
    if (web_server->hasArg("id")) {
      setThemeId((uint8_t)web_server->arg("id").toInt());
    }
    tickSelect();
    web_server->send(200, "text/plain", "OK");
  });
  web_server->on("/api/splash", [this]() {
    if (web_server->hasArg("id")) {
      setSplashId((uint8_t)web_server->arg("id").toInt());
    }
    tickSelect();
    web_server->send(200, "text/plain", "OK");
  });
  web_server->on("/api/beep", [this]() {
    doubleChirp();
    web_server->send(200, "text/plain", "OK");
  });
  web_server->begin();
  web_active = true;
  Serial.println(F("[BURO] Web UI started: AP=BURO-MARAUDER PASS=buro1234 IP=192.168.4.1"));
  return true;
}

void BuroHardware::stopWebUI() {
  if (!web_active) return;
  if (web_server) {
    web_server->stop();
  }
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  web_active = false;
  Serial.println(F("[BURO] Web UI stopped"));
}

void BuroHardware::handleWebUI() {
  if (web_active && web_server) {
    web_server->handleClient();
  }
}

uint8_t BuroHardware::getWebClientCount() const {
  return web_active ? WiFi.softAPgetStationNum() : 0;
}

#endif // MARAUDER_CUSTOM_S3_OVERRIDE
