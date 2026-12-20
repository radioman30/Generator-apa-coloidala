// gen.h - generatorul: sursa, releul, masurarea curentului si numararea sarcinii
#pragma once
#include <Arduino.h>

enum GenState : uint8_t { G_IDLE, G_TEST, G_RUN, G_SWOFF, G_SWON, G_DONE, G_FAULT };

struct GenView {
  GenState st;
  float mA, V;          // curentul si tensiunea acum
  float Q, mg, ppm;     // sarcina (C), argint (mg), concentratie (mg/L)
  float tgtPpm, liters; // tinta turei curente
  uint32_t sec;         // durata turei
  int32_t remSec;       // timp ramas estimat, -1 = necunoscut
  bool pol;             // polaritatea (releu)
  bool ina;             // INA226 gasit
  float testmA;         // curentul masurat la testul de apa, -1 = nefacut
};

void genBegin();
void genLoop();
bool genStart(bool skipTest);
void genStop();
bool genRunning();
GenView genView();
const char *genStateName(GenState s);   // ASCII, pentru OLED
const String &genMessage();
String genStatusJson();
String genHistoryJson();
String genLog();
void beep(uint8_t n, uint16_t onMs, uint16_t offMs);
