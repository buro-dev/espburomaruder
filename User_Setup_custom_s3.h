
// User_Setup_custom_s3.h
// ESP32-S3 Custom Marauder - 1.8" ST7735 TFT (128x160 SPI)
// Copy this file and User_Setup_Select.h into your Arduino/libraries/TFT_eSPI/ folder.

#define ST7735_DRIVER

// Color order: if red and blue are swapped, switch to TFT_RGB
#define TFT_RGB_ORDER TFT_BGR

// 1.8" ST7735 resolution (portrait)
#define TFT_WIDTH  128
#define TFT_HEIGHT 160

// Tab type: if display has offset/wrong colors, try GREENTAB or REDTAB instead
// #define ST7735_INITB
// #define ST7735_GREENTAB
// #define ST7735_GREENTAB2
// #define ST7735_GREENTAB3
// #define ST7735_GREENTAB128
#define ST7735_REDTAB
// #define ST7735_BLACKTAB

// ESP32-S3 SPI Pins (matches custom pin map)
#define USE_HSPI_PORT
#define TFT_CS    10
#define TFT_RST   9
#define TFT_DC    8
#define TFT_MOSI  11
#define TFT_SCLK  12
#define TFT_MISO  -1
#define TOUCH_CS  -1
// Backlight (BL) is hardwired to 3.3V -> do not define TFT_BL

// Fonts
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

// SPI clock (20 MHz stable on ESP32-S3 HSPI)
#define SPI_FREQUENCY       20000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY 2500000
