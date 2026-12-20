// Generator de argint coloidal pe Wemos D1 mini
// Numara sarcina trecuta prin apa (INA226) si opreste sursa de ~60 V cand argintul calculat
// cu legea lui Faraday atinge concentratia dorita. Comanda: pagina web, butonul D3, OLED optional.
#include <Arduino.h>
#include <Wire.h>
#include <LittleFS.h>
#include "SSD1306Ascii.h"
#include "SSD1306AsciiWire.h"
#include "config.h"
#include "settings.h"
#include "gen.h"
#include "web.h"

static SSD1306AsciiWire oled;
static bool oledOk = false;

static void oledBegin() {
  Wire.beginTransmission(OLED_ADDR);
  if (Wire.endTransmission() != 0) return;
  oled.begin(&Adafruit128x64, OLED_ADDR);
  oled.setFont(System5x7);
  oled.clear();
  oledOk = true;
}

static void line(uint8_t row, const char *s) {
  char b[22];
  snprintf(b, sizeof(b), "%-21s", s);
  oled.setCursor(0, row);
  oled.print(b);
}

static void oledShow() {
  if (!oledOk) return;
  GenView v = genView();
  char b[32];
  snprintf(b, sizeof(b), "%s %s", genStateName(v.st), v.st >= G_TEST && v.st <= G_SWON ? (v.pol ? "B" : "A") : "");
  line(0, b);
  snprintf(b, sizeof(b), "%.2f / %.0f ppm", v.ppm, v.tgtPpm);       line(2, b);
  snprintf(b, sizeof(b), "%.3f mA  %.0f V", v.mA, v.V);             line(3, b);
  snprintf(b, sizeof(b), "timp %lu:%02lu:%02lu", (unsigned long)(v.sec / 3600), (unsigned long)(v.sec / 60 % 60), (unsigned long)(v.sec % 60));
  line(4, b);
  if (v.remSec >= 0) snprintf(b, sizeof(b), "ramas %ld:%02ld:%02ld", (long)(v.remSec / 3600), (long)(v.remSec / 60 % 60), (long)(v.remSec % 60));
  else snprintf(b, sizeof(b), "%.2f L  %.2f mg", v.liters, v.mg);
  line(5, b);
  line(7, "AP AgGen 192.168.4.1");
}

void setup() {
  pinMode(PIN_START, OUTPUT);
  digitalWrite(PIN_START, LOW);          // sursa de 60 V oprita inainte de orice
  pinMode(PIN_POL, OUTPUT);
  digitalWrite(PIN_POL, LOW);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);
  pinMode(PIN_BTN, INPUT_PULLUP);
  Serial.begin(115200);
  delay(50);
  Serial.printf("\n[AgGen] firmware %s\n", FW_VERSION);
  settingsLoad();
  if (!LittleFS.begin()) { LittleFS.format(); LittleFS.begin(); }
  genBegin();
  oledBegin();
  webBegin();
}

void loop() {
  webLoop();
  genLoop();

  uint32_t now = millis();
  // buton: apasare scurta = Start (cu test de apa, daca e activ) / Stop
  static bool lastBtn = true;
  static uint32_t btnT = 0;
  bool b = digitalRead(PIN_BTN);
  if (b != lastBtn && now - btnT > 40) {
    btnT = now;
    lastBtn = b;
    if (!b) { if (genRunning()) genStop(); else genStart(false); }
  }
  // LED: clipeste cat ruleaza
  digitalWrite(PIN_LED, genRunning() && (now / 500) % 2 ? LOW : HIGH);

  static uint32_t tOled = 0;
  if (now - tOled > 500) { tOled = now; oledShow(); }
  static uint32_t tLog = 0;
  if (now - tLog > 5000) { tLog = now; Serial.println(genStatusJson()); }
}
