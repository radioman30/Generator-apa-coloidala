#include "settings.h"
#include "gen.h"
#include <EEPROM.h>

Settings cfg;
static const uint32_t MAGIC = 0xA6C01001;

void settingsLoad() {
  EEPROM.begin(sizeof(Settings) + 8);
  Settings t;
  EEPROM.get(0, t);
  if (t.magic == MAGIC) cfg = t;
  cfg.ssid[sizeof(cfg.ssid) - 1] = 0;
  cfg.pass[sizeof(cfg.pass) - 1] = 0;
}

void settingsSave() {
  cfg.magic = MAGIC;
  EEPROM.put(0, cfg);
  EEPROM.commit();
}

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

bool settingsSet(const String &k, const String &v) {
  float f = v.toFloat();
  if (k == "liters") cfg.liters = clampf(f, 0.05f, 5);
  else if (k == "ppm") cfg.ppm = clampf(f, 1, 100);
  else if (k == "polSec") cfg.polSec = f < 1 ? 0 : (uint16_t)clampf(f, 5, 600);
  else if (k == "waterTest") cfg.waterTest = f != 0;
  else if (k == "waterMaxmA") cfg.waterMaxmA = clampf(f, 0.1f, 10);
  else if (k == "maxmA") cfg.maxmA = clampf(f, 1, 16);
  else if (k == "minmA") cfg.minmA = clampf(f, 0, 2);
  else if (k == "maxMin") cfg.maxMin = (uint16_t)clampf(f, 5, 1440);
  else if (k == "shuntOhm") cfg.shuntOhm = clampf(f, 0.1f, 100);
  else if (k == "vFull") cfg.vFull = clampf(f, 10, 200);
  else if (k == "vMeas") {                       // calibrare: tensiunea citita cu multimetrul
    float now = genView().V;
    if (now < 5 || f < 5) return true;           // prea mic pentru o calibrare utila
    cfg.vFull = clampf(cfg.vFull * f / now, 10, 200);
  }
  else if (k == "ssid") strlcpy(cfg.ssid, v.c_str(), sizeof(cfg.ssid));
  else if (k == "pass") strlcpy(cfg.pass, v.c_str(), sizeof(cfg.pass));
  else return false;
  return true;
}

static String jstr(const char *s) {
  String o = "\"";
  for (const char *p = s; *p; p++) {
    if (*p == '"' || *p == '\\') o += '\\';
    if ((uint8_t)*p >= 0x20) o += *p;
  }
  return o + "\"";
}

String settingsJson() {
  char b[400];
  snprintf(b, sizeof(b),
           "{\"liters\":%.2f,\"ppm\":%.1f,\"polSec\":%u,\"waterTest\":%d,\"waterMaxmA\":%.2f,"
           "\"maxmA\":%.1f,\"minmA\":%.2f,\"maxMin\":%u,\"shuntOhm\":%.3f,\"vFull\":%.2f,\"ssid\":",
           cfg.liters, cfg.ppm, cfg.polSec, cfg.waterTest ? 1 : 0, cfg.waterMaxmA,
           cfg.maxmA, cfg.minmA, cfg.maxMin, cfg.shuntOhm, cfg.vFull);
  return String(b) + jstr(cfg.ssid) + "}";
}
