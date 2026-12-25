<p align="center">
  <img src="assets/buro_logo.jpg" alt="BURO Marauder S3 Logo" width="700" />
</p>

<h1 align="center">BURO Marauder S3</h1>

<p align="center">
  <b>Modded by Burak (<code>buro-dev</code>)</b> — Özel <b>ESP32-S3</b> portu, <b>Cyber-Tactical</b> arayüzü ve donanım araçlarıyla genişletilmiş <a href="https://github.com/justcallmekoko/ESP32Marauder">ESP32 Marauder</a> sürümü.
</p>

<p align="center">
  <img alt="Version" src="https://img.shields.io/badge/version-v1.22.0--BURO-ff9900?style=flat-square" />
  <img alt="Platform" src="https://img.shields.io/badge/platform-ESP32--S3%20%7C%20M5Stack%20%7C%20CYD-00ffff?style=flat-square" />
  <img alt="License" src="https://img.shields.io/badge/license-MIT-00e676?style=flat-square" />
  <a href="https://buro-dev.github.io/espburomaruder/"><img alt="Web Flasher" src="https://img.shields.io/badge/Web%20Flasher-Live-ff9900?style=flat-square" /></a>
</p>

---

## Cihaz Fotoğrafları

<p align="center">
  <img src="assets/device_1.jpg" width="260" alt="BURO Marauder S3 Ön/Üst" />
  <img src="assets/device_2.jpg" width="260" alt="BURO Marauder S3 Alt" />
  <img src="assets/device_3.jpg" width="260" alt="BURO Marauder S3 Arka" />
</p>

---

## İçindekiler
- [Web Flasher](#web-flasher)
- [Özellikler](#özellikler)
- [Tema: Cyber-Tactical](#tema-cyber-tactical)
- [BURO Full S3 Pin Şeması](#buro-full-s3-pin-şeması)
- [Desteklenen Tüm Portlar & Kartlar](#desteklenen-tüm-portlar--kartlar)
- [Seri Port & Wi-Fi Bağlanma Rehberi](#seri-port--wi-fi-bağlanma-rehberi)
- [Arduino IDE Kurulum & Derleme](#arduino-ide-kurulum--derleme)
- [Yasal Uyarı](#yasal-uyarı)
- [Lisans & Credits](#lisans--credits)

---

## Web Flasher

Tarayıcıdan (Chrome / Edge) tek tıkla yüklemek için:
- **Canlı Site (GitHub Pages):** https://buro-dev.github.io/espburomaruder/
- **Yerel Kullanım:** `web_flasher/start_flasher.bat` dosyasına çift tıkla → `http://localhost:8000` açılır.

---

## Özellikler

### 1. Marauder Ana Özellikleri
- **Wi-Fi:** AP/Station tarama, Probe / Beacon / Deauth / EAPOL sniff, Packet Monitor, Channel Analyzer, Ping & Port Scan, Evil Portal, Beacon/Deauth/Probe/Rickroll test saldırıları, `Join WiFi` & kayıtlı ağlar.
- **Bluetooth (BLE):** Cihaz tarama, AirTag / Flipper / Tracker algılama, BLE Spam, Fox Hunt sinyal takibi.
- **Recon:** Otomatik Wi-Fi & BLE keşif modu.
- **Device & CLI:** Cihaz bilgisi (`BURO - Modded by Burak`), ayarlar, parlaklık, reboot ve tam Serial CLI kontrolü.

### 2. Özel BURO Özellikleri (`#ifdef MARAUDER_CUSTOM_S3_OVERRIDE`)
- **Titremesiz 128×160 Kart Menü:** 6 satırlı yuvarlatılmış kart tasarımı, sol 3px vurgu çubuğu, `>` oku, dinamik 2px scrollbar ve alt footer ipuçları.
- **Canlı Durum Çubuğu (`0..18 px`):** Solda `BURO`, ortada nabız atan Wi-Fi/BLE durum noktası, sağda **DS1302** canlı `HH:MM` saati.
- **4 Kalıcı Tema (`Preferences`):** `Cyber-Tactical`, `Matrix`, `Crimson`, `Ice Blue`.
- **3 Açılış Ekranı (Boot Splash):** `BURO Tactical`, `Cyber Shark`, `BURO Skull` + çift tık buzzer sesi.
- **Taktik Buzzer Geri Bildirimi:** Gezinmede `1800 Hz / 12 ms`, seçimde `2600 Hz / 25 ms`.
- **Hız & Kararlılık:** 400 kHz I2C Fast Mode, DS1302 500 ms önbellek, sıfır use-after-free menü geçişi.

### 3. BURO Tools Alt Menüsü (Harici Kütüphanesiz)

| Araç | Açıklama |
| :--- | :--- |
| **Set Clock** | Joystick ile `HH:MM:SS` ve `DD/MM/YYYY` ayarlayıp DS1302'ye kaydetme |
| **MPU6050 Monitor** | Accel X/Y/Z barları, Gyro X/Y/Z, sıcaklık (`°C`) ve **hareketli eğim üçgeni** |
| **Motion Alarm** | 3 sn kalibrasyon → `ARMED` → `>0.25g` harekette kırmızı alarm + siren |
| **Digital Level** | `Pitch` / `Roll` yapay ufuk & baloncuk; ±1.5° düzde yeşil + onay tıkı |
| **Tactical Timer** | Tur kayıtlı kronometre (`STOPWATCH`) + alarmlı geri sayım (`COUNTDOWN`) |
| **System Monitor** | Canlı RAM barı, `Uptime`, CPU MHz, Flash MB, Wi-Fi MAC ve sıcaklık |
| **SOS & Tone Gen** | Mors `... --- ...` acil flaşör + 200–5000 Hz ton üreteci |
| **Cyber Snake** | 16×16 ızgaralı klasik yılan oyunu (`SCORE` / kalıcı `BEST`) |
| **Theme / Splash** | Tema ve açılış ekranını anında değiştirip kalıcı kaydetme |
| **Web UI** | `BURO-MARAUDER` (şifre: `buro1234`, `http://192.168.4.1`) kontrol paneli |

---

## Tema: Cyber-Tactical

| Token | RGB565 | Kullanım |
| :--- | :---: | :--- |
| `BURO_BG` | `0x0000` | Saf siyah karbon arka plan |
| `BURO_PANEL` | `0x10A2` | Koyu slate panel & durum çubuğu |
| `BURO_ORANGE` | `0xFD20` | Ana başlık, aktif seçim çerçevesi & vurgu |
| `BURO_CYAN` | `0x07FF` | İkincil çizgiler, scrollbar & canlı saat |
| `BURO_GREEN` | `0x07E0` | Aktif durum, hizalama & onay göstergesi |
| `BURO_MUTED` | `0x7BEF` | Pasif menü öğeleri |
| `BURO_ALERT` | `0xF800` | Uyarı & hareket alarmı |

---

## BURO Full S3 Pin Şeması

```mermaid
flowchart LR
  S3["ESP32-S3"]

  subgraph TFT["1.8 inch ST7735 (SPI 128x160)"]
    T1["CS: 10 | RST: 9 | DC: 8"]
    T2["MOSI: 11 | SCLK: 12 | BL: 3.3V"]
  end

  subgraph JOY["Analog Joystick"]
    J1["VCC: 5 HIGH | SW: 4 PULLUP"]
    J2["X: 1 ADC | Y: 2 ADC"]
  end

  subgraph MPU["MPU6050 (I2C 0x68)"]
    M1["VCC: 13 HIGH | GND: Common"]
    M2["SDA: 6 | SCL: 7 (400 kHz)"]
  end

  subgraph RTC["DS1302 RTC (3-Wire)"]
    R1["VCC: 3 HIGH | GND: 20 LOW"]
    R2["CLK: 15 | DAT: 16 | RST: 17"]
  end

  subgraph BUZ["Buzzer (PWM)"]
    B1["+ : GPIO 18 | - : GND"]
  end

  S3 --> TFT
  S3 --> JOY
  S3 --> MPU
  S3 --> RTC
  S3 --> BUZ
```

> **Donanım Notu:** `GPIO 20` ESP32-S3'te dahili **USB D+** hattıdır. `RTC_GND=20` kullanırken kartı UART köprüsü (CH340/CP2102) üzerinden programlayın.

---

## Desteklenen Tüm Portlar & Kartlar

`esp32_marauder/configs.h` ve kök klasördeki `User_Setup_*.h` dosyalarıyla aşağıdaki kartlar desteklenir:

| Port / Kart | Config Makrosu | Setup Dosyası | Ekran / Giriş |
| :--- | :--- | :--- | :--- |
| **BURO Full S3** *(Özel)* | `MARAUDER_CUSTOM_S3` | `User_Setup_custom_s3.h` | 1.8" ST7735 `128×160` + Analog Joystick + MPU6050 + DS1302 + Buzzer |
| **BURO Lite S3 (Smoochiee)** *(Ayrı klasör)* | `MARAUDER_SMOOCHIEE_LITE` | `User_Setup_smoochiee_s3.h` | 2.4" ILI9341 `240×320` veya 1.47" ST7789 `172×320` + 5-Yönlü Buton (`SEL=0, UP=41, DW=40, R=38, L=39`) |
| **M5Stack Cardputer** | `MARAUDER_CARDPUTER` | `User_Setup_marauder_m5cardputer.h` | 1.14" ST7789 `135×240` + Klavye |
| **M5Stack Cardputer ADV** | `MARAUDER_CARDPUTER_ADV` | `User_Setup_marauder_m5cardputer_adv.h` | 1.14" ST7789 `135×240` + Klavye |
| **M5StickC Plus** | `MARAUDER_M5STICKC` | `User_Setup_marauder_m5stickc.h` | 1.14" ST7789 `135×240` + 2 Buton |
| **M5StickC Plus2** | `MARAUDER_M5STICKCP2` | `User_Setup_marauder_m5stickcp2.h` | 1.14" ST7789 `135×240` + 2 Buton |
| **M5Stack Core2 for AWS** | `MARAUDER_M5STACK_CORE2_AWS` | `User_Setup_m5stack_core2_aws.h` | 2.0" ILI9342 `320×240` + Dokunmatik |
| **CYD 2432S028 / 2USB** | `MARAUDER_CYD_MICRO` / `2USB` | `User_Setup_cyd_micro.h` / `2usb.h` | 2.8" ILI9341 `320×240` + Dokunmatik |
| **CYD 3.5" / Guition** | `MARAUDER_CYD_3_5_INCH` / `GUITION` | `User_Setup_cyd_3_5_inch.h` / `guition.h` | 3.5" / 2.4" Dokunmatik |
| **Marauder Mini / v6 / v7** | `MARAUDER_MINI` / `V6` / `V7` | `User_Setup_marauder_mini.h` | ST7735 / ILI9341 |

> **Port Değiştirme:** `esp32_marauder/configs.h` dosyasının üst kısmında sadece kullanmak istediğin `#define MARAUDER_...` satırını açıp ilgili `User_Setup_*.h` dosyasını `TFT_eSPI/User_Setup_Select.h` içinde seçmen yeterlidir.

---

## Seri Port & Wi-Fi Bağlanma Rehberi

### Menüden Wi-Fi Bağlama
- `WiFi → General → Join WiFi` *(mini klavye ile ağ seç & şifre gir)*
- `WiFi → General → Join Saved WiFi` *(kayıtlı ağa tek tıkla bağlan)*
- `WiFi → General → Manage Saved WiFi` *(kayıtlı ağları yönet)*

### Seri Port Komutları (`115200 baud`)
```text
help                          # Tüm komutları listele (BURO banner ile)
info                          # Cihaz bilgisi (BURO - Modded by Burak)
scanap                        # Çevredeki Wi-Fi ağlarını tara
list -a                       # Bulunan ağların indekslerini göster
join -a <INDEX> -p <SIFRE>    # Seçili Wi-Fi ağına bağlan
settime YYYY MM DD HH MM      # DS1302 saat/tarihini güncelle
```

---

## Arduino IDE Kurulum & Derleme

### Gerekli Kütüphaneler
- `TFT_eSPI` (`2.5.43`)
- `NimBLE-Arduino` (`2.6.1`)
- `ArduinoJson` (`6.21.5`)
- `AsyncTCP` (`3.4.8`) & `ESPAsyncWebServer` (`3.8.1`)
- `ESP32Ping` (`1.6`)
- `LinkedList` (`1.3.3`)
- `MicroNMEA` (`2.0.6`)
- `EspSoftwareSerial` (`8.1.0`)
- `JPEGDecoder`, `XPT2046_Touchscreen`, `Adafruit BusIO`, `Adafruit NeoPixel`, `Adafruit MAX1704X`, `Adafruit_TCA8418`

### Adımlar
1. `User_Setup_custom_s3.h` ve `User_Setup_Select.h` dosyalarını Arduino'nun `libraries/TFT_eSPI/` klasörüne kopyalayın.
2. ESP32 Core **3.3.12** `platform.txt` dosyasında şu satırı ekleyin:
   ```text
   compiler.c.elf.extra_flags=-Wl,-zmuldefs
   ```
3. Arduino IDE ayarları:
   - **Board:** `ESP32S3 Dev Module`
   - **Partition Scheme:** `Huge APP (3MB No OTA/1MB SPIFFS)`
4. `esp32_marauder/esp32_marauder.ino` dosyasını açıp **Upload** edin.

---

## Yasal Uyarı

Bu proje yalnızca **eğitim, araştırma ve izinli ağ güvenliği testleri** içindir. Başkasına ait ağ veya cihazlarda izinsiz kullanım yasa dışıdır ve tüm sorumluluk kullanıcıya aittir.

---

## Lisans & Credits

Bu proje [MIT Lisansı](LICENSE) altında lisanslanmıştır.
- **BURO Marauder S3 Modu & Donanım Uyarlaması:** Copyright (c) 2026 **Burak (`buro-dev`)**
- **Temel Proje:** Copyright (c) 2020 **JustCallMeKoko** — [ESP32Marauder](https://github.com/justcallmekoko/ESP32Marauder)
