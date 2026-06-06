/*
 * ╔══════════════════════════════════════════════════════════════╗
 *   CLAWD MOCHI — ESP32-C3 Super Mini + ST7789 1.54" 240×240
 *
 *   Wiring:
 *     SDA → GPIO 10  (hardware SPI MOSI)
 *     SCL → GPIO 8   (hardware SPI SCK)
 *     RST → GPIO 2
 *     DC  → GPIO 1
 *     CS  → GPIO 4
 *     BL  → GPIO 3
 *     VCC → 3V3
 *     GND → GND
 *
 *   WiFi: "ClaWD-Mochi"  pw: clawd1234  → http://192.168.4.1
 * ╚══════════════════════════════════════════════════════════════╝
 */

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include <math.h>
#include <WiFi.h>
#include <WebServer.h>
#include <time.h>

// ── Custom Image Data ───────────────────────────────────────
#include "image_data.h"

// ── Pins ──────────────────────────────────────────────────────
#define TFT_CS  4
#define TFT_DC  1
#define TFT_RST 2
#define TFT_BLK 3

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);

// ── WiFi ──────────────────────────────────────────────────────
const char* AP_SSID = "ClaWD-Mochi";
const char* AP_PASS = "clawd1234";

// Home WiFi for NTP sync (connects in background)
const char* STA_SSID = "USER_8964A0";
const char* STA_PASS = "18434399";
bool ntpSynced = false;
WebServer server(80);

// ── Display ───────────────────────────────────────────────────
#define DISP_W 240
#define DISP_H 240

// ── Eye constants (shared by both eye views) ──────────────────
#define EYE_W   30
#define EYE_H   60
#define EYE_GAP 120
#define EYE_OX  0     // horizontal offset
#define EYE_OY  40    // vertical offset upward (subtracted from centre)

// ── Colours ───────────────────────────────────────────────────
uint16_t C_ORANGE, C_DARKBG, C_MUTED, C_GREEN;
#define C_WHITE ST77XX_WHITE
#define C_BLACK ST77XX_BLACK

// ── State ─────────────────────────────────────────────────────
#define VIEW_EYES_NORMAL 0
#define VIEW_EYES_SQUISH 1
#define VIEW_CODE        2
#define VIEW_DRAW        3
#define VIEW_TIME        4
#define VIEW_TEMP        5
#define VIEW_COUNTDOWN   6
#define VIEW_TEXT         7
#define VIEW_ANGRY_FU     8
#define VIEW_IMAGE        9

uint8_t  currentView  = VIEW_EYES_NORMAL;
bool     busy         = false;
bool     backlightOn  = true;
uint8_t  animSpeed    = 1;   // 1=slow(default) 2=normal 3=fast

uint16_t animBgColor  = 0;   // background for eye/logo animations
uint16_t drawBgColor  = 0;   // background for canvas

// ── Time ──────────────────────────────────────────────────────
uint8_t  timeH = 12, timeM = 0, timeS = 0;
unsigned long lastTimeUpdate = 0;
bool     timeEnabled = false;

// ── Auto Animation ────────────────────────────────────────────
unsigned long lastBlink = 0;
unsigned long lastLookAround = 0;
int16_t currentEyeOffset = 0;
bool autoShowingClock = false;  // true when clock shown by auto-cycle

// ── Countdown Timer ───────────────────────────────────────────
bool     countdownActive = false;
uint32_t countdownTotal = 0;    // total seconds
uint32_t countdownLeft = 0;     // seconds remaining
unsigned long lastCountdownTick = 0;

// ── Custom Text ───────────────────────────────────────────────
String customText = "";
bool showCustomText = false;

// ── Temperature ───────────────────────────────────────────────
float currentTemp = 0;
unsigned long lastTempRead = 0;

// ── Terminal ──────────────────────────────────────────────────
#define TERM_COLS      15
#define TERM_ROWS       8
#define TERM_CHAR_W    12
#define TERM_CHAR_H    20
#define TERM_PAD_X      8
#define TERM_PAD_Y     18

bool    termMode    = false;
String  termLines[TERM_ROWS];
uint8_t termRow     = 0;
uint8_t termCol     = 0;

// ── Logo data ─────────────────────────────────────────────────
#define LOGO_CX 120
#define LOGO_CY 105

#define LOGO_TRI_COUNT 162
static const int16_t LOGO_TRIS[][6] PROGMEM = {
  {120,105,65,134,100,114},{120,105,100,114,101,113},{120,105,101,113,100,112},
  {120,105,100,112,99,112},{120,105,99,112,93,111},{120,105,93,111,73,111},
  {120,105,73,111,55,110},{120,105,55,110,38,109},{120,105,38,109,34,108},
  {120,105,34,108,30,103},{120,105,30,103,30,100},{120,105,30,100,34,98},
  {120,105,34,98,39,98},{120,105,39,98,50,99},{120,105,50,99,67,100},
  {120,105,67,100,80,101},{120,105,80,101,98,103},{120,105,98,103,101,103},
  {120,105,101,103,101,102},{120,105,101,102,100,101},{120,105,100,101,100,100},
  {120,105,100,100,82,88},{120,105,82,88,63,76},{120,105,63,76,53,69},
  {120,105,53,69,48,65},{120,105,48,65,45,61},{120,105,45,61,44,54},
  {120,105,44,54,49,49},{120,105,49,49,55,49},{120,105,55,49,57,49},
  {120,105,57,49,64,55},{120,105,64,55,78,66},{120,105,78,66,96,79},
  {120,105,96,79,99,81},{120,105,99,81,100,81},{120,105,100,81,100,80},
  {120,105,100,80,99,78},{120,105,99,78,89,60},{120,105,89,60,78,41},
  {120,105,78,41,73,34},{120,105,73,34,72,29},{120,105,72,29,72,28},
  {120,105,72,28,72,27},{120,105,72,27,71,26},{120,105,71,26,71,25},
  {120,105,71,25,71,24},{120,105,71,24,77,16},{120,105,77,16,80,15},
  {120,105,80,15,87,16},{120,105,87,16,91,19},{120,105,91,19,95,29},
  {120,105,95,29,103,46},{120,105,103,46,114,68},{120,105,114,68,118,75},
  {120,105,118,75,119,81},{120,105,119,81,120,83},{120,105,120,83,121,83},
  {120,105,121,83,121,82},{120,105,121,82,122,69},{120,105,122,69,124,54},
  {120,105,124,54,126,34},{120,105,126,34,126,28},{120,105,126,28,129,21},
  {120,105,129,21,135,18},{120,105,135,18,139,20},{120,105,139,20,143,25},
  {120,105,143,25,142,28},{120,105,142,28,140,42},{120,105,140,42,136,64},
  {120,105,136,64,133,78},{120,105,133,78,135,78},{120,105,135,78,136,76},
  {120,105,136,76,144,67},{120,105,144,67,156,51},{120,105,156,51,162,45},
  {120,105,162,45,168,38},{120,105,168,38,172,35},{120,105,172,35,180,35},
  {120,105,180,35,185,43},{120,105,185,43,183,52},{120,105,183,52,175,62},
  {120,105,175,62,168,71},{120,105,168,71,159,83},{120,105,159,83,153,94},
  {120,105,153,94,154,94},{120,105,154,94,155,94},{120,105,155,94,176,90},
  {120,105,176,90,188,88},{120,105,188,88,201,85},{120,105,201,85,208,88},
  {120,105,208,88,208,91},{120,105,208,91,206,97},{120,105,206,97,191,101},
  {120,105,191,101,174,104},{120,105,174,104,148,110},{120,105,148,110,148,111},
  {120,105,148,111,148,111},{120,105,148,111,160,112},{120,105,160,112,165,112},
  {120,105,165,112,177,112},{120,105,177,112,200,114},{120,105,200,114,205,118},
  {120,105,205,118,209,123},{120,105,209,123,208,126},{120,105,208,126,199,131},
  {120,105,199,131,187,128},{120,105,187,128,159,121},{120,105,159,121,149,119},
  {120,105,149,119,147,119},{120,105,147,119,147,120},{120,105,147,120,156,128},
  {120,105,156,128,170,141},{120,105,170,141,189,158},{120,105,189,158,190,163},
  {120,105,190,163,188,166},{120,105,188,166,185,166},{120,105,185,166,169,153},
  {120,105,169,153,162,148},{120,105,162,148,148,136},{120,105,148,136,147,136},
  {120,105,147,136,147,137},{120,105,147,137,150,142},{120,105,150,142,168,168},
  {120,105,168,168,169,176},{120,105,169,176,168,179},{120,105,168,179,163,180},
  {120,105,163,180,158,179},{120,105,158,179,148,165},{120,105,148,165,137,149},
  {120,105,137,149,129,134},{120,105,129,134,128,135},{120,105,128,135,123,189},
  {120,105,123,189,120,192},{120,105,120,192,115,194},{120,105,115,194,110,191},
  {120,105,110,191,108,185},{120,105,108,185,110,174},{120,105,110,174,113,160},
  {120,105,113,160,116,148},{120,105,116,148,118,134},{120,105,118,134,119,129},
  {120,105,119,129,119,129},{120,105,119,129,118,129},{120,105,118,129,107,144},
  {120,105,107,144,91,166},{120,105,91,166,78,180},{120,105,78,180,75,181},
  {120,105,75,181,70,178},{120,105,70,178,70,173},{120,105,70,173,73,169},
  {120,105,73,169,91,146},{120,105,91,146,102,132},{120,105,102,132,109,124},
  {120,105,109,124,109,123},{120,105,109,123,108,123},{120,105,108,123,61,153},
  {120,105,61,153,52,155},{120,105,52,155,49,151},{120,105,49,151,49,146},
  {120,105,49,146,51,144},{120,105,51,144,65,134},{120,105,65,134,65,134},
};

#define LOGO_SEG_COUNT 162
static const int16_t LOGO_SEGS[][4] PROGMEM = {
  {65,134,100,114},{100,114,101,113},{101,113,100,112},{100,112,99,112},
  {99,112,93,111},{93,111,73,111},{73,111,55,110},{55,110,38,109},
  {38,109,34,108},{34,108,30,103},{30,103,30,100},{30,100,34,98},
  {34,98,39,98},{39,98,50,99},{50,99,67,100},{67,100,80,101},
  {80,101,98,103},{98,103,101,103},{101,103,101,102},{101,102,100,101},
  {100,101,100,100},{100,100,82,88},{82,88,63,76},{63,76,53,69},
  {53,69,48,65},{48,65,45,61},{45,61,44,54},{44,54,49,49},
  {49,49,55,49},{55,49,57,49},{57,49,64,55},{64,55,78,66},
  {78,66,96,79},{96,79,99,81},{99,81,100,81},{100,81,100,80},
  {100,80,99,78},{99,78,89,60},{89,60,78,41},{78,41,73,34},
  {73,34,72,29},{72,29,72,28},{72,28,72,27},{72,27,71,26},
  {71,26,71,25},{71,25,71,24},{71,24,77,16},{77,16,80,15},
  {80,15,87,16},{87,16,91,19},{91,19,95,29},{95,29,103,46},
  {103,46,114,68},{114,68,118,75},{118,75,119,81},{119,81,120,83},
  {120,83,121,83},{121,83,121,82},{121,82,122,69},{122,69,124,54},
  {124,54,126,34},{126,34,126,28},{126,28,129,21},{129,21,135,18},
  {135,18,139,20},{139,20,143,25},{143,25,142,28},{142,28,140,42},
  {140,42,136,64},{136,64,133,78},{133,78,135,78},{135,78,136,76},
  {136,76,144,67},{144,67,156,51},{156,51,162,45},{162,45,168,38},
  {168,38,172,35},{172,35,180,35},{180,35,185,43},{185,43,183,52},
  {183,52,175,62},{175,62,168,71},{168,71,159,83},{159,83,153,94},
  {153,94,154,94},{154,94,155,94},{155,94,176,90},{176,90,188,88},
  {188,88,201,85},{201,85,208,88},{208,88,208,91},{208,91,206,97},
  {206,97,191,101},{191,101,174,104},{174,104,148,110},{148,110,148,111},
  {148,111,148,111},{148,111,160,112},{160,112,165,112},{165,112,177,112},
  {177,112,200,114},{200,114,205,118},{205,118,209,123},{209,123,208,126},
  {208,126,199,131},{199,131,187,128},{187,128,159,121},{159,121,149,119},
  {149,119,147,119},{147,119,147,120},{147,120,156,128},{156,128,170,141},
  {170,141,189,158},{189,158,190,163},{190,163,188,166},{188,166,185,166},
  {185,166,169,153},{169,153,162,148},{162,148,148,136},{148,136,147,136},
  {147,136,147,137},{147,137,150,142},{150,142,168,168},{168,168,169,176},
  {169,176,168,179},{168,179,163,180},{163,180,158,179},{158,179,148,165},
  {148,165,137,149},{137,149,129,134},{129,134,128,135},{128,135,123,189},
  {123,189,120,192},{120,192,115,194},{115,194,110,191},{110,191,108,185},
  {108,185,110,174},{110,174,113,160},{113,160,116,148},{116,148,118,134},
  {118,134,119,129},{119,129,119,129},{119,129,118,129},{118,129,107,144},
  {107,144,91,166},{91,166,78,180},{78,180,75,181},{75,181,70,178},
  {70,178,70,173},{70,173,73,169},{73,169,91,146},{91,146,102,132},
  {102,132,109,124},{109,124,109,123},{109,123,108,123},{108,123,61,153},
  {61,153,52,155},{52,155,49,151},{49,151,49,146},{49,146,51,144},
  {51,144,65,134},{65,134,65,134},
};

// ═════════════════════════════════════════════════════════════
//  HELPERS
// ═════════════════════════════════════════════════════════════

int speedMs(int ms) {
  if (animSpeed == 3) return ms / 2;
  if (animSpeed == 1) return ms * 2;
  return ms;
}

uint16_t hexToRgb565(String hex) {
  hex.replace("#", "");
  if (hex.length() != 6) return C_WHITE;
  long v = strtol(hex.c_str(), nullptr, 16);
  return tft.color565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

void setBacklight(bool on) {
  backlightOn = on;
  digitalWrite(TFT_BLK, on ? HIGH : LOW);
}

void initColours() {
  // C_ORANGE = tft.color565(170, 72, 28);
  C_ORANGE = tft.color565(218, 17, 0);
  C_DARKBG = tft.color565(10,  12,  16);
  C_MUTED  = tft.color565(90,  88,  86);
  C_GREEN  = tft.color565(80, 220, 130);
  animBgColor = C_ORANGE;
  drawBgColor = C_ORANGE;
}

// ═════════════════════════════════════════════════════════════
//  LOGO
// ═════════════════════════════════════════════════════════════

void drawLogoFilled(uint16_t bg, uint16_t fg) {
  tft.fillScreen(bg);
  for (uint16_t i = 0; i < LOGO_TRI_COUNT; i++) {
    tft.fillTriangle(
      pgm_read_word(&LOGO_TRIS[i][0]), pgm_read_word(&LOGO_TRIS[i][1]),
      pgm_read_word(&LOGO_TRIS[i][2]), pgm_read_word(&LOGO_TRIS[i][3]),
      pgm_read_word(&LOGO_TRIS[i][4]), pgm_read_word(&LOGO_TRIS[i][5]),
      fg);
  }
  tft.setTextColor(fg); tft.setTextSize(2);
  tft.setCursor(LOGO_CX - 54, 210); tft.print("Anthropic");
  tft.setCursor(LOGO_CX - 53, 210); tft.print("Anthropic");
}

// ═════════════════════════════════════════════════════════════
//  VIEWS
// ═════════════════════════════════════════════════════════════

// Eye helpers — shared constants via #define EYE_*
inline int16_t eyeLX(int16_t ox) {
  return (DISP_W - (EYE_W * 2 + EYE_GAP)) / 2 + EYE_OX + ox;
}
inline int16_t eyeRX(int16_t ox) { return eyeLX(ox) + EYE_W + EYE_GAP; }
inline int16_t eyeY()            { return (DISP_H - EYE_H) / 2 - EYE_OY; }
inline int16_t eyeCY()           { return eyeY() + EYE_H / 2; }

void drawNormalEyes(int16_t ox = 0, bool blink = false) {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(ox), rx = eyeRX(ox), ey = eyeY();
  if (!blink) {
    tft.fillRect(lx, ey, EYE_W, EYE_H, C_BLACK);
    tft.fillRect(rx, ey, EYE_W, EYE_H, C_BLACK);
  } else {
    tft.fillRect(lx, ey + EYE_H / 2 - 3, EYE_W, 6, C_BLACK);
    tft.fillRect(rx, ey + EYE_H / 2 - 3, EYE_W, 6, C_BLACK);
  }
}


// ── Blink Animation ──────────────────────────────────────────
// Simple 6-step blink: open -> half -> closed -> half -> open
// Each step 50ms, total ~250ms per blink

void drawEyesPartial(int16_t ox, int16_t height) {
  const int16_t lx = eyeLX(ox), rx = eyeRX(ox), ey = eyeY();
  const int16_t yOff = (EYE_H - height) / 2;
  // Only clear above and below the eye area to avoid full-screen flicker
  tft.fillRect(lx, ey, EYE_W, yOff, animBgColor);           // top gap
  tft.fillRect(lx, ey + yOff + height, EYE_W, EYE_H - yOff - height, animBgColor); // bottom gap
  tft.fillRect(rx, ey, EYE_W, yOff, animBgColor);
  tft.fillRect(rx, ey + yOff + height, EYE_W, EYE_H - yOff - height, animBgColor);
  // Draw the eye
  tft.fillRect(lx, ey + yOff, EYE_W, height, C_BLACK);
  tft.fillRect(rx, ey + yOff, EYE_W, height, C_BLACK);
}

void animBlink() {
  int16_t ox = currentEyeOffset;
  // Closing: full -> 3/4 -> 1/2 -> 1/4 -> closed
  drawEyesPartial(ox, EYE_H * 3 / 4);  delay(50);
  drawEyesPartial(ox, EYE_H / 2);      delay(50);
  drawEyesPartial(ox, EYE_H / 4);      delay(50);
  drawEyesPartial(ox, 4);              delay(80);
  // Opening: closed -> 1/4 -> 1/2 -> 3/4 -> full
  drawEyesPartial(ox, EYE_H / 4);      delay(60);
  drawEyesPartial(ox, EYE_H / 2);      delay(60);
  drawEyesPartial(ox, EYE_H * 3 / 4);  delay(60);
  drawNormalEyes(ox, false);
}

void drawChevron(int16_t cx, int16_t cy, int16_t arm, int16_t reach,
                 uint8_t thk, bool rightFacing, uint16_t col) {
  for (int8_t t = -(int8_t)thk; t <= (int8_t)thk; t++) {
    if (rightFacing) {
      tft.drawLine(cx - reach/2, cy - arm + t, cx + reach/2, cy + t,      col);
      tft.drawLine(cx + reach/2, cy + t,       cx - reach/2, cy + arm + t, col);
    } else {
      tft.drawLine(cx + reach/2, cy - arm + t, cx - reach/2, cy + t,      col);
      tft.drawLine(cx - reach/2, cy + t,       cx + reach/2, cy + arm + t, col);
    }
  }
}

void drawSquishEyes(bool closed = false) {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), cy = eyeCY();
  const int16_t arm   = EYE_H / 2;
  const int16_t reach = EYE_W / 2;
  const int16_t lcx   = lx + EYE_W / 2;
  const int16_t rcx   = rx + EYE_W / 2;
  if (!closed) {
    drawChevron(lcx, cy, arm, reach, 10, true,  C_BLACK);
    drawChevron(rcx, cy, arm, reach, 10, false, C_BLACK);
  } else {
    tft.fillRect(lx, cy - 5, EYE_W, 10, C_BLACK);
    tft.fillRect(rx, cy - 5, EYE_W, 10, C_BLACK);
  }
}

void drawCodeView() {
  termMode = false;
  tft.fillScreen(C_DARKBG);
  tft.fillRect(0, 0,          DISP_W, 4, C_ORANGE);
  tft.fillRect(0, DISP_H - 4, DISP_W, 4, C_ORANGE);
  tft.setTextColor(C_ORANGE); tft.setTextSize(4);
  tft.setCursor((DISP_W - 144) / 2, DISP_H / 2 - 52); tft.print("Claude");
  tft.setTextColor(C_WHITE);  tft.setTextSize(4);
  tft.setCursor((DISP_W - 96) / 2,  DISP_H / 2 + 8);  tft.print("Code");
  tft.fillRect((DISP_W - 96) / 2, DISP_H / 2 + 52, 96, 3, C_ORANGE);
}



// ── Additional Expressions ──────────────────────────────────────
void drawHappyEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), ey = eyeY();
  const int16_t cy = eyeCY();
  // Happy eyes - thick upward arcs
  for (int t = -3; t <= 3; t++) {
    for (int i = 0; i < EYE_W; i++) {
      int y = cy - 15 + t + (i - EYE_W/2) * (i - EYE_W/2) / 15;
      tft.drawPixel(lx + i, y, C_BLACK);
      tft.drawPixel(rx + i, y, C_BLACK);
    }
  }
}

void drawSadEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), cy = eyeCY();
  // Sad eyes - thick downward arcs
  for (int t = -3; t <= 3; t++) {
    for (int i = 0; i < EYE_W; i++) {
      int y = cy + 15 + t - (i - EYE_W/2) * (i - EYE_W/2) / 15;
      tft.drawPixel(lx + i, y, C_BLACK);
      tft.drawPixel(rx + i, y, C_BLACK);
    }
  }
}

void drawSurprisedEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), ey = eyeY();
  // Big round eyes - same size as normal eyes
  int16_t cx = lx + EYE_W / 2;
  int16_t cy = ey + EYE_H / 2;
  tft.fillCircle(cx, cy, EYE_H / 2, C_BLACK);
  cx = rx + EYE_W / 2;
  tft.fillCircle(cx, cy, EYE_H / 2, C_BLACK);
}

void drawSleepyEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), ey = eyeY();
  // Half-closed eyes - thin horizontal bars
  tft.fillRect(lx, ey + EYE_H / 2 - 6, EYE_W, 12, C_BLACK);
  tft.fillRect(rx, ey + EYE_H / 2 - 6, EYE_W, 12, C_BLACK);
}

void drawWinkEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), ey = eyeY();
  // Left eye open, right eye winking
  tft.fillRect(lx, ey, EYE_W, EYE_H, C_BLACK);
  tft.fillRect(rx, ey + EYE_H / 2 - 3, EYE_W, 6, C_BLACK);
}

void drawAngryEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), ey = eyeY();
  // Angry eyes - slanted thick bars
  tft.fillRect(lx + 8, ey, EYE_W - 8, EYE_H, C_BLACK);
  tft.fillRect(rx, ey, EYE_W - 8, EYE_H, C_BLACK);
  // Thick eyebrow lines - left \, right /
  for (int t = -2; t <= 2; t++) {
    tft.drawLine(lx - 5, ey - 15 + t, lx + EYE_W + 5, ey - 8 + t, C_BLACK);
    tft.drawLine(rx - 5, ey - 8 + t, rx + EYE_W + 5, ey - 15 + t, C_BLACK);
  }
}




void drawGreetEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), ey = eyeY();
  // Greeting eyes - one eye slightly closed (wink-like)
  tft.fillRect(lx, ey, EYE_W, EYE_H, C_BLACK);
  tft.fillRect(rx, ey + EYE_H / 4, EYE_W, EYE_H / 2, C_BLACK);
}

void drawFlirtEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), ey = eyeY();
  // Flirt eyes - one eye bigger, one smaller
  tft.fillRect(lx, ey, EYE_W, EYE_H, C_BLACK);
  tft.fillRect(rx + 5, ey + 5, EYE_W - 10, EYE_H - 10, C_BLACK);
}

void drawLoveEyes() {
  tft.fillScreen(animBgColor);
  const int16_t cx = DISP_W / 2;
  const int16_t cy = eyeCY();
  // Heart shape using circles and triangle
  tft.fillCircle(cx - 15, cy - 10, 15, C_BLACK);
  tft.fillCircle(cx + 15, cy - 10, 15, C_BLACK);
  tft.fillTriangle(cx - 30, cy, cx + 30, cy, cx, cy + 25, C_BLACK);
}

void drawMissEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), cy = eyeCY();
  // Miss eyes - looking up with dots
  tft.fillCircle(lx + EYE_W / 2, cy - 8, 8, C_BLACK);
  tft.fillCircle(rx + EYE_W / 2, cy - 8, 8, C_BLACK);
  // Tear drops
  tft.fillCircle(lx + EYE_W / 2 + 5, cy + 10, 3, C_BLACK);
  tft.fillCircle(rx + EYE_W / 2 - 5, cy + 10, 3, C_BLACK);
}

void drawWorkingEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), ey = eyeY();
  // Working eyes - focused, slightly squinted
  tft.fillRect(lx + 5, ey + 5, EYE_W - 10, EYE_H - 10, C_BLACK);
  tft.fillRect(rx + 5, ey + 5, EYE_W - 10, EYE_H - 10, C_BLACK);
  // Eyebrows (focused look)
  for (int t = -2; t <= 2; t++) {
    tft.drawLine(lx, ey - 5 + t, lx + EYE_W, ey - 8 + t, C_BLACK);
    tft.drawLine(rx, ey - 8 + t, rx + EYE_W, ey - 5 + t, C_BLACK);
  }
}

void drawCuteEyes() {
  // Draw full cute face once
  tft.fillScreen(animBgColor);
  const int16_t cy = eyeCY();
  
  int16_t eyeGap = 60;
  int16_t sqW = 35;
  int16_t sqH = 50;
  int16_t leftX = DISP_W/2 - eyeGap/2 - sqW;
  int16_t rightX = DISP_W/2 + eyeGap/2;
  
  // Both eyes
  tft.fillRect(leftX, cy - sqH/2, sqW, sqH, C_BLACK);
  tft.fillRect(rightX, cy - sqH/2, sqW, sqH, C_BLACK);
  
  // Tear drops - small drops under each eye
  int16_t tearY = cy + sqH/2 + 8;
  // Left eye tear (inner side)
  tft.fillCircle(leftX + sqW/2 - 5, tearY, 4, C_WHITE);
  tft.fillCircle(leftX + sqW/2 - 5, tearY + 8, 3, C_WHITE);
  // Right eye tear (inner side)
  tft.fillCircle(rightX + sqW/2 + 5, tearY, 4, C_WHITE);
  tft.fillCircle(rightX + sqW/2 + 5, tearY + 8, 3, C_WHITE);
  
  // Sad mouth (downward arc)
  int16_t mouthY = cy + 80;
  int16_t mouthCX = DISP_W / 2;
  int16_t mouthW = 55;
  for (int t = -5; t <= 5; t++) {
    for (int i = 0; i <= mouthW; i++) {
      int y = mouthY + t + (i - mouthW/2) * (i - mouthW/2) / 25;  // downward
      tft.drawPixel(mouthCX - mouthW/2 + i, y, C_BLACK);
    }
  }
}

// Happy face with smile
void drawHappyFace() {
  tft.fillScreen(animBgColor);
  const int16_t cy = eyeCY();
  
  int16_t eyeGap = 60;
  int16_t sqW = 35;
  int16_t sqH = 50;
  int16_t leftX = DISP_W/2 - eyeGap/2 - sqW;
  int16_t rightX = DISP_W/2 + eyeGap/2;
  
  // Happy eyes (upward arcs)
  for (int t = -4; t <= 4; t++) {
    for (int i = 0; i < sqW; i++) {
      int y = cy - 25 + t + (i - sqW/2) * (i - sqW/2) / 8;
      tft.drawPixel(leftX + i, y, C_BLACK);
      tft.drawPixel(rightX + i, y, C_BLACK);
    }
  }
  
  // Smile
  int16_t mouthY = cy + 80;
  int16_t mouthCX = DISP_W / 2;
  int16_t mouthW = 55;
  for (int t = -5; t <= 5; t++) {
    for (int i = 0; i <= mouthW; i++) {
      int y = mouthY + t - (i - mouthW/2) * (i - mouthW/2) / 25;
      tft.drawPixel(mouthCX - mouthW/2 + i, y, C_BLACK);
    }
  }
}

// Sad face with tears
void drawSadFace() {
  tft.fillScreen(animBgColor);
  const int16_t cy = eyeCY();
  
  int16_t eyeGap = 60;
  int16_t sqW = 35;
  int16_t sqH = 50;
  int16_t leftX = DISP_W/2 - eyeGap/2 - sqW;
  int16_t rightX = DISP_W/2 + eyeGap/2;
  
  // Sad eyes (downward arcs)
  for (int t = -4; t <= 4; t++) {
    for (int i = 0; i < sqW; i++) {
      int y = cy + 25 + t - (i - sqW/2) * (i - sqW/2) / 8;
      tft.drawPixel(leftX + i, y, C_BLACK);
      tft.drawPixel(rightX + i, y, C_BLACK);
    }
  }
  
  // Tears
  int16_t tearY = cy + sqH/2 + 8;
  tft.fillCircle(leftX + sqW/2, tearY, 4, C_WHITE);
  tft.fillCircle(leftX + sqW/2, tearY + 8, 3, C_WHITE);
  tft.fillCircle(rightX + sqW/2, tearY, 4, C_WHITE);
  tft.fillCircle(rightX + sqW/2, tearY + 8, 3, C_WHITE);
  
  // Sad mouth (downward)
  int16_t mouthY = cy + 80;
  int16_t mouthCX = DISP_W / 2;
  int16_t mouthW = 55;
  for (int t = -5; t <= 5; t++) {
    for (int i = 0; i <= mouthW; i++) {
      int y = mouthY + t + (i - mouthW/2) * (i - mouthW/2) / 25;
      tft.drawPixel(mouthCX - mouthW/2 + i, y, C_BLACK);
    }
  }
}

// Surprised face with O mouth
void drawSurprisedFace() {
  tft.fillScreen(animBgColor);
  const int16_t cy = eyeCY();
  
  int16_t eyeGap = 60;
  int16_t sqW = 35;
  int16_t sqH = 50;
  int16_t leftX = DISP_W/2 - eyeGap/2 - sqW;
  int16_t rightX = DISP_W/2 + eyeGap/2;
  
  // Big round eyes
  tft.fillCircle(leftX + sqW/2, cy, sqH/2, C_BLACK);
  tft.fillCircle(rightX + sqW/2, cy, sqH/2, C_BLACK);
  
  // O mouth
  tft.fillCircle(DISP_W/2, cy + 80, 15, C_BLACK);
}

// Normal face
void drawNormalFace() {
  tft.fillScreen(animBgColor);
  const int16_t cy = eyeCY();
  
  int16_t eyeGap = 60;
  int16_t sqW = 35;
  int16_t sqH = 50;
  int16_t leftX = DISP_W/2 - eyeGap/2 - sqW;
  int16_t rightX = DISP_W/2 + eyeGap/2;
  
  // Normal eyes
  tft.fillRect(leftX, cy - sqH/2, sqW, sqH, C_BLACK);
  tft.fillRect(rightX, cy - sqH/2, sqW, sqH, C_BLACK);
  
  // Simple line mouth
  int16_t mouthY = cy + 80;
  tft.fillRect(DISP_W/2 - 25, mouthY, 50, 4, C_BLACK);
}

// Animated version with wink (smooth blink)
void drawCuteEyesAnimated(uint8_t blinkPhase) {
  const int16_t cy = eyeCY();
  
  // Eyes closer together, taller
  int16_t eyeGap = 60;
  int16_t sqW = 35;
  int16_t sqH = 50;
  int16_t leftX = DISP_W/2 - eyeGap/2 - sqW;
  int16_t rightX = DISP_W/2 + eyeGap/2;
  
  // Only clear eye rectangles, not tear area
  tft.fillRect(leftX, cy - sqH/2, sqW, sqH + 2, animBgColor);
  tft.fillRect(rightX, cy - sqH/2, sqW, sqH + 2, animBgColor);
  
  // Both eyes blink together
  int16_t currentH;
  int16_t yOffset;
  switch (blinkPhase) {
    case 0: currentH = sqH; yOffset = 0; break;
    case 1: currentH = sqH/2; yOffset = sqH/4; break;
    case 2: currentH = 6; yOffset = sqH/2 - 3; break;
    case 3: currentH = sqH/2; yOffset = sqH/4; break;
    default: currentH = sqH; yOffset = 0; break;
  }
  
  // Draw both eyes
  tft.fillRect(leftX, cy - sqH/2 + yOffset, sqW, currentH, C_BLACK);
  tft.fillRect(rightX, cy - sqH/2 + yOffset, sqW, currentH, C_BLACK);
}

void drawSleepEyes() {
  tft.fillScreen(animBgColor);
  const int16_t lx = eyeLX(0), rx = eyeRX(0), cy = eyeCY();
  // Sleep eyes - closed with ZZZ
  tft.fillRect(lx, cy - 3, EYE_W, 6, C_BLACK);
  tft.fillRect(rx, cy - 3, EYE_W, 6, C_BLACK);
  // ZZZ text
  tft.setTextSize(2);
  tft.setTextColor(C_BLACK);
  tft.setCursor(rx + EYE_W + 5, cy - 15);
  tft.print("Z");
  tft.setCursor(rx + EYE_W + 15, cy - 25);
  tft.print("Z");
  tft.setCursor(rx + EYE_W + 25, cy - 35);
  tft.print("Z");
}

void drawAngryFU() {
  const int16_t lx = eyeLX(0), rx = eyeRX(0), ey = eyeY();
  
  // Red background
  tft.fillScreen(ST77XX_RED);
  
  // Angry eyes - black on red
  tft.fillRect(lx + 8, ey, EYE_W - 8, EYE_H, C_BLACK);
  tft.fillRect(rx, ey, EYE_W - 8, EYE_H, C_BLACK);
  // Thick eyebrow lines - left \, right /
  for (int t = -2; t <= 2; t++) {
    tft.drawLine(lx - 5, ey - 15 + t, lx + EYE_W + 5, ey - 8 + t, C_BLACK);
    tft.drawLine(rx - 5, ey - 8 + t, rx + EYE_W + 5, ey - 15 + t, C_BLACK);
  }
  
  // Draw text smaller - size 3 to fit one line
  tft.setTextSize(3);
  tft.setTextColor(C_BLACK);
  tft.setCursor(48, DISP_H / 2 + 45);
  tft.print("f**k you");
}

void drawAngryFUAt(int16_t offset) {
  tft.fillScreen(ST77XX_RED);
  const int16_t lx = eyeLX(offset), rx = eyeRX(offset), ey = eyeY();
  tft.fillRect(lx + 8, ey, EYE_W - 8, EYE_H, C_BLACK);
  tft.fillRect(rx, ey, EYE_W - 8, EYE_H, C_BLACK);
  for (int t = -2; t <= 2; t++) {
    tft.drawLine(lx - 5, ey - 15 + t, lx + EYE_W + 5, ey - 8 + t, C_BLACK);
    tft.drawLine(rx - 5, ey - 8 + t, rx + EYE_W + 5, ey - 15 + t, C_BLACK);
  }
  tft.setTextSize(3);
  tft.setTextColor(C_BLACK);
  tft.setCursor(48, DISP_H / 2 + 45);
  tft.print("f**k you");
}

void animAngryFU() {
  // Shake left-right-left, then hold
  drawAngryFUAt(0);   delay(250);
  drawAngryFUAt(-12); delay(200);
  drawAngryFUAt(12);  delay(200);
  drawAngryFUAt(-8);  delay(180);
  drawAngryFUAt(8);   delay(180);
  drawAngryFUAt(-4);  delay(150);
  drawAngryFUAt(4);   delay(150);
  drawAngryFUAt(0);   // settle
}


// ── Temperature View ───────────────────────────────────────────
void drawTempView() {
  tft.fillScreen(C_BLACK);
  
  // Read temperature from internal sensor
  #ifdef CONFIG_IDF_TARGET_ESP32C3
    currentTemp = temperatureRead();
  #endif
  
  // Draw temperature icon
  tft.setTextSize(2);
  tft.setTextColor(C_ORANGE);
  tft.setCursor(DISP_W / 2 - 40, 30);
  tft.print("TEMP");
  
  // Draw temperature value
  char buf[10];
  sprintf(buf, "%.1f°C", currentTemp);
  tft.setTextSize(5);
  tft.setTextColor(C_WHITE);
  tft.setCursor(DISP_W / 2 - 80, DISP_H / 2 - 20);
  tft.print(buf);
  
  // Draw decorative line
  tft.fillRect(20, DISP_H / 2 + 30, DISP_W - 40, 2, C_ORANGE);
  
  // Draw label
  tft.setTextSize(1);
  tft.setTextColor(C_MUTED);
  tft.setCursor(DISP_W / 2 - 40, DISP_H - 30);
  tft.print("ESP32-C3 Internal");
}

// ── Image View ────────────────────────────────────────────────
void drawImageView() {
  tft.drawRGBBitmap(0, 0, (uint16_t*)IMG_DATA, IMG_W, IMG_H);
}

// ── Countdown View ─────────────────────────────────────────────
void drawCountdownView() {
  tft.fillScreen(C_BLACK);
  
  // Draw title
  tft.setTextSize(2);
  tft.setTextColor(C_ORANGE);
  tft.setCursor(DISP_W / 2 - 50, 20);
  tft.print("TIMER");
  
  // Draw countdown time
  uint32_t mins = countdownLeft / 60;
  uint32_t secs = countdownLeft % 60;
  char buf[10];
  sprintf(buf, "%02d:%02d", mins, secs);
  tft.setTextSize(6);
  tft.setTextColor(C_WHITE);
  tft.setCursor(30, DISP_H / 2 - 30);
  tft.print(buf);
  
  // Draw progress bar
  if (countdownTotal > 0) {
    int barWidth = (DISP_W - 40) * countdownLeft / countdownTotal;
    tft.fillRect(20, DISP_H / 2 + 40, DISP_W - 40, 10, C_DARKBG);
    tft.fillRect(20, DISP_H / 2 + 40, barWidth, 10, C_ORANGE);
  }
  
  // Draw decorative lines
  tft.fillRect(20, DISP_H / 2 - 45, DISP_W - 40, 2, C_ORANGE);
  tft.fillRect(20, DISP_H / 2 + 55, DISP_W - 40, 2, C_ORANGE);
  
  // Status text
  tft.setTextSize(1);
  tft.setTextColor(C_MUTED);
  tft.setCursor(DISP_W / 2 - 30, DISP_H - 20);
  tft.print(countdownActive ? "RUNNING" : "PAUSED");
}

// ── Custom Text View ───────────────────────────────────────────
void drawTextView() {
  tft.fillScreen(C_BLACK);
  
  if (customText.length() == 0) {
    tft.setTextSize(2);
    tft.setTextColor(C_MUTED);
    tft.setCursor(20, DISP_H / 2 - 10);
    tft.print("No Text Set");
    return;
  }
  
  // Calculate text size to fit
  int textLen = customText.length();
  int textSize = 4;
  if (textLen > 12) textSize = 3;
  if (textLen > 20) textSize = 2;
  if (textLen > 40) textSize = 1;
  
  tft.setTextSize(textSize);
  tft.setTextColor(C_ORANGE);
  
  // Word wrap
  int charsPerLine = 240 / (6 * textSize);
  int y = 20;
  int start = 0;
  
  while (start < textLen && y < 220) {
    int end = start + charsPerLine;
    if (end > textLen) end = textLen;
    
    // Find last space in line
    int lastSpace = customText.lastIndexOf(' ', end - 1);
    if (lastSpace > start) end = lastSpace + 1;
    
    String line = customText.substring(start, end);
    tft.setCursor(10, y);
    tft.print(line);
    
    y += 8 * textSize + 4;
    start = end;
  }
}

void drawTimeView() {
  tft.fillScreen(C_BLACK);
  
  // Draw time in large digits (centered)
  char buf[6];
  sprintf(buf, "%02d:%02d", timeH, timeM);
  tft.setTextSize(6);
  tft.setTextColor(C_ORANGE);
  tft.setCursor(30, DISP_H / 2 - 30);
  tft.print(buf);
  
  // Draw seconds in bottom-right corner
  char secBuf[4];
  sprintf(secBuf, "%02d", timeS);
  tft.setTextSize(3);
  tft.setTextColor(C_MUTED);
  tft.setCursor(DISP_W - 55, DISP_H - 35);
  tft.print(secBuf);
  
  // Decorative lines
  tft.fillRect(20, DISP_H / 2 - 45, DISP_W - 40, 2, C_ORANGE);
  tft.fillRect(20, DISP_H / 2 + 40, DISP_W - 40, 2, C_ORANGE);
  
  // Label
  tft.setTextSize(3);
  tft.setTextColor(C_MUTED);
  tft.setCursor(DISP_W / 2 - 50, 15);
  tft.print("CLOCK");
  
  // Happy face in bottom-left corner
  tft.setTextSize(2);
  tft.setTextColor(C_ORANGE);
  tft.setCursor(10, DISP_H - 30);
  tft.print("^_^");
}

// ═════════════════════════════════════════════════════════════
//  TERMINAL
// ═════════════════════════════════════════════════════════════

void termClear() {
  for (uint8_t i = 0; i < TERM_ROWS; i++) termLines[i] = "";
  termRow = 0; termCol = 0;
}

void termDrawHeader() {
  tft.fillRect(0, 0, DISP_W, TERM_PAD_Y + 1, C_DARKBG);
  tft.setTextColor(C_ORANGE); tft.setTextSize(1);
  tft.setCursor(TERM_PAD_X, 4); tft.print("clawd@mochi terminal");
  tft.drawFastHLine(0, TERM_PAD_Y, DISP_W, C_ORANGE);
}

// Prefix "clawd:~$ " in green, drawn only when the row has content
void termDrawPrefix(int16_t yy) {
  tft.setTextColor(C_GREEN); tft.setTextSize(1);
  tft.setCursor(TERM_PAD_X, yy + 6);
  tft.print("clawd:~$ ");
}

#define PREFIX_PX 54   // 9 chars × 6px = 54px at textSize 1

void termDrawLine(uint8_t r) {
  const int16_t yy = TERM_PAD_Y + 4 + r * TERM_CHAR_H;
  tft.fillRect(0, yy, DISP_W, TERM_CHAR_H, C_DARKBG);
  // show prefix only on the currently active (cursor) line
  if (r == termRow) termDrawPrefix(yy);
  tft.setTextColor(C_WHITE); tft.setTextSize(2);
  tft.setCursor(TERM_PAD_X + PREFIX_PX, yy + 1);
  tft.print(termLines[r]);
  if (r == termRow) {
    const int16_t cx = TERM_PAD_X + PREFIX_PX + termCol * TERM_CHAR_W;
    tft.fillRect(cx, yy + 1, TERM_CHAR_W - 2, TERM_CHAR_H - 2, C_GREEN);
  }
}

void termDrawLastChar() {
  if (termCol == 0) return;
  const int16_t yy    = TERM_PAD_Y + 4 + termRow * TERM_CHAR_H;
  const int16_t baseX = TERM_PAD_X + PREFIX_PX;
  const uint8_t prev  = termCol - 1;
  // erase prev cell (had cursor block)
  tft.fillRect(baseX + prev * TERM_CHAR_W, yy + 1, TERM_CHAR_W, TERM_CHAR_H - 1, C_DARKBG);
  tft.setTextColor(C_WHITE); tft.setTextSize(2);
  tft.setCursor(baseX + prev * TERM_CHAR_W, yy + 1);
  tft.print(termLines[termRow][prev]);
  // new cursor
  tft.fillRect(baseX + termCol * TERM_CHAR_W, yy + 1, TERM_CHAR_W - 2, TERM_CHAR_H - 2, C_GREEN);
}

void termDrawBackspace() {
  const int16_t yy    = TERM_PAD_Y + 4 + termRow * TERM_CHAR_H;
  const int16_t baseX = TERM_PAD_X + PREFIX_PX;
  // erase deleted char + old cursor
  tft.fillRect(baseX + termCol * TERM_CHAR_W, yy + 1, TERM_CHAR_W * 2, TERM_CHAR_H - 1, C_DARKBG);
  // new cursor
  tft.fillRect(baseX + termCol * TERM_CHAR_W, yy + 1, TERM_CHAR_W - 2, TERM_CHAR_H - 2, C_GREEN);
  // if line now empty, erase the prefix too
  if (termLines[termRow].length() == 0) {
    tft.fillRect(0, yy, TERM_PAD_X + PREFIX_PX, TERM_CHAR_H, C_DARKBG);
  }
}

void termFullRedraw() {
  tft.fillScreen(C_DARKBG);
  termDrawHeader();
  for (uint8_t r = 0; r < TERM_ROWS; r++) termDrawLine(r);
}

void termScroll() {
  for (uint8_t i = 0; i < TERM_ROWS - 1; i++) termLines[i] = termLines[i + 1];
  termLines[TERM_ROWS - 1] = "";
  termRow = TERM_ROWS - 1;
  termFullRedraw();
}

void termAddChar(char c) {
  if (c == '\n' || c == '\r') {
    const int16_t yy = TERM_PAD_Y + 4 + termRow * TERM_CHAR_H;
    // erase cursor on current row
    tft.fillRect(TERM_PAD_X + PREFIX_PX + termCol * TERM_CHAR_W,
                 yy + 1, TERM_CHAR_W, TERM_CHAR_H - 1, C_DARKBG);
    termRow++; termCol = 0;
    if (termRow >= TERM_ROWS) { termScroll(); return; }
    termDrawLine(termRow);  // draws prefix on new line
  } else if (c == '\b' || c == 127) {
    if (termCol > 0) {
      termCol--;
      termLines[termRow].remove(termLines[termRow].length() - 1);
      termDrawBackspace();
    }
  } else if (c >= 32 && c < 127) {
    if (termCol >= TERM_COLS) {
      termRow++; termCol = 0;
      if (termRow >= TERM_ROWS) { termScroll(); return; }
    }
    // draw prefix on first char of this line
    if (termCol == 0) termDrawPrefix(TERM_PAD_Y + 4 + termRow * TERM_CHAR_H);
    termLines[termRow] += c;
    termCol++;
    termDrawLastChar();
  }
}

// ═════════════════════════════════════════════════════════════
//  ANIMATIONS
// ═════════════════════════════════════════════════════════════

void animNormalEyes() {
  busy = true;
  const int16_t offs[] = {-16, 16, -16, 16, 0};
  for (uint8_t i = 0; i < 5; i++) { drawNormalEyes(offs[i]); delay(speedMs(80)); }
  drawNormalEyes(0, true);  delay(speedMs(100));
  drawNormalEyes(0, false); delay(speedMs(70));
  drawNormalEyes(0, true);  delay(speedMs(70));
  drawNormalEyes(0, false);
  busy = false;
}

void animSquishEyes() {
  busy = true;
  for (uint8_t i = 0; i < 3; i++) {
    drawSquishEyes(false); delay(speedMs(160));
    drawSquishEyes(true);  delay(speedMs(100));
  }
  drawSquishEyes(false);
  busy = false;
}

void animLogoReveal() {
  busy = true;
  tft.fillScreen(animBgColor);
  for (uint16_t i = 0; i < LOGO_SEG_COUNT; i++) {
    int16_t x1 = pgm_read_word(&LOGO_SEGS[i][0]);
    int16_t y1 = pgm_read_word(&LOGO_SEGS[i][1]);
    int16_t x2 = pgm_read_word(&LOGO_SEGS[i][2]);
    int16_t y2 = pgm_read_word(&LOGO_SEGS[i][3]);
    tft.drawLine(x1, y1, x2, y2, C_WHITE);
    tft.drawLine(x1 + 1, y1, x2 + 1, y2, C_WHITE);
    if (i % 4 == 0) { server.handleClient(); delay(speedMs(8)); }
  }
  drawLogoFilled(animBgColor, C_WHITE);
  delay(1500);
  busy = false;
}

// ── Temperature Reading ─────────────────────────────────────────
float readTemperature() {
  #ifdef CONFIG_IDF_TARGET_ESP32C3
    return temperatureRead();
  #else
    return 0.0;
  #endif
}

// ═════════════════════════════════════════════════════════════
//  WEB PAGE
// ═════════════════════════════════════════════════════════════
const char INDEX_HTML[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="zh">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Clawd Mochi 控制器</title>
<style>
*{box-sizing:border-box;margin:0;padding:0;-webkit-tap-highlight-color:transparent}
body{background:#1c1c20;font-family:'Courier New',monospace;color:#e8e4dc;
  display:flex;flex-direction:column;align-items:center;
  padding:20px 14px 52px;gap:14px;min-height:100vh}

.hdr{text-align:center;padding:2px 0 4px}
.mascot{font-size:15px;color:#c96a3e;line-height:1.3;font-weight:bold;
  font-family:'Courier New',monospace;display:block;letter-spacing:1px}
.sitename{font-size:10px;color:#5a5048;margin-top:8px;letter-spacing:3px}

.sec{width:100%;max-width:390px;font-size:10px;color:#8a8278;
  letter-spacing:2px;font-weight:bold;padding:0 2px}

/* Busy bar */
.busy{width:100%;max-width:390px;height:2px;background:#2e2a28;
  border-radius:1px;overflow:hidden;opacity:0;transition:opacity .2s}
.busy.show{opacity:1}
.busy-i{height:100%;width:30%;background:#c96a3e;border-radius:1px;
  animation:sl 1s linear infinite}
@keyframes sl{0%{margin-left:-30%}100%{margin-left:100%}}

/* Controls */
.ctrl{display:flex;gap:8px;width:100%;max-width:390px}
.cbtn{flex:1;background:#252428;border:1.5px solid #38343a;border-radius:10px;
  color:#b8b4ac;font-family:'Courier New',monospace;font-size:11px;font-weight:bold;
  padding:12px 4px;cursor:pointer;text-align:center;transition:all .12s}
.cbtn:active:not(:disabled){transform:scale(.94)}
.cbtn:disabled{opacity:.3;cursor:default}
.cbtn.on{border-color:#c96a3e;color:#c96a3e;background:#201408}
.cbtn.dim{border-color:#2e2a28;color:#4a4540}

/* View grid */
.vgrid{display:grid;grid-template-columns:1fr 1fr;gap:8px;width:100%;max-width:390px}
.vbtn{background:#252428;border:1.5px solid #38343a;border-radius:12px;
  color:#d8d4cc;font-family:'Courier New',monospace;
  padding:14px 6px 10px;cursor:pointer;text-align:center;
  transition:all .12s;user-select:none}
.vbtn:active:not(:disabled){transform:scale(.94)}
.vbtn:disabled{opacity:.3;cursor:default}
.vbtn .ic{font-size:20px;display:block;margin-bottom:4px;line-height:1;color:#c96a3e}
.vbtn .nm{font-size:12px;font-weight:bold;color:#e8e4dc}
.vbtn .ht{font-size:9px;color:#8a8278;margin-top:3px}
.vbtn.active{border-color:#c96a3e;background:#201408}
.vbtn[data-v="1"].active{border-color:#c96a3e;background:#201408}
.vbtn[data-v="2"].active{border-color:#4a8acd;background:#0c1628}
.vbtn[data-v="3"].active{border-color:#38343a;background:#201c18}
.vbtn[data-v="4"].active{border-color:#c96a3e;background:#201408}

/* Speed slider */
.speed-row{width:100%;max-width:390px;display:flex;align-items:center;gap:10px}
.sl{font-size:10px;color:#6a6058;white-space:nowrap;min-width:36px}
input[type=range]{flex:1;accent-color:#c96a3e;cursor:pointer;height:20px}
.sv{font-size:11px;color:#c96a3e;min-width:44px;text-align:right;font-weight:bold}

/* Terminal */
.twrap{width:100%;max-width:390px;display:none;flex-direction:column;gap:8px}
.twrap.open{display:flex}
.thdr{display:flex;justify-content:space-between;align-items:center}
.tttl{font-size:11px;color:#28b878;letter-spacing:1px;font-weight:bold}
.tx{background:#0c1e12;border:2px solid #1a4828;border-radius:9px;
  color:#28b878;font-family:'Courier New',monospace;font-size:13px;
  font-weight:bold;padding:10px 18px;cursor:pointer}
.tx:active{background:#081410}
.trow{display:flex;gap:6px}
.tin{flex:1;background:#0c1018;border:1.5px solid #1a2820;border-radius:9px;
  color:#40d880;font-family:'Courier New',monospace;font-size:15px;
  padding:11px;outline:none}
.tin::placeholder{color:#2a3828}
.tgo{background:#1a9060;border:none;border-radius:9px;color:#fff;
  font-family:'Courier New',monospace;font-size:22px;font-weight:bold;
  padding:11px 16px;cursor:pointer;min-width:52px}
.tgo:active{background:#0f6040}

/* Canvas */
.cwrap{width:100%;max-width:390px;background:#222028;border:1.5px solid #38343a;
  border-radius:12px;padding:12px;flex-direction:column;gap:10px;display:none}
.cwrap.open{display:flex}
.crow{display:flex;gap:8px}
.ci{display:flex;flex-direction:column;align-items:center;gap:4px;flex:1}
.cl{font-size:10px;color:#7a7068;letter-spacing:1px;font-weight:bold}
.cs{width:100%;height:38px;border-radius:7px;border:1.5px solid #38343a;cursor:pointer;padding:0}
.dacts{display:flex;gap:7px}
.db{flex:1;background:#1c1820;border:1.5px solid #38343a;border-radius:9px;
  color:#c0bab8;font-family:'Courier New',monospace;font-size:11px;
  font-weight:bold;padding:11px 4px;cursor:pointer;transition:all .12s}
.db:active{transform:scale(.95);background:#281838}
.db.hi{border-color:#c96a3e;color:#c96a3e}
canvas{width:100%;border-radius:8px;border:1.5px solid #38343a;
  touch-action:none;cursor:crosshair;display:block}

/* Toast */
.toast{position:fixed;bottom:18px;left:50%;transform:translateX(-50%);
  background:#252428;border:1.5px solid #38343a;border-radius:9px;
  font-size:12px;color:#d8d4cc;padding:7px 16px;opacity:0;
  transition:opacity .18s;pointer-events:none;white-space:nowrap;z-index:99}
.toast.show{opacity:1}

/* Tools section */
.vgrid2{display:grid;grid-template-columns:1fr 1fr;gap:8px;width:100%;max-width:390px}
</style>
</head>
<body>

<div class="hdr">
  <span class="mascot">&#x2590;&#x259B;&#x2588;&#x2588;&#x2588;&#x259C;&#x258C;<br>&#x259C;&#x2588;&#x2588;&#x2588;&#x2588;&#x2588;&#x259B;<br>&#x2598;&#x2598;&nbsp;&#x259D;&#x259D;</span>
  <div class="sitename">CLAWD CLAWD &middot; MOCHI &middot; CONTROLLERmiddot; MOCHI CLAWD &middot; MOCHI &middot; CONTROLLERmiddot; 控制器</div>
</div>

<div class="busy" id="busy"><div class="busy-i"></div></div>

<div class="sec">// 控制</div>
<div class="ctrl">
  <button class="cbtn on" id="blBtn" onclick="toggleBL()">&#9728; display on#9728; 屏幕开</button>
</div>

<div class="sec">// 视图</div>
<div class="vgrid">
  <button class="vbtn active" data-v="0" onclick="setView(0)">
    <span class="ic">&#9632; &#9632;</span>
    <span class="nm">普通眼睛</span>
    <span class="ht">摇摆 + 眨眼</span>
  </button>
  <button class="vbtn" data-v="1" onclick="setView(1)">
    <span class="ic">&gt; &lt;</span>
    <span class="nm">挤压眼睛</span>
    <span class="ht">睁开 / 闭上</span>
  </button>
  <button class="vbtn" data-v="2" onclick="setView(2)">
    <span class="ic">{ }</span>
    <span class="nm">Claude 代码</span>
    <span class="ht">打开终端</span>
  </button>
  <button class="vbtn" data-v="3" onclick="toggleCanvas()">
    <span class="ic">&#11035;</span>
    <span class="nm">画布</span>
    <span class="ht">在屏幕上画</span>
  </button>
  <button class="vbtn" data-v="4" onclick="setView(4)">
    <span class="ic">&#128336;</span>
    <span class="nm">时钟</span>
    <span class="ht">显示时间</span>
  </button>
</div>

<div class="sec">// 工具</div>
<div class="vgrid" style="grid-template-columns:1fr 1fr">
  <button class="vbtn" onclick="showTemp()">
    <span class="ic">&#127777;</span>
    <span class="nm">温度</span>
    <span class="ht">芯片温度</span>
  </button>
  <button class="vbtn" onclick="showCountdown()">
    <span class="ic">&#9202;</span>
    <span class="nm">倒计时</span>
    <span class="ht">设置时间</span>
  </button>
  <button class="vbtn" onclick="showText()">
    <span class="ic">&#128221;</span>
    <span class="nm">文字</span>
    <span class="ht">自定义</span>
  </button>
</div>

<button class="vbtn" onclick="showAngryFU()" style="width:100%;max-width:390px;margin-top:8px">
  <span class="ic">&#128545;</span>
  <span class="nm">暴怒</span>
  <span class="ht">生气表情 + 文字</span>
</button>

<button class="vbtn" onclick="showImage()" style="width:100%;max-width:390px;margin-top:8px">
  <span class="ic">&#128247;</span>
  <span class="nm">图片</span>
  <span class="ht">显示自定义图片</span>
</button>

<div class="sec">// 倒计时设置</div>
<div class="ctrl" style="gap:6px;display:none" id="countdownCtrl">
  <input type="number" id="cdMin" min="0" max="99" value="5" placeholder="分钟" style="flex:1;background:#252428;border:1.5px solid #38343a;border-radius:10px;color:#e8e4dc;font-family:monospace;font-size:14px;padding:10px;text-align:center">
  <input type="number" id="cdSec" min="0" max="59" value="0" placeholder="秒" style="flex:1;background:#252428;border:1.5px solid #38343a;border-radius:10px;color:#e8e4dc;font-family:monospace;font-size:14px;padding:10px;text-align:center">
  <button class="cbtn" onclick="startCountdown()" style="flex:0.6">开始</button>
</div>

<div class="ctrl" style="gap:6px" id="countdownActions" style="display:none">
  <button class="cbtn" onclick="pauseCountdown()" style="flex:1">暂停</button>
  <button class="cbtn" onclick="resumeCountdown()" style="flex:1">继续</button>
  <button class="cbtn" onclick="stopCountdown()" style="flex:1">停止</button>
</div>

<div class="sec">// 自定义文字</div>
<div class="ctrl" style="gap:6px">
  <input type="text" id="txtIn" placeholder="输入文字..." style="flex:1;background:#252428;border:1.5px solid #38343a;border-radius:10px;color:#e8e4dc;font-family:monospace;font-size:14px;padding:10px">
  <button class="cbtn" onclick="sendText()" style="flex:0.6">显示</button>
  <button class="cbtn" onclick="clearText()" style="flex:0.4">清除</button>
</div>

<div class="sec">// 速度</div>
<div class="speed-row">
  <span class="sl">slow</span>
  <input type="range" id="spd" min="1" max="3" value="1" step="1" oninput="setSpeed(this.value)">
  <span class="sv" id="spdV">slow</span>
</div>

<div class="ctrl">
  <div class="ci" style="flex:1;display:flex;flex-direction:column;gap:4px;align-items:stretch">
    <span class="cl" style="font-size:10px;color:#8a8278;letter-spacing:1px;font-weight:bold;text-align:center">背景色</span>
    <input type="color" class="cs" id="bgCol" value="#aa4818" oninput="onBgChange(this.value)">
  </div>
  <div class="ci" style="flex:1;display:flex;flex-direction:column;gap:4px;align-items:stretch">
    <span class="cl" style="font-size:10px;color:#8a8278;letter-spacing:1px;font-weight:bold;text-align:center">画笔颜色</span>
    <input type="color" class="cs" id="penCol" value="#000000">
  </div>
</div>

<div class="sec">// 时间</div>
<div class="ctrl" style="gap:6px">
  <input type="time" id="timeIn" style="flex:1;background:#252428;border:1.5px solid #38343a;border-radius:10px;color:#e8e4dc;font-family:monospace;font-size:14px;padding:10px;text-align:center">
  <button class="cbtn" onclick="setTime()" style="flex:0.5">设置</button>
  <button class="cbtn" onclick="syncNtp()" style="flex:0.5;border-color:#28b878;color:#28b878">同步</button>
</div>

<div class="sec">// 终端</div>
<div class="twrap" id="twrap">
  <div class="thdr">
    <span class="tttl">&#9658; clawd:~$</span>
    <button class="tx" onclick="closeTerm()">&#x2715; 退出终端</button>
  </div>
  <div class="trow">
    <input class="tin" id="tin" type="text" placeholder="在这里输入..."
           autocomplete="off" autocorrect="off" autocapitalize="off" spellcheck="false">
    <button class="tgo" onclick="termEnter()">&#8629;</button>
  </div>
</div>

<div class="cwrap" id="cwrap">
  <div class="dacts">
    <button class="db hi" onclick="clearAll()">&#11035; clear#11035; 清除</button>
    <button class="db" style="border-color:#28b878;color:#28b878" onclick="toggleCanvas()">&#10003; done#10003; 完成</button>
  </div>
  <canvas id="cvs" width="240" height="240"></canvas>
</div>

<div class="toast" id="toast"></div>

<script>
let activeView  = 0;
let termOpen    = false;
let canvasOpen  = false;
let blOn        = true;
let isBusy      = false;
let drawing     = false;
let lastX = 0, lastY = 0;
let tt;

const spdLabels = ['','慢','正常','快'];

// ── Toast ──────────────────────────────────────────────────────
function toast(msg, ok=true) {
  const el = document.getElementById('toast');
  el.textContent = msg;
  el.style.borderColor = ok ? '#28b878' : '#c96a3e';
  el.classList.add('show');
  clearTimeout(tt);
  tt = setTimeout(() => el.classList.remove('show'), 1300);
}

// ── Busy ────────────────────────────────────────────────────────
function setBusy(b) {
  isBusy = b;
  document.getElementById('busy').classList.toggle('show', b);
  const locked = b || termOpen;
  document.querySelectorAll('.vbtn').forEach(el => {
    // when canvas open, keep canvas btn (data-v=3) active so user can exit
    el.disabled = canvasOpen ? parseInt(el.dataset.v) !== 3 : locked;
  });
  document.querySelectorAll('.lbtn').forEach(el => el.disabled = locked || canvasOpen);
  document.querySelectorAll('.cbtn').forEach(el => {
    if (el.id !== 'blBtn') el.disabled = locked;
  });
}

// ── HTTP ────────────────────────────────────────────────────────
async function req(path) {
  try { const r = await fetch(path); return r.ok; }
  catch(e) { toast('no connection', false); return false; }
}

async function waitNotBusy() {
  for (let i = 0; i < 100; i++) {
    try {
      const r = await fetch('/state');
      const j = await r.json();
      if (!j.busy) return;
    } catch(e) {}
    await new Promise(r => setTimeout(r, 150));
  }
}

// ── Background colour ───────────────────────────────────────────
async function onBgChange(hex) {
  if (canvasOpen) {
    await req('/draw/clear?bg=' + encodeURIComponent(hex));
  } else {
    await req('/redraw?bg=' + encodeURIComponent(hex));
  }
  redrawCanvas(hex);
}

// ── Speed ───────────────────────────────────────────────────────
async function setSpeed(v) {
  document.getElementById('spdV').textContent = spdLabels[v];
  await req('/speed?v=' + v);
}

// ── Views ───────────────────────────────────────────────────────
async function setView(v) {
  if (isBusy || termOpen || canvasOpen) return;
  if (v === 3) { toggleCanvas(); return; }  // canvas button in grid
  if (v === 4) { 
    await req('/cmd?k=t');
    activeView = v;
    document.querySelectorAll('.vbtn').forEach(b =>
      b.classList.toggle('active', parseInt(b.dataset.v) === v));
    return;
  }
  if (v >= 5) return;  // New features handled separately
  const keys = ['w','s','d'];
  if (!await req('/cmd?k=' + keys[v])) return;
  activeView = v;
  document.querySelectorAll('.vbtn').forEach(b =>
    b.classList.toggle('active', parseInt(b.dataset.v) === v));
  if (v === 2) {
    termOpen = true;
    document.getElementById('twrap').classList.add('open');
    setBusy(false);   // re-run to apply termOpen lock
    setBusy(false);
    document.querySelectorAll('.vbtn,.lbtn').forEach(b => b.disabled = true);
    const cvb = document.getElementById('cvBtn'); if (cvb) cvb.disabled = true;
    document.getElementById('tin').focus();
    toast('terminal open');
    return;
  }
  setBusy(true);
  await waitNotBusy();
  setBusy(false);
}

// ── Logo animations (kept for startup, not exposed in UI) ──────

// ── Backlight ───────────────────────────────────────────────────
async function toggleBL() {
  blOn = !blOn;
  await req('/backlight?on=' + (blOn ? 1 : 0));
  const b = document.getElementById('blBtn');
  b.textContent = blOn ? '\u2600 屏幕开' : '\u25cb 屏幕关';
  b.classList.toggle('on', blOn);
  b.classList.toggle('dim', !blOn);
}

// ── Canvas toggle ───────────────────────────────────────────────
async function toggleCanvas() {
  canvasOpen = !canvasOpen;
  document.getElementById('cwrap').classList.toggle('open', canvasOpen);
  const b = document.getElementById('cvBtn');
  if (b) { b.classList.toggle('on', canvasOpen); b.textContent = canvasOpen ? '\u2b1b canvas on' : '\u2b1b canvas'; }
  // highlight the canvas vbtn (data-v=3) in the grid
  document.querySelectorAll('.vbtn').forEach(btn =>
    btn.classList.toggle('active', canvasOpen && parseInt(btn.dataset.v) === 3));
  await req('/canvas?on=' + (canvasOpen ? 1 : 0));
  if (canvasOpen) {
    const bg = document.getElementById('bgCol').value;
    redrawCanvas(bg);
    await req('/draw/clear?bg=' + encodeURIComponent(bg));
    // lock all other buttons
    document.querySelectorAll('.vbtn,.lbtn').forEach(b => b.disabled = true);
    toast('canvas active');
  } else {
    setBusy(false);   // re-evaluate locks
    toast('canvas off');
  }
}

// ── Time ───────────────────────────────────────────────────────
let timeOn = false;
async function syncNtp() {
  toast("正在同步网络时间...");
  const resp = await req("/ntpsync");
  toast("同步完成");
}

async function setTime() {
  const v = document.getElementById("timeIn").value;
  if (!v) return;
  const [h, m] = v.split(":");
  await req("/time?h=" + h + "&m=" + m);
  timeOn = true;
  const b = document.getElementById("timeBtn");
  b.textContent = "关闭";
  b.classList.add("on");
  // Update active view button
  document.querySelectorAll('.vbtn').forEach(btn => {
    btn.classList.toggle('active', parseInt(btn.dataset.v) === 4);
  });
  toast("时间已设置");
}
async function toggleTime() {
  await req("/timetoggle");
  timeOn = !timeOn;
  const b = document.getElementById("timeBtn");
  b.textContent = timeOn ? "关闭" : "开启";
  b.classList.toggle("on", timeOn);
}


async function showAngryFU() {
  await req("/angryfu");
  document.querySelectorAll('.vbtn').forEach(b => b.classList.remove('active'));
  toast("暴怒模式");
}

async function showImage() {
  await req("/image");
  document.querySelectorAll('.vbtn').forEach(b => b.classList.remove('active'));
  toast("图片已显示");
}

async function showTemp() {
  const resp = await req("/temp");
  document.querySelectorAll('.vbtn').forEach(b => b.classList.remove('active'));
  toast("温度: " + resp + "°C");
}

async function showCountdown() {
  const ctrl = document.getElementById('countdownCtrl');
  ctrl.style.display = ctrl.style.display === 'none' ? 'flex' : 'none';
}

async function startCountdown() {
  const mins = parseInt(document.getElementById('cdMin').value) || 0;
  const secs = parseInt(document.getElementById('cdSec').value) || 0;
  const total = mins * 60 + secs;
  if (total <= 0) { toast("请设置时间"); return; }
  try {
    const resp = await req("/countdown?s=" + total);
    document.querySelectorAll('.vbtn').forEach(b => b.classList.remove('active'));
    document.getElementById('countdownCtrl').style.display = 'none';
    toast("倒计时开始: " + mins + "分" + secs + "秒");
  } catch (e) {
    toast("设置失败");
  }
}

async function showText() {
  document.getElementById('txtIn').focus();
}

async function sendText() {
  const txt = document.getElementById('txtIn').value;
  if (!txt) return;
  await req("/text?msg=" + encodeURIComponent(txt));
  document.querySelectorAll('.vbtn').forEach(b => b.classList.remove('active'));
  toast("文字已显示");
}

async function clearText() {
  await req("/text?clear=1");
  document.getElementById('txtIn').value = '';
  toast("已清除");
}

async function pauseCountdown() {
  await req("/countdown?action=pause");
  toast("已暂停");
}

async function resumeCountdown() {
  await req("/countdown?action=resume");
  toast("已继续");
}

async function stopCountdown() {
  await req("/countdown?action=stop");
  document.getElementById('countdownActions').style.display = 'none';
  toast("已停止");
}

// ── Terminal ────────────────────────────────────────────────────
const tin = document.getElementById('tin');
let lastVal = '';
tin.addEventListener('input', async () => {
  const cur = tin.value, prev = lastVal;
  if (cur.length > prev.length) {
    await req('/char?c=' + encodeURIComponent(cur[cur.length - 1]));
  } else if (cur.length < prev.length) {
    await req('/char?c=%08');
  }
  lastVal = cur;
});
async function termEnter() {
  await req('/char?c=%0A');
  tin.value = ''; lastVal = ''; tin.focus();
}
tin.addEventListener('keydown', e => {
  if (e.key === 'Enter') { e.preventDefault(); termEnter(); }
});
async function closeTerm() {
  await req('/cmd?k=q');
  termOpen = false;
  document.getElementById('twrap').classList.remove('open');
  setBusy(false);
  toast('terminal closed');
}

// ── Canvas drawing — send full stroke on finger lift ────────────
const cvs = document.getElementById('cvs');
const ctx = cvs.getContext('2d');
let strokePts = [];

function getPos(e) {
  const r = cvs.getBoundingClientRect();
  const sx = cvs.width / r.width, sy = cvs.height / r.height;
  const s = e.touches ? e.touches[0] : e;
  return { x: (s.clientX - r.left) * sx, y: (s.clientY - r.top) * sy };
}

function redrawCanvas(hex) {
  ctx.fillStyle = hex;
  ctx.fillRect(0, 0, cvs.width, cvs.height);
}

function startDraw(e) {
  e.preventDefault();
  drawing = true;
  strokePts = [];
  const p = getPos(e); lastX = p.x; lastY = p.y;
  strokePts.push({ x: Math.round(p.x), y: Math.round(p.y) });
  // draw dot on canvas preview only — no display send yet
  ctx.beginPath(); ctx.arc(p.x, p.y, 2, 0, Math.PI * 2);
  ctx.fillStyle = document.getElementById('penCol').value; ctx.fill();
}
function moveDraw(e) {
  if (!drawing) return; e.preventDefault();
  const p = getPos(e);
  ctx.beginPath(); ctx.moveTo(lastX, lastY); ctx.lineTo(p.x, p.y);
  ctx.strokeStyle = document.getElementById('penCol').value;
  ctx.lineWidth = 4; ctx.lineCap = 'round'; ctx.stroke();
  strokePts.push({ x: Math.round(p.x), y: Math.round(p.y) });
  lastX = p.x; lastY = p.y;
}
async function endDraw(e) {
  if (!drawing) return; drawing = false;
  if (!canvasOpen || strokePts.length < 1) return;
  const pen = document.getElementById('penCol').value.replace('#', '');
  const pts = strokePts.map(p => p.x + ',' + p.y).join(';');
  await req('/draw/stroke?pen=' + pen + '&pts=' + encodeURIComponent(pts));
  strokePts = [];
}

cvs.addEventListener('mousedown',  startDraw);
cvs.addEventListener('mousemove',  moveDraw);
cvs.addEventListener('mouseup',    endDraw);
cvs.addEventListener('mouseleave', endDraw);
cvs.addEventListener('touchstart', startDraw, {passive:false});
cvs.addEventListener('touchmove',  moveDraw,  {passive:false});
cvs.addEventListener('touchend',   endDraw);

// Clear = clear both web canvas and display
async function clearAll() {
  const bg = document.getElementById('bgCol').value;
  redrawCanvas(bg);
  await req('/draw/clear?bg=' + encodeURIComponent(bg));
  toast('cleared');
}

// Init: sync speed and backlight from ESP32, reset bg to default
(async () => {
  try {
    const r = await fetch('/state');
    const j = await r.json();
    // Sync speed
    const spd = j.speed || 1;
    document.getElementById('spd').value = spd;
    document.getElementById('spdV').textContent = spdLabels[spd];
    // Sync backlight
    if (j.bl === false) {
      blOn = false;
      const b = document.getElementById('blBtn');
      b.textContent = '\u25cb display off';
      b.classList.remove('on'); b.classList.add('dim');
    }
  } catch(e) {}
  // Always reset bg picker to default orange on page load
  document.getElementById('bgCol').value = '#aa4818';
  redrawCanvas('#aa4818');
})();
</script>
</body>
</html>
)rawhtml";

// ═════════════════════════════════════════════════════════════
//  WEB ROUTES
// ═════════════════════════════════════════════════════════════

void routeRoot() {
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.send_P(200, "text/html", INDEX_HTML);
}

void routeCmd() {
  if (!server.hasArg("k") || server.arg("k").isEmpty()) {
    server.send(400, "application/json", "{\"e\":1}"); return;
  }
  const char c = server.arg("k")[0];

  // Terminal mode: c = clock, q = back to eyes
  if (termMode) {
    if (c == 'q') { 
      termMode = false; 
      currentView = VIEW_EYES_NORMAL;
      drawNormalEyes(); 
    } else if (c == 'c') {
      currentView = VIEW_TIME;
      timeEnabled = true;
      lastTimeUpdate = millis();
      drawTimeView();
    }
    server.send(200, "application/json", "{\"ok\":1}"); return;
  }

  server.send(200, "application/json", "{\"ok\":1}");
  switch (c) {
    case 'w': currentView = VIEW_EYES_NORMAL; animNormalEyes(); break;
    case 's': currentView = VIEW_EYES_SQUISH; animSquishEyes(); break;
    case 'd':
      currentView = VIEW_CODE; drawCodeView();
      termMode = true; termClear(); termFullRedraw(); break;
    case 'a':
      currentView = VIEW_EYES_NORMAL;
      animLogoReveal();
      break;
    case 't':
      currentView = VIEW_TIME;
      timeEnabled = true;
      lastTimeUpdate = millis();
      drawTimeView();
      break;
  }
}

void routeChar() {
  if (!termMode) { server.send(200, "application/json", "{\"ok\":1}"); return; }
  const String val = server.arg("c");
  if (val.length() > 0) termAddChar(val[0]);
  server.send(200, "application/json", "{\"ok\":1}");
}

void routeSpeed() {
  if (server.hasArg("v")) animSpeed = constrain(server.arg("v").toInt(), 1, 3);
  server.send(200, "application/json", "{\"ok\":1}");
}

// /redraw?bg=hex — set animBg and immediately redraw current view
void routeRedraw() {
  if (server.hasArg("bg")) {
    animBgColor = hexToRgb565(server.arg("bg"));
    drawBgColor = animBgColor;
  }
  switch (currentView) {
    case VIEW_EYES_NORMAL: drawNormalEyes(); break;
    case VIEW_EYES_SQUISH: drawSquishEyes(); break;
    case VIEW_CODE:        drawCodeView();   break;
    case VIEW_DRAW:        tft.fillScreen(drawBgColor); break;
    case VIEW_TIME:        drawTimeView(); break;
    case VIEW_IMAGE:       drawImageView(); break;
  }
  server.send(200, "application/json", "{\"ok\":1}");
}

void routeCanvas() {
  const bool on = server.hasArg("on") && server.arg("on") == "1";
  if (on) { currentView = VIEW_DRAW; tft.fillScreen(drawBgColor); }
  server.send(200, "application/json", "{\"ok\":1}");
}

void routeDrawClear() {
  const String bg = server.hasArg("bg") ? server.arg("bg") : "#aa4818";
  drawBgColor = hexToRgb565(bg);
  animBgColor = drawBgColor;  // keep in sync
  currentView = VIEW_DRAW; termMode = false;
  tft.fillScreen(drawBgColor);
  server.send(200, "application/json", "{\"ok\":1}");
}

void routeDrawStroke() {
  if (!server.hasArg("pts") || !server.hasArg("pen")) {
    server.send(200, "application/json", "{\"ok\":1}"); return;
  }
  const uint16_t color = hexToRgb565(server.arg("pen"));
  const String   data  = server.arg("pts");
  currentView = VIEW_DRAW;

  struct Pt { int16_t x, y; };
  Pt prev = {-1, -1};
  int start = 0;
  while (start < (int)data.length()) {
    int semi = data.indexOf(';', start);
    if (semi == -1) semi = data.length();
    String entry = data.substring(start, semi);
    const int comma = entry.indexOf(',');
    if (comma > 0) {
      const int16_t x = entry.substring(0, comma).toInt();
      const int16_t y = entry.substring(comma + 1).toInt();
      if (prev.x >= 0) {
        tft.drawLine(prev.x, prev.y, x, y, color);
        tft.drawLine(prev.x + 1, prev.y, x + 1, y, color);
        tft.drawLine(prev.x, prev.y + 1, x, y + 1, color);
      } else {
        tft.fillCircle(x, y, 2, color);
      }
      prev = {x, y};
    }
    start = semi + 1;
  }
  server.send(200, "application/json", "{\"ok\":1}");
}

void routeTime() {
  if (server.hasArg("h") && server.hasArg("m")) {
    timeH = constrain(server.arg("h").toInt(), 0, 23);
    timeM = constrain(server.arg("m").toInt(), 0, 59);
    timeS = 0;
    lastTimeUpdate = millis();
    timeEnabled = true;
    currentView = VIEW_TIME;
    drawTimeView();
    server.send(200, "text/plain", "OK");
  } else {
    char buf[6];
    sprintf(buf, "%02d:%02d", timeH, timeM);
    server.send(200, "text/plain", buf);
  }
}

void routeTimeToggle() {
  timeEnabled = !timeEnabled;
  if (!timeEnabled && currentView == VIEW_EYES_NORMAL) {
    drawNormalEyes(currentEyeOffset);
  }
  server.send(200, "text/plain", timeEnabled ? "on" : "off");
}




void routeNtpSync() {
  // Try to connect and get NTP time
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(STA_SSID, STA_PASS);
  server.send(200, "text/plain", "syncing...");
  
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(500);
    server.handleClient();
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    configTime(8 * 3600, 0, "ntp.aliyun.com", "cn.pool.ntp.org", "time.windows.com");
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 5000)) {
      timeH = timeinfo.tm_hour;
      timeM = timeinfo.tm_min;
      timeS = timeinfo.tm_sec;
      timeEnabled = true;
      ntpSynced = true;
    }
  }
  
  // Switch back to AP mode
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
}

void routeAngryFU() {
  currentView = VIEW_ANGRY_FU;
  animAngryFU();
  server.send(200, "text/plain", "ok");
}

void routeImage() {
  currentView = VIEW_IMAGE;
  drawImageView();
  server.send(200, "text/plain", "ok");
}

void routeTemp() {
  currentView = VIEW_TEMP;
  currentTemp = temperatureRead();
  drawTempView();
  server.send(200, "text/plain", String(currentTemp, 1));
}

void routeCountdown() {
  if (server.hasArg("s")) {
    countdownTotal = server.arg("s").toInt();
    countdownLeft = countdownTotal;
    countdownActive = true;
    lastCountdownTick = millis();
    currentView = VIEW_COUNTDOWN;
    drawCountdownView();
    server.send(200, "text/plain", "started");
  } else if (server.hasArg("action")) {
    String action = server.arg("action");
    if (action == "pause") {
      countdownActive = false;
      server.send(200, "text/plain", "paused");
    } else if (action == "resume") {
      countdownActive = true;
      lastCountdownTick = millis();
      server.send(200, "text/plain", "resumed");
    } else if (action == "stop") {
      countdownActive = false;
      countdownLeft = 0;
      currentView = VIEW_EYES_NORMAL;
      drawNormalEyes();
      server.send(200, "text/plain", "stopped");
    }
  } else {
    char buf[20];
    sprintf(buf, "%d/%d", countdownLeft, countdownTotal);
    server.send(200, "text/plain", buf);
  }
}

void routeText() {
  if (server.hasArg("msg")) {
    customText = server.arg("msg");
    showCustomText = true;
    currentView = VIEW_TEXT;
    drawTextView();
    server.send(200, "text/plain", "ok");
  } else if (server.hasArg("clear")) {
    customText = "";
    showCustomText = false;
    currentView = VIEW_EYES_NORMAL;
    drawNormalEyes();
    server.send(200, "text/plain", "cleared");
  } else {
    server.send(200, "text/plain", customText);
  }
}

void routeBacklight() {
  setBacklight(server.hasArg("on") && server.arg("on") == "1");
  server.send(200, "application/json", "{\"ok\":1}");
}

// Convert RGB565 back to #RRGGBB for state endpoint
String rgb565ToHex(uint16_t c) {
  uint8_t r = ((c >> 11) & 0x1F) << 3;
  uint8_t g = ((c >> 5)  & 0x3F) << 2;
  uint8_t b = (c & 0x1F) << 3;
  char buf[8];
  snprintf(buf, sizeof(buf), "#%02x%02x%02x", r, g, b);
  return String(buf);
}

void routeState() {
  String j = "{\"view\":"; j += currentView;
  j += ",\"busy\":";   j += busy        ? "true" : "false";
  j += ",\"term\":";   j += termMode    ? "true" : "false";
  j += ",\"bl\":";     j += backlightOn ? "true" : "false";
  j += ",\"speed\":";  j += animSpeed;
  j += "}";
  server.send(200, "application/json", j);
}

void routeNotFound() { server.send(404, "text/plain", "not found"); }

// ═════════════════════════════════════════════════════════════
//  SETUP
// ═════════════════════════════════════════════════════════════

void setup() {
  Serial.begin(115200);

  pinMode(TFT_BLK, OUTPUT);
  setBacklight(true);

  SPI.begin(8, -1, 10, TFT_CS);   // SCK=8, MOSI=10
  tft.init(240, 240);
  tft.setSPISpeed(40000000);
  tft.setRotation(1);
  initColours();

  // ── Boot splash ────────────────────────────────────────────
  tft.fillScreen(animBgColor);
  tft.setTextColor(C_WHITE); tft.setTextSize(3);
  tft.setCursor(DISP_W / 2 - 54, DISP_H / 2 - 22); tft.print("Clawd");
  tft.setCursor(DISP_W / 2 - 54, DISP_H / 2 + 14); tft.print("Mochi");
  delay(1200);

  // ── Logo shown once at startup ─────────────────────────────
  animLogoReveal();
  
  // ── Show cute eyes immediately ────────────────────────────
  drawCuteEyes();

  // ── Start WiFi ─────────────────────────────────────────────
  Serial.println("Setting WiFi AP mode...");
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP(AP_SSID, AP_PASS);

  // ── WiFi info screen (stays until first web request) ───────
  tft.fillScreen(C_DARKBG);
  tft.fillRect(0, 0, DISP_W, 4, C_ORANGE);
  tft.setTextColor(C_WHITE);  tft.setTextSize(2);
  tft.setCursor(12, 16);  tft.print("WiFi: ClaWD-Mochi");
  tft.setTextColor(C_MUTED);  tft.setTextSize(1);
  tft.setCursor(12, 44);  tft.print("password: clawd1234");
  tft.setTextColor(C_WHITE);  tft.setTextSize(2);
  tft.setCursor(12, 68);  tft.print("Open browser:");
  tft.setTextColor(C_ORANGE); tft.setTextSize(2);
  tft.setCursor(12, 94);  tft.print("192.168.4.1");
  tft.setTextColor(C_MUTED);  tft.setTextSize(1);
  tft.setCursor(12, 124); tft.print("press any button to start");

  // ── Register routes ────────────────────────────────────────
  server.on("/",            HTTP_GET, routeRoot);
  server.on("/cmd",         HTTP_GET, routeCmd);
  server.on("/char",        HTTP_GET, routeChar);
  server.on("/speed",       HTTP_GET, routeSpeed);
  server.on("/redraw",      HTTP_GET, routeRedraw);
  server.on("/canvas",      HTTP_GET, routeCanvas);
  server.on("/draw/clear",  HTTP_GET, routeDrawClear);
  server.on("/draw/stroke", HTTP_GET, routeDrawStroke);
  server.on("/time", HTTP_GET, routeTime);
  server.on("/timetoggle", HTTP_GET, routeTimeToggle);
  server.on("/temp", HTTP_GET, routeTemp);
  server.on("/countdown", HTTP_GET, routeCountdown);
  server.on("/text", HTTP_GET, routeText);
  server.on("/angryfu", HTTP_GET, routeAngryFU);
  server.on("/image", HTTP_GET, routeImage);
  server.on("/ntpsync", HTTP_GET, routeNtpSync);
  
  server.on("/backlight",   HTTP_GET, routeBacklight);
  server.on("/state",       HTTP_GET, routeState);
  server.onNotFound(routeNotFound);
  server.begin();

  // WiFi info stays on screen — first button press triggers setView/cmd
  // which will replace it with the correct view
}

// ═════════════════════════════════════════════════════════════
//  LOOP
// ═════════════════════════════════════════════════════════════

// ═════════════════════════════════════════════════════════════
//  TIME DISPLAY
// ═════════════════════════════════════════════════════════════

void drawTime() {
  if (!timeEnabled) return;
  // Update time based on millis
  unsigned long now = millis();
  if (now - lastTimeUpdate >= 1000) {
    lastTimeUpdate = now;
    timeS++;
    if (timeS >= 60) { timeS = 0; timeM++; }
    if (timeM >= 60) { timeM = 0; timeH++; }
    if (timeH >= 24) { timeH = 0; }
  }
  // Draw time at top center
  char buf[6];
  sprintf(buf, "%02d:%02d", timeH, timeM);
  tft.setTextSize(2);
  tft.setTextColor(C_WHITE, animBgColor);
  tft.setCursor(DISP_W / 2 - 30, 8);
  tft.print(buf);
}

// ═════════════════════════════════════════════════════════════
//  AUTO ANIMATION
// ═════════════════════════════════════════════════════════════

void autoAnimate() {
  if (busy || currentView != VIEW_EYES_NORMAL) return;
  unsigned long now = millis();
  
  // Draw full face first if not drawn
  static bool faceDrawn = false;
  static uint8_t currentExpression = 0;  // 0=cute, 1=happy, 2=sad, etc.
  
  if (!faceDrawn) {
    // Random expression
    currentExpression = random(5);
    switch (currentExpression) {
      case 0: drawCuteEyes(); break;
      case 1: drawHappyFace(); break;
      case 2: drawSadFace(); break;
      case 3: drawSurprisedFace(); break;
      case 4: drawNormalFace(); break;
    }
    faceDrawn = true;
  }
  
  // Smooth blink animation (for cute eyes only)
  static unsigned long lastAnim = 0;
  static uint8_t animStep = 0;
  if (currentExpression == 0 && now - lastAnim > 150) {
    lastAnim = now;
    animStep = (animStep + 1) % 12;
    switch (animStep) {
      case 0: drawCuteEyesAnimated(0); break;
      case 1: drawCuteEyesAnimated(0); break;
      case 2: drawCuteEyesAnimated(1); break;
      case 3: drawCuteEyesAnimated(2); break;
      case 4: drawCuteEyesAnimated(1); break;
      case 5: drawCuteEyesAnimated(0); break;
      case 6: drawCuteEyesAnimated(0); break;
      case 7: drawCuteEyesAnimated(0); break;
      case 8: drawCuteEyesAnimated(0); break;
      case 9: drawCuteEyesAnimated(0); break;
      case 10: drawCuteEyesAnimated(0); break;
      case 11: drawCuteEyesAnimated(0); break;
    }
  }
  
  // Change expression every 5-8 seconds
  static unsigned long lastExpressionChange = 0;
  if (now - lastExpressionChange > 5000 + random(3000)) {
    lastExpressionChange = now;
    faceDrawn = false;  // redraw new expression
    animStep = 0;
  }
}


void loop() {
  server.handleClient();
  autoAnimate();
  unsigned long now = millis();
  
  // Sync NTP time every 30 seconds when in STA mode
  static unsigned long lastNtpSync = 0;
  static bool tryingNtp = false;
  
  // Try NTP sync periodically
  if (!ntpSynced && now - lastNtpSync >= 10000) {
    lastNtpSync = now;
    // Temporarily switch to STA to try NTP
    if (!tryingNtp) {
      tryingNtp = true;
      WiFi.mode(WIFI_AP_STA);
      WiFi.begin(STA_SSID, STA_PASS);
      Serial.print("Retrying NTP...");
    }
  }
  
  if (tryingNtp && WiFi.status() == WL_CONNECTED) {
    configTime(8 * 3600, 0, "ntp.aliyun.com", "cn.pool.ntp.org");
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 3000)) {
      timeH = timeinfo.tm_hour;
      timeM = timeinfo.tm_min;
      timeS = timeinfo.tm_sec;
      timeEnabled = true;
      ntpSynced = true;
      tryingNtp = false;
      WiFi.mode(WIFI_AP);
      WiFi.softAP(AP_SSID, AP_PASS);
      Serial.printf("NTP synced: %02d:%02d:%02d\n", timeH, timeM, timeS);
    }
  }
  
  // Update time display every second
  if (timeEnabled && currentView == VIEW_TIME) {
    if (now - lastTimeUpdate >= 1000) {
      lastTimeUpdate = now;
      timeS++;
      if (timeS >= 60) { timeS = 0; timeM++; }
      if (timeM >= 60) { timeM = 0; timeH++; }
      if (timeH >= 24) { timeH = 0; }
      drawTimeView();
    }
  }
  
  // Update countdown
  if (countdownActive && currentView == VIEW_COUNTDOWN) {
    if (now - lastCountdownTick >= 1000) {
      lastCountdownTick = now;
      if (countdownLeft > 0) {
        countdownLeft--;
        drawCountdownView();
        if (countdownLeft == 0) {
          countdownActive = false;
          // Flash screen when done
          for (int i = 0; i < 3; i++) {
            tft.fillScreen(C_ORANGE);
            delay(200);
            tft.fillScreen(C_BLACK);
            delay(200);
          }
          drawCountdownView();
        }
      }
    }
  }
  
  // Update temperature every 5 seconds
  if (currentView == VIEW_TEMP && now - lastTempRead >= 5000) {
    lastTempRead = now;
    currentTemp = temperatureRead();
    drawTempView();
  }
}
