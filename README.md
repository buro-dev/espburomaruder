<p align="center">
  <img src="assets/buro_logo.jpg" alt="BURO Marauder S3 Logo" width="680" />
</p>

<h1 align="center">BURO Marauder S3</h1>

<p align="center">
  <b>Modded by Burak</b> — Custom <b>ESP32-S3</b> port & Cyber-Tactical UI edition built on top of <a href="https://github.com/justcallmekoko/ESP32Marauder">justcallmekoko/ESP32Marauder</a> (<code>v1.22.0-BURO</code>).
</p>

---

## Tema Önizleme: Cyber-Tactical

| Token | RGB565 | Kullanım |
| :--- | :---: | :--- |
| `BURO_BG` | `0x0000` | Saf siyah karbon arka plan |
| `BURO_PANEL` | `0x10A2` | Koyu slate panel & durum çubuğu |
| `BURO_ORANGE` | `0xFD20` | Ana başlık, aktif seçim çerçevesi & vurgu |
| `BURO_CYAN` | `0x07FF` | İkincil çizgiler, scrollbar & canlı saat |
| `BURO_GREEN` | `0x07E0` | Aktif durum, hizalama & onay göstergesi |
| `BURO_MUTED` | `0x7BEF` | Pasif menü öğeleri |
| `BURO_ALERT` | `0xF800` | Uyarı & hareket alarmı |

## Cihaz Fotoğrafları

<p align="center">
  <img src="assets/device_1.jpg" width="260" alt="BURO Marauder S3 Ön/Üst" />
  <img src="assets/device_2.jpg" width="260" alt="BURO Marauder S3 Alt" />
  <img src="assets/device_3.jpg" width="260" alt="BURO Marauder S3 Arka" />
</p>

---

## Özellikler / Features

### Arayüz & Kişiselleştirme (`#ifdef MARAUDER_CUSTOM_S3_OVERRIDE`)
- **BURO Cyber-Tactical Tema Sistemi** (4 kalıcı tema — `Preferences` üzerinde saklanır):
  - `Cyber-Tactical` *(Neon Turuncu `#FD20` / Elektrik Cyan `#07FF` / Koyu Slate `#10A2`)*
  - `Matrix`
  - `Crimson`
  - `Ice Blue`
- **3 Seçilebilir Açılış Ekranı (Boot Splash)**:
  - `BURO Tactical` *(köşeleri kesik çerçeve, büyük **BURO** başlık, yükleme çubuğu, çift tık buzzer sesi)*
  - `Cyber Shark` *(vektör köpekbalığı & dalga)*
  - `BURO Skull` *(parlayan gözlü kurukafa + **BURO**)*
- **128×160 Kart Düzeni Menü (Titremesiz / Flicker-Free)**:
  - `0..18 px` üst durum çubuğu: solda **BURO**, ortada canlı nabız atan Wi-Fi/BLE durum noktası, sağda **DS1302** canlı `HH:MM` saat.
  - 6 görünür yuvarlatılmış kart satırı, sol 3px vurgu çubuğu ve `>` göstergesi.
  - Sağ kenarda 2px dinamik **Scrollbar** ve en altta **Footer** ipuçları.
  - **Taktik Buzzer Geri Bildirimi**: Gezinmede `1800 Hz / 12 ms`, seçimde `2600 Hz / 25 ms`.

### BURO Tools Alt Menüsü
Harici sensör kütüphanesi kullanmadan (DS1302: 3-wire bit-banging, MPU6050: `<Wire.h>` 400 kHz Fast Mode) çalışan araçlar:

| Araç | Açıklama |
| :--- | :--- |
| **Set Clock** | Joystick ile `HH:MM:SS` ve `DD/MM/YYYY` ayarlayıp DS1302'ye kaydetme |
| **MPU6050 Monitor** | Accel X/Y/Z barları, Gyro X/Y/Z, sıcaklık (`°C`) ve **canlı hareketli/dönen eğim üçgeni** |
| **Motion Alarm** | 3 sn kalibrasyon → `ARMED` → `>0.25g` harekette kırmızı alarm + non-blocking buzzer sireni |
| **Digital Level** | `Pitch` / `Roll` açıları, yapay ufuk & baloncuk; ±1.5° tam düzde yeşil + onay tıkı |
| **Tactical Timer** | `STOPWATCH` (tur/lap kayıtlı) ve `COUNTDOWN` (±30 sn, görsel + sesli alarm) |
| **System Monitor** | Canlı RAM barı, `Uptime`, CPU MHz, Flash MB, Wi-Fi MAC ve çip sıcaklığı |
| **SOS & Tone Gen** | Mors `... --- ...` acil sinyal + 200–5000 Hz ton üreteci |
| **Cyber Snake** | 16×16 ızgaralı klasik yılan oyunu (`SCORE` / kalıcı `BEST`) |
| **Theme / Splash** | Tema ve açılış ekranını anında değiştirip kalıcı kaydetme |
| **Web UI** | `BURO-MARAUDER` (şifre: `buro1234`, `http://192.168.4.1`) yerleşik kontrol paneli |

### Seri Port Komutu
```text
settime YYYY MM DD HH MM
```
Örnek: `settime 2026 12 24 23 15` → `[BURO] Time updated: 2026-12-24 23:15`

---

## Donanım Pin Haritası (ESP32-S3)

### 1.8" TFT Ekran (ST7735 - 128×160 SPI)
| TFT Pini | ESP32-S3 |
| :--- | :--- |
| `TFT_CS` | GPIO 10 |
| `TFT_RST` | GPIO 9 |
| `TFT_DC` | GPIO 8 |
| `TFT_MOSI` | GPIO 11 |
| `TFT_SCLK` | GPIO 12 |
| `VCC / BL` | 3.3V |
| `GND` | Ortak GND |

### Çevre Birimleri
| Modül | Pin | Açıklama |
| :--- | :--- | :--- |
| **Joystick** | `VCC=5`, `X=1`, `Y=2`, `SW=4` | Sanal 3.3V (`HIGH`), ADC X/Y, `INPUT_PULLUP` |
| **MPU6050 (I2C)** | `VCC=13`, `SDA=6`, `SCL=7` | Sanal 3.3V (`HIGH`), `0x68`, 400 kHz |
| **DS1302 RTC** | `VCC=3`, `GND=20`, `CLK=15`, `DAT=16`, `RST=17` | 3-wire bit-banging *(GPIO 20 USB D+ notu: UART üzerinden kullanın)* |
| **Buzzer** | `+=18`, `-=GND` | PWM / `tone()` |

---

## Derleme & Kurulum (Arduino IDE)

1. `User_Setup_custom_s3.h` ve `User_Setup_Select.h` dosyalarını Arduino'nun `libraries/TFT_eSPI/` klasörüne kopyalayın.
2. ESP32 Arduino Core **3.3.12** `platform.txt` içinde `compiler.c.elf.extra_flags=-Wl,-zmuldefs` ayarının bulunduğundan emin olun.
3. Kart ayarları:
   - **Board:** `ESP32S3 Dev Module`
   - **Partition Scheme:** `Huge APP (3MB No OTA/1MB SPIFFS)`
4. `esp32_marauder/esp32_marauder.ino` dosyasını açıp **Upload** edin.

---

## Emeği Geçenler / Credits
- Mod & ESP32-S3 Donanım Uyarlaması: **Burak (`buro-dev`)**
- Temel Proje: [ESP32 Marauder](https://github.com/justcallmekoko/ESP32Marauder) — *JustCallMeKoko*
