<p align="center">
  <img src="assets/buro_logo.jpg" alt="BURO Marauder S3 Logo" width="700" />
</p>

<h1 align="center">BURO Marauder S3</h1>

<p align="center">
  <b>Modded by Burak (<code>buro-dev</code>)</b> — Özel <b>ESP32-S3</b> portu, <b>Cyber-Tactical</b> arayüzü ve donanım araçlarıyla genişletilmiş <a href="https://github.com/justcallmekoko/ESP32Marauder">ESP32 Marauder</a> sürümü.
</p>

<p align="center">
  <img alt="Version" src="https://img.shields.io/badge/version-v1.22.2--BURO-ff9900?style=flat-square" />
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
- [Python Build & Flash Manager](#python-build--flash-manager)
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

## Python Build & Flash Manager

Ekstra Python paketi gerektirmeden (`stdlib`), **`arduino-cli` + ESP32 Core `3.3.12` + `platform.txt` `-Wl,-zmuldefs` yaması + tüm kütüphaneleri** otomatik kurup, seçtiğin kartı **derleyip** ve **seri porttan yükleyen** yönetici araç:

- **Windows (Çift Tık):** Kök klasördeki **`buro_manager.bat`** dosyasını çalıştır.
- **Komut Satırı (Etkileşimli Türkçe Menü):**
  ```bash
  python tools/buro_manager.py
  ```
- **Doğrudan Komutlar (CLI):**
  ```bash
  python tools/buro_manager.py --status                       # Ortam, yama ve TFT_eSPI senkron kontrolü
  python tools/buro_manager.py --setup                        # arduino-cli + ESP32 3.3.12 + kütüphaneler + yama
  python tools/buro_manager.py --build --target buro_full     # Derle -> out/buro_full/*.bin
  python tools/buro_manager.py --flash --target buro_full     # Bağlı porta yükle (otomatik port algılama)
  python tools/buro_manager.py --all --target buro_full       # Tek komutla: Kur -> Derle -> Flashla
  python tools/buro_manager.py --monitor --port COM5          # 115200 baud Serial Monitor
  python tools/buro_manager.py --list-ports                   # 13 desteklenen kart profilini listele
  ```
- Derleme sırasında `configs.h` ve `User_Setup_Select.h` otomatik ayarlanır ve işlem bitince (hata olsa bile) **`try/finally` ile eski haline döndürülür**.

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

Toplam **18 benzersiz GPIO** kullanılır (**0 çakışma**). Tüm `TFT_eSPI` pinleri `User_Setup_custom_s3.h` ile birebir eşleşir; `SD`, `GPS`, `Battery` ve `NeoPixel` bu özel S3 yapısında pin çakışmasını önlemek için devre dışıdır (`SD_CS = -1`, `JOY_SW = 4`).

### 1. Görsel Bağlantı Diyagramı (Mermaid)

```mermaid
flowchart LR
  subgraph ESP["ESP32-S3 DevKit (240 MHz)"]
    direction TB
    P10["GPIO 10 (HSPI CS)"]
    P9["GPIO 9 (RST)"]
    P8["GPIO 8 (DC/A0)"]
    P11["GPIO 11 (HSPI MOSI)"]
    P12["GPIO 12 (HSPI SCLK)"]
    P3V["3.3V (Gercek)"]
    PGND["GND (Ortak)"]

    P5["GPIO 5 (Sanal 3.3V)"]
    P1["GPIO 1 (ADC1_CH0)"]
    P2["GPIO 2 (ADC1_CH1)"]
    P4["GPIO 4 (INPUT_PULLUP)"]

    P13["GPIO 13 (Sanal 3.3V)"]
    P6["GPIO 6 (I2C SDA)"]
    P7["GPIO 7 (I2C SCL)"]

    P3["GPIO 3 (Sanal 3.3V)"]
    P20["GPIO 20 (Sanal GND)"]
    P15["GPIO 15 (CLK)"]
    P16["GPIO 16 (DAT)"]
    P17["GPIO 17 (RST/CE)"]

    P18["GPIO 18 (PWM / tone)"]
  end

  subgraph TFT["1.8 inch ST7735 TFT (SPI 128x160 @ 20 MHz)"]
    T_CS["CS"]
    T_RST["RESET"]
    T_DC["DC / A0"]
    T_MOSI["SDA / MOSI"]
    T_SCLK["SCL / SCLK"]
    T_VCC["VCC + BL (LED)"]
    T_GND["GND"]
  end

  subgraph JOY["Analog Joystick (12-bit ADC)"]
    J_VCC["+5V / VCC"]
    J_X["VRX (Sol/Sag)"]
    J_Y["VRY (Yukari/Asagi)"]
    J_SW["SW (Orta Tus)"]
    J_GND["GND"]
  end

  subgraph MPU["MPU6050 (I2C 0x68 @ 400 kHz)"]
    M_VCC["VCC"]
    M_SDA["SDA"]
    M_SCL["SCL"]
    M_GND["GND"]
  end

  subgraph RTC["DS1302 RTC (3-Wire Bit-Bang)"]
    R_VCC["VCC"]
    R_GND["GND"]
    R_CLK["CLK / SCLK"]
    R_DAT["DAT / I-O"]
    R_RST["RST / CE"]
  end

  subgraph BUZ["Pasif Buzzer"]
    B_POS["(+) Sinyal"]
    B_NEG["(-) GND"]
  end

  P10 -->|SPI CS| T_CS
  P9  -->|Reset| T_RST
  P8  -->|D/C| T_DC
  P11 -->|MOSI| T_MOSI
  P12 -->|SCLK| T_SCLK
  P3V -->|3.3V| T_VCC
  PGND --> T_GND

  P5  -->|HIGH| J_VCC
  P1  -->|ADC1| J_X
  P2  -->|ADC1| J_Y
  P4  -->|LOW Aktif| J_SW
  PGND --> J_GND

  P13 -->|HIGH| M_VCC
  P6  -->|I2C SDA| M_SDA
  P7  -->|I2C SCL| M_SCL
  PGND --> M_GND

  P3  -->|HIGH| R_VCC
  P20 -->|LOW| R_GND
  P15 -->|CLK| R_CLK
  P16 <-->|I/O| R_DAT
  P17 -->|CE| R_RST

  P18 -->|PWM| B_POS
  PGND --> B_NEG
```

### 2. Hızlı ASCII Kablolama Şeması

```text
                    +----------------------------+
   [ST7735 1.8"]    |         ESP32-S3           |    [DS1302 RTC]
   CS   <-----------| GPIO 10           GPIO 3   |---> VCC (Sanal 3.3V / HIGH)
   RST  <-----------| GPIO 9            GPIO 20  |---> GND (Sanal GND  / LOW)*
   DC   <-----------| GPIO 8            GPIO 15  |---> CLK (SCLK)
   MOSI <-----------| GPIO 11           GPIO 16  |<--> DAT (I/O)
   SCLK <-----------| GPIO 12           GPIO 17  |---> RST (CE)
   VCC/BL <---------| 3.3V (Gercek)              |
   GND  <-----------| GND (Ortak)                |    [Buzzer]
                    |                   GPIO 18  |---> (+) Sinyal (PWM / tone)
   [Analog Joy]     |                   GND      |---> (-) Ortak GND
   VCC  <-----------| GPIO 5 (Sanal HIGH)        |
   VRX  ----------->| GPIO 1 (ADC1)              |    [MPU6050 0x68]
   VRY  ----------->| GPIO 2 (ADC1)     GPIO 13  |---> VCC (Sanal 3.3V / HIGH)
   SW   ----------->| GPIO 4 (PULLUP)   GPIO 6   |<--> SDA (I2C 400 kHz)
   GND  <-----------| GND (Ortak)       GPIO 7   |---> SCL (I2C 400 kHz)
                    |                   GND      |---> GND (Ortak)
                    +----------------------------+
   * GPIO 20 dahili USB D+ pinidir -> UART (CH340/CP2102) uzerinden yukleyin.
   * GPIO 42 (eski MPU_GND) artik bostadir.
```

### 3. Modül Bazlı Detaylı Pin Tablosu

#### 3.1. 1.8" TFT Ekran — ST7735 (SPI, `128×160`, `ST7735_REDTAB`, `TFT_BGR`)
| Modül Pini | Makro | ESP32-S3 | Yön / Mod | Gerilim | Açıklama |
| :--- | :--- | :---: | :--- | :---: | :--- |
| `CS` | `TFT_CS` | `GPIO 10` | `OUTPUT` (HSPI CS) | 3.3V | `setup()` başında `HIGH` çekilir |
| `RST` / `RES` | `TFT_RST` | `GPIO 9` | `OUTPUT` | 3.3V | Donanımsal ekran reset |
| `DC` / `A0` | `TFT_DC` | `GPIO 8` | `OUTPUT` | 3.3V | Veri / Komut seçimi |
| `MOSI` / `SDA` | `TFT_MOSI` | `GPIO 11` | `OUTPUT` (HSPI) | 3.3V | SPI veri hattı (`20 MHz`) |
| `SCLK` / `SCL` | `TFT_SCLK` | `GPIO 12` | `OUTPUT` (HSPI) | 3.3V | SPI saat hattı (`20 MHz`) |
| `VCC` & `BL` | `TFT_BL` | `3.3V` | Gerçek besleme | 3.3V | Arka ışık doğrudan `3.3V`'a bağlı (`TFT_BL = -1`) |
| `GND` | — | `GND` | Ortak toprak | 0V | Ortak GND barasına bağlı |
| *(Bağlı değil)* | `TFT_MISO` / `TOUCH_CS` / `SD_CS` | `-1` | Kapalı | — | MISO, dokunmatik ve SD kart kullanılmaz |

#### 3.2. Analog Joystick (2 Eksen + Orta Buton)
| Modül Pini | Makro | ESP32-S3 | Yön / Mod | Eşik / Mantık | Açıklama |
| :--- | :--- | :---: | :--- | :--- | :--- |
| `VCC` / `+5V` | `JOY_VCC` | `GPIO 5` | `OUTPUT` (`HIGH`) | 3.3V | Sanal 3.3V besleme (`buro_hw.begin()`) |
| `VRX` | `JOY_X` | `GPIO 1` | `INPUT` (**ADC1**) | `< 1000` Sol / `> 3000` Sağ | 12-bit ADC (`0..4095`), Wi-Fi ile çakışmaz |
| `VRY` | `JOY_Y` | `GPIO 2` | `INPUT` (**ADC1**) | `< 1000` Yukarı / `> 3000` Aşağı | 12-bit ADC (`0..4095`), Wi-Fi ile çakışmaz |
| `SW` | `JOY_SW` | `GPIO 4` | `INPUT_PULLUP` | `LOW` = Basılı | Merkez / Seçim (`C_BTN`, hold `1000 ms`) |
| `GND` | — | `GND` | Ortak toprak | 0V | Ortak GND barasına bağlı |

#### 3.3. MPU6050 — 6 Eksen İvmeölçer / Jiroskop (`I2C`, Adres `0x68`)
| Modül Pini | Makro | ESP32-S3 | Yön / Mod | Ayar / Hız | Açıklama |
| :--- | :--- | :---: | :--- | :--- | :--- |
| `VCC` | `MPU_VCC` | `GPIO 13` | `OUTPUT` (`HIGH`) | 3.3V | Sanal 3.3V besleme |
| `SDA` | `MPU_SDA` | `GPIO 6` | I2C Veri | `400 kHz` Fast Mode | `Wire.begin(6, 7)` (harici kütüphane yok) |
| `SCL` | `MPU_SCL` | `GPIO 7` | I2C Saat | `400 kHz` Fast Mode | ±2g ivme, ±250°/s jiroskop, dahili sıcaklık |
| `GND` | — | `GND` | Ortak toprak | 0V | `GPIO 42` artık boşta |

#### 3.4. DS1302 RTC — Gerçek Zamanlı Saat (3-Wire Bit-Bang)
| Modül Pini | Makro | ESP32-S3 | Yön / Mod | Not | Açıklama |
| :--- | :--- | :---: | :--- | :--- | :--- |
| `VCC` | `RTC_VCC` | `GPIO 3` | `OUTPUT` (`HIGH`) | Strapping pini | Sanal 3.3V (düşük akım güvenli) |
| `GND` | `RTC_GND` | `GPIO 20` | `OUTPUT` (`LOW`) | **USB D+** | Sanal GND (UART köprüsüyle kullanın) |
| `CLK` / `SCLK` | `RTC_CLK` | `GPIO 15` | `OUTPUT` | `2 µs` darbe | 3-wire saat hattı |
| `DAT` / `I/O` | `RTC_DAT` | `GPIO 16` | `INPUT` / `OUTPUT` | Çift yönlü | 3-wire veri hattı |
| `RST` / `CE` | `RTC_RST` | `GPIO 17` | `OUTPUT` | Aktif `HIGH` | İşlem seçme (Chip Enable) |

#### 3.5. Buzzer (Ses / Alarm Çıkışı)
| Modül Pini | Makro | ESP32-S3 | Yön / Mod | Açıklama |
| :--- | :--- | :---: | :--- | :--- |
| `+` (Sinyal) | `BUZZER_PIN` | `GPIO 18` | `OUTPUT` (`tone()`) | Menü tıkı, çift bip, siren, SOS & ton üreteci |
| `−` | — | `GND` | Ortak toprak | Ortak GND barasına bağlı |

### 4. Kopyala-Yapıştır `#define` Özeti (`configs.h`)

```cpp
// 1. 1.8" TFT EKRAN (ST7735 - SPI)
#define TFT_CS     10
#define TFT_RST    9
#define TFT_DC     8
#define TFT_MOSI   11
#define TFT_SCLK   12
#define TFT_MISO   -1
#define TFT_BL     -1
#define TOUCH_CS   -1
#define SD_CS      -1

// 2. ANALOG JOYSTICK
#define JOY_VCC      5
#define JOY_X        1
#define JOY_Y        2
#define JOY_SW       4
#define JOY_ADC_LOW  1000
#define JOY_ADC_HIGH 3000

// 3. MPU6050 (I2C 0x68)
#define MPU_VCC 13
#define MPU_SDA 6
#define MPU_SCL 7

// 4. DS1302 RTC (3-WIRE)
#define RTC_VCC 3
#define RTC_GND 20
#define RTC_CLK 15
#define RTC_DAT 16
#define RTC_RST 17

// 5. BUZZER (PWM)
#define BUZZER_PIN 18
```

### 5. Önemli Donanım & Güvenlik Notları
- **Native USB vs UART:** `GPIO 20` ESP32-S3'ün dahili **USB D+** hattıdır. `RTC_GND=20` bağlıyken firmware yüklemek ve Serial Monitor kullanmak için kartın **UART köprü USB portunu** (CH340/CP2102) kullanın.
- **Strapping Pini:** `GPIO 3` (`RTC_VCC`) JTAG kaynak seçimi strapping pinidir; üzerine yüksek akım çeken bir modül bağlamayın.
- **Sanal Güç Pinleri:** `GPIO 5`, `13` ve `3` düşük akımlı modüller içindir (~20 mA önerilen sınır). TFT ekran ve arka ışık mutlaka **gerçek `3.3V`** hattından beslenmelidir.
- **ADC1 Avantajı:** Joystick `X` (`GPIO 1`) ve `Y` (`GPIO 2`) **ADC1** kanallarında olduğundan Wi-Fi tarama/saldırı sırasında okuma bozulmaz.
- **Boşta Kalan Pin:** Eski `MPU_GND` hattı (`GPIO 42`) ortak `GND`'ye taşındığı için artık boşta.
- **TFT_eSPI Senkronu:** `USE_HSPI_PORT`, `ST7735_REDTAB`, `TFT_BGR` ve `20 MHz` ayarları hem proje içindeki hem de `Arduino\libraries\TFT_eSPI\` altındaki `User_Setup_custom_s3.h` dosyasında aynı olmalıdır.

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
