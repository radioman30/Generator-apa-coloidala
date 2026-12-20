#include "gen.h"
#include "config.h"
#include "settings.h"
#include <Wire.h>
#include <LittleFS.h>

// ---------------- stare ----------------
static GenState st = G_IDLE;
static String msg = "pregătit";
static bool inaPresent = false;
static uint8_t inaErrors = 0;
static float offsetuV = 0;              // zeroul INA226, invatat cu sursa oprita
static float iNow = 0, vNow = 0, iAvg = 0;
static double Qc = 0;                   // coulomb
static float targetMg = 0, runLiters = 0.25f, runPpm = 10;
static uint32_t tStart = 0, tState = 0, tPol = 0, lastSample = 0, lowSince = 0, highSince = 0, tEnd = 0;
static bool pol = false;
static float testSum = 0, testmA = -1;
static int testN = 0;

// istoric pentru grafic: un punct la hStep ms; cand se umple, se comprima de 2 ori
constexpr int HN = 720;
static uint16_t hI[HN], hV[HN];         // uA si 0,1 V
static int hCount = 0;
static uint32_t hStep = 5000, hNext = 0;
static float accI = 0, accV = 0;
static int accN = 0;

// ---------------- INA226 ----------------
static bool inaWrite(uint8_t r, uint16_t v) {
  Wire.beginTransmission(INA_ADDR);
  Wire.write(r); Wire.write(v >> 8); Wire.write(v & 255);
  return Wire.endTransmission() == 0;
}
static bool inaRead(uint8_t r, int16_t &v) {
  Wire.beginTransmission(INA_ADDR);
  Wire.write(r);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)INA_ADDR, 2) != 2) return false;
  uint16_t hi = Wire.read(), lo = Wire.read();
  v = (int16_t)((hi << 8) | lo);
  return true;
}
static bool inaInit() {
  int16_t id;
  if (!inaRead(0xFE, id) || (uint16_t)id != 0x5449) return false;   // "TI"
  // medie 64, 1,1 ms pe conversie, doar tensiunea pe sunt, continuu: un rezultat la ~70 ms
  return inaWrite(0x00, 0x4000 | (0b011 << 9) | (0b100 << 6) | (0b100 << 3) | 0b101);
}

// ---------------- iesiri ----------------
static void source(bool on) { digitalWrite(PIN_START, on ? HIGH : LOW); }
static void relay(bool p) { digitalWrite(PIN_POL, p ? HIGH : LOW); }

static uint8_t beepLeft = 0;
static uint32_t beepT = 0;
static uint16_t beepOn = 0, beepOff = 0;
static bool beepIsOn = false;
void beep(uint8_t n, uint16_t onMs, uint16_t offMs) {
  beepLeft = n; beepOn = onMs; beepOff = offMs; beepT = millis(); beepIsOn = false;
}
static void beepLoop(uint32_t now) {
  if (!beepLeft || (int32_t)(now - beepT) < 0) return;
  if (!beepIsOn) { tone(PIN_BUZ, 2600); beepIsOn = true; beepT = now + beepOn; }
  else { noTone(PIN_BUZ); beepIsOn = false; beepLeft--; beepT = now + beepOff; }
}

static bool active() { return st == G_TEST || st == G_RUN || st == G_SWOFF || st == G_SWON; }
bool genRunning() { return active(); }
static float mgNow() { return (float)(Qc * MG_PER_COULOMB); }

// ---------------- jurnal ----------------
static void logRun(const char *how) {
  File f = LittleFS.open("/log.csv", "a");
  if (!f) return;
  if (f.size() > 12000) { f.close(); LittleFS.remove("/log.csv"); f = LittleFS.open("/log.csv", "a"); if (!f) return; }
  f.printf("%lu;%.2f;%.1f;%.2f;%.3f;%s\n", (unsigned long)((tEnd - tStart) / 1000), runLiters, runPpm,
           mgNow() / runLiters, (float)Qc, how);
  f.close();
}
String genLog() {
  File f = LittleFS.open("/log.csv", "r");
  if (!f) return "";
  String s = f.readString();
  f.close();
  return s;
}

static void finish(GenState to, const String &why, bool sound) {
  source(false);
  relay(false);
  pol = false;
  tEnd = millis();
  st = to;
  tState = tEnd;
  msg = why;
  if (accN && hCount < HN) { hI[hCount] = accI / accN; hV[hCount] = accV / accN; hCount++; }
  accI = accV = 0; accN = 0;
  logRun(to == G_DONE ? "gata" : to == G_FAULT ? "eroare" : "oprit");
  if (sound) { if (to == G_DONE) beep(10, 400, 300); else beep(3, 1000, 300); }
  Serial.printf("[gen] stop: %s\n", why.c_str());
}

// ---------------- API ----------------
void genBegin() {
  pinMode(PIN_START, OUTPUT); source(false);
  pinMode(PIN_POL, OUTPUT); relay(false);
  pinMode(PIN_BUZ, OUTPUT); digitalWrite(PIN_BUZ, LOW);
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  inaPresent = inaInit();
  msg = inaPresent ? "pregătit" : "INA226 negăsit: verifică SDA/SCL și alimentarea modulului";
  Serial.printf("[gen] INA226 %s\n", inaPresent ? "OK" : "LIPSA");
}

bool genStart(bool skipTest) {
  if (active()) return false;
  if (!inaPresent) { inaPresent = inaInit(); if (!inaPresent) { msg = "INA226 negăsit, nu pot număra sarcina"; return false; } }
  Qc = 0; iAvg = 0; testmA = -1; testSum = 0; testN = 0;
  hCount = 0; hStep = 5000; accI = accV = 0; accN = 0;
  runLiters = cfg.liters; runPpm = cfg.ppm;
  targetMg = runLiters * runPpm;                    // ppm = mg/L
  uint32_t now = millis();
  tStart = tState = tPol = hNext = now;
  hNext += hStep;
  lowSince = highSince = 0;
  pol = false; relay(false);
  source(true);
  if (cfg.waterTest && !skipTest) { st = G_TEST; msg = "test de apă…"; }
  else { st = G_RUN; msg = "rulează"; }
  beep(1, 80, 0);
  Serial.printf("[gen] start: %.2f L, %.1f ppm, tinta %.2f mg\n", runLiters, runPpm, targetMg);
  return true;
}

void genStop() { if (active()) finish(G_IDLE, "oprit de utilizator", true); }

void genLoop() {
  uint32_t now = millis();
  beepLoop(now);
  if (now - lastSample < 100) return;
  float dt = lastSample ? (now - lastSample) / 1000.0f : 0;
  lastSample = now;

  // --- masurare ---
  int16_t raw;
  if (inaPresent && inaRead(0x01, raw)) {
    inaErrors = 0;
    float uV = raw * 2.5f;
    // cu sursa oprita de mai mult de 5 s, curentul real e 0: invatam zeroul
    if (!active() && now - tState > 5000) offsetuV += (uV - offsetuV) * 0.02f;
    iNow = (uV - offsetuV) / cfg.shuntOhm / 1000.0f;   // mA
  } else if (inaPresent && ++inaErrors > 10 && active()) {
    finish(G_FAULT, "senzorul de curent nu mai răspunde", true);
    return;
  }
  vNow = analogRead(A0) * cfg.vFull / 1023.0f;

  if (!active()) return;

  // --- numararea sarcinii: tot curentul masurat cat timp tura e pornita ---
  float i = iNow > 0 ? iNow : 0;
  Qc += i * dt / 1000.0;
  if (st == G_RUN) iAvg += (i - iAvg) * fminf(1, dt / 20.0f);
  accI += i * 1000; accV += vNow * 10; accN++;
  if ((int32_t)(now - hNext) >= 0) {
    if (hCount >= HN) {                              // plin: pastram jumatate, pas dublu
      for (int k = 0; k < HN / 2; k++) { hI[k] = (hI[2 * k] + hI[2 * k + 1]) / 2; hV[k] = (hV[2 * k] + hV[2 * k + 1]) / 2; }
      hCount = HN / 2; hStep *= 2;
    }
    if (accN) { hI[hCount] = constrain(accI / accN, 0, 65535); hV[hCount] = constrain(accV / accN, 0, 65535); hCount++; }
    accI = accV = 0; accN = 0;
    hNext = now + hStep;
  }

  // --- tinta atinsa ---
  if (mgNow() >= targetMg) {
    char b[64];
    snprintf(b, sizeof(b), "gata: %.1f ppm în %.2f L", mgNow() / runLiters, runLiters);
    finish(G_DONE, b, true);
    return;
  }
  // --- siguranta ---
  if ((now - tStart) / 60000 >= cfg.maxMin) { finish(G_FAULT, "timp maxim depășit", true); return; }
  if (iNow > cfg.maxmA) {
    if (!highSince) highSince = now;
    else if (now - highSince > 2000) {
      char b[80];
      snprintf(b, sizeof(b), "supracurent %.2f mA: electrozii se ating?", iNow);
      finish(G_FAULT, b, true);
      return;
    }
  } else highSince = 0;

  switch (st) {
    case G_TEST:
      if (now - tState >= 2000) { testSum += iNow; testN++; }   // 2 s de asezare, apoi 1 s de masura
      if (now - tState >= 3000) {
        testmA = testN ? testSum / testN : iNow;
        if (testmA > cfg.waterMaxmA) {
          char b[120];
          snprintf(b, sizeof(b), "apa conduce prea bine (%.2f mA > %.2f): nu e distilată?", testmA, cfg.waterMaxmA);
          finish(G_FAULT, b, true);
          return;
        }
        st = G_RUN; tState = tPol = now; msg = "rulează";
      }
      break;
    case G_RUN:
      if (now - tStart > 30000 && iNow < cfg.minmA) {
        if (!lowSince) lowSince = now;
        else if (now - lowSince > 60000) { finish(G_FAULT, "fără curent 60 s: electrozii sunt în apă?", true); return; }
      } else lowSince = 0;
      if (cfg.polSec && now - tPol >= cfg.polSec * 1000UL) {   // inversare cu pauza reala
        source(false); st = G_SWOFF; tState = now; lowSince = 0;
      }
      break;
    case G_SWOFF:
      if (now - tState >= 400) { pol = !pol; relay(pol); st = G_SWON; tState = now; }
      break;
    case G_SWON:
      if (now - tState >= 60) { source(true); st = G_RUN; tState = tPol = now; }
      break;
    default: break;
  }
}

GenView genView() {
  GenView v;
  v.st = st; v.mA = iNow; v.V = vNow; v.Q = Qc; v.mg = mgNow();
  v.liters = active() || st == G_DONE ? runLiters : cfg.liters;
  v.tgtPpm = active() || st == G_DONE ? runPpm : cfg.ppm;
  v.ppm = v.mg / v.liters;
  v.sec = active() ? (millis() - tStart) / 1000 : (tEnd > tStart ? (tEnd - tStart) / 1000 : 0);
  v.remSec = -1;
  if (active() && iAvg > 0.02f) v.remSec = (int32_t)((targetMg - v.mg) / MG_PER_COULOMB / (iAvg / 1000.0f));
  v.pol = pol; v.ina = inaPresent; v.testmA = testmA;
  return v;
}

const char *genStateName(GenState s) {
  switch (s) {
    case G_IDLE: return "PREGATIT";
    case G_TEST: return "TEST APA";
    case G_RUN: return "RULEAZA";
    case G_SWOFF: case G_SWON: return "INVERSARE";
    case G_DONE: return "GATA";
    default: return "EROARE";
  }
}
const String &genMessage() { return msg; }

String genStatusJson() {
  GenView v = genView();
  String m = msg; m.replace("\\", "\\\\"); m.replace("\"", "\\\"");
  char b[360];
  snprintf(b, sizeof(b),
           "{\"st\":%d,\"name\":\"%s\",\"mA\":%.3f,\"V\":%.1f,\"Q\":%.3f,\"mg\":%.3f,\"ppm\":%.2f,\"tgt\":%.1f,"
           "\"L\":%.2f,\"sec\":%lu,\"rem\":%ld,\"pol\":%d,\"ina\":%d,\"test\":%.2f,\"heap\":%u,\"msg\":\"",
           v.st, genStateName(v.st), v.mA, v.V, v.Q, v.mg, v.ppm, v.tgtPpm, v.liters, (unsigned long)v.sec,
           (long)v.remSec, v.pol, v.ina, v.testmA, ESP.getFreeHeap());
  return String(b) + m + "\"}";
}

String genHistoryJson() {
  String s;
  s.reserve(hCount * 12 + 40);
  s = "{\"step\":" + String(hStep) + ",\"i\":[";
  for (int k = 0; k < hCount; k++) { if (k) s += ','; s += hI[k]; }
  s += "],\"v\":[";
  for (int k = 0; k < hCount; k++) { if (k) s += ','; s += hV[k]; }
  return s + "]}";
}
