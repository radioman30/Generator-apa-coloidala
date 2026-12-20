// settings.h - setari pastrate in EEPROM (emulat in flash)
#pragma once
#include <Arduino.h>

struct Settings {
  uint32_t magic;
  float liters = 0.25f;      // cantitatea de apa, 0,05 .. 5 L
  float ppm = 10;            // concentratia tinta (mg/L), 1 .. 100
  uint16_t polSec = 15;      // inversarea polaritatii la N secunde; 0 = fara
  bool waterTest = true;     // test de apa la pornire
  float waterMaxmA = 1.5f;   // la test: peste acest curent apa conduce prea bine
  float maxmA = 8;           // alarma de supracurent (2 s)
  float minmA = 0.05f;       // sub acest curent 60 s = electrozi scosi / fir rupt
  uint16_t maxMin = 600;     // timp maxim al unei ture, minute
  float shuntOhm = 4.7f;     // suntul montat pe INA226
  float vFull = 71.2f;       // tensiunea care da 1023 pe A0
  char ssid[33] = "";        // WiFi de acasa (optional)
  char pass[65] = "";
};

extern Settings cfg;
void settingsLoad();
void settingsSave();
bool settingsSet(const String &key, const String &val);   // false = cheie necunoscuta
String settingsJson();
