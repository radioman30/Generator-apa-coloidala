/*******************************************

  Name.......:  MiniKSMonster
  Descriere..:  sketch Arduino pentru generatorul de argint coloidal Mini KS Monster, derivat din https://github.com/AgH2O/ks_shield
  Traducere..:  comentarii si texte de pe ecran in romana; logica e IDENTICA cu originalul (vezi ANALIZA_SOFTWARE.md)
  Project....:  https://www.silbermonster.de
  License....:  This work is licensed under the Creative Commons Attribution-NonCommercial-ShareAlike 3.0 Unported License.
                To view a copy of this license, visit http://creativecommons.org/licenses/by-nc-sa/3.0/ or send a letter to
                Creative Commons, 171 Second Street, Suite 300, San Francisco, California, 94105, USA.

********************************************/

#include "SSD1306Ascii.h"                 // biblioteca ASCII pentru OLED
#include "SSD1306AsciiAvrI2c.h"

#include <EEPROM.h>                       // biblioteca EEPROM

#define I2C_ADDRESS 0x3C                  // 0X3C+SA0 - 0x3C or 0x3D

SSD1306AsciiAvrI2c oled;                  // obiectul ecranului

#define SWL 6                             // butoane: stanga, mijloc, dreapta
#define SWM 7
#define SWR 8

#define START 9                           // liniile de comanda
#define AUDIO 5
#define POLW  10

#define TIMER_START TCCR1B |= (1 << CS12) | (0 << CS11) | (0 << CS10); // seteaza bitii
#define TIMER_STOP  TCCR1B &= ~((1 << CS12) | (1 << CS11) | (1 << CS10)); // sterge bitii

float liter = 0.25;                       // valori initiale
float ppm = 50;                           // ppm dorit

boolean polaritaet = true;
boolean wassertest = false;               // testul de calitate a apei e oprit implicit
boolean display = true;                   // ecran activ
float akt_ppm = 0;
char text[32];

unsigned int taste, i, eine_minute, Position, adc_wert, adc_wert_a1;
unsigned int polwechselzeit1 = 15;
unsigned int polwechselzeit2 = 10;
unsigned int polwechselzeit;
float polwechselschwelle = 2.5;
float spannung;
float strom_mess;
float strom_wassertest;                   // curentul masurat la testul de apa
float schwellenwert_wassertest = 1.5;     // <1,5 test apa trecut, >1,5 picat (atentie: compara mV, nu mA, vezi ANALIZA)
float shunt = 47;                         // 47 Ohm 0.1%

float Q_gesamt = 0;                       // variabile pentru metoda ppm (Faraday)
float Q_messung = 0;
float faktor = 0.001118083;               // = M / z * F , 107,8782/1*96485
float mah = 0;
float schrittweite_adc = 2.490;
float zielmasse;
float masse;
unsigned int intervall = 1;               // masoara la fiecare 1 s
long unsigned int sek = 0;
char stringbuf[16];
int stunde, minute, sekunde;
int b;

unsigned long previousMillis = 0;
int interval = 5000;                      // intervalul de repetare a tastelor, in milisecunde
unsigned long previousCounter = 0;
int intervaldisplay = 60000;              // intervalul de protectie a ecranului (stingere), in secunde

int filterfactor;
float filter;

void setup() {
  
                                          // configurarea intreruperii Timer1 la 1 Hz
                                          // TIMER 1 pentru intreruperi la 1 Hz:
  cli();                                  // opreste intreruperile
  TCCR1A = 0;                             // tot registrul TCCR1A la 0
  TCCR1B = 0;                             // la fel pentru TCCR1B
  TCNT1  = 0;                             // contorul porneste de la 0
                                          // registrul de comparare pentru 1 Hz
  OCR1A = 62499;                          // = 16000000 / (256 * 1) - 1 (trebuie < 65536)
  TCCR1B |= (1 << WGM12);                 // porneste modul CTC
                                          // bitii CS12, CS11, CS10 pentru prescaler 256
  TCCR1B |= (1 << CS12) | (0 << CS11) | (0 << CS10);
  TIMSK1 |= (1 << OCIE1A);                // activeaza intreruperea de comparare a timerului
  // TIMSK1 |= (0 << OCIE1A);             // dezactiveaza intreruperea timerului 
  sei();                                  // permite intreruperile
  TIMER_STOP

  pinMode(SWL, INPUT);                    // initializeaza butoanele (pull-down extern)
  digitalWrite(SWL, LOW);
  pinMode(SWM, INPUT);
  digitalWrite(SWM, LOW);
  pinMode(SWR, INPUT);
  digitalWrite(SWR, LOW);

  pinMode(START, OUTPUT);                 // initializeaza liniile de comanda
  digitalWrite(START, HIGH);              // valoare initiala HIGH = oprit
  pinMode(AUDIO, OUTPUT);
  pinMode(POLW, OUTPUT);
  digitalWrite(POLW, LOW);                // valoare initiala LOW

  oled.begin(&Adafruit128x64, I2C_ADDRESS);// initializeaza OLED-ul
  oled.setContrast(100);                  // reglaj contrast
  oled.clear();
  oled.set2X();
  oled.setFont(X11fixed7x14B);
  oled.println(" Mini KS");               // mesaj de pornire
  oled.println(" Monster");
  oled.set1X();
  oled.setFont(fixed_bold10x15);
  delay(2000);                            // 2 s sunt de ajuns

  analogReference(EXTERNAL);              // referinta analogica externa 2,5 V

  int eeAddress = 1;                      // citeste EEPROM
  int eepromtest = 0;
  eepromtest = EEPROM.read(0);
  if (eepromtest == 1) {
    liter = EEPROM.get(eeAddress, liter);
    eeAddress += sizeof(float); //muta adresa dupa float-ul 'liter'
    ppm = EEPROM.get(eeAddress, ppm);
    eeAddress += sizeof(float); //muta adresa dupa float-ul 'ppm'
    polwechselzeit1 = EEPROM.get(eeAddress, polwechselzeit1);
    eeAddress += sizeof(unsigned int); //muta adresa dupa unsigned int 'polwechselzeit1'
    polwechselzeit2 = EEPROM.get(eeAddress, polwechselzeit2);
    eeAddress += sizeof(unsigned int); //muta adresa dupa unsigned int 'polwechselzeit2'
    polwechselschwelle = EEPROM.get(eeAddress, polwechselschwelle);
  }
}

uint8_t lese_tasten(void) {               // citeste butoanele si intoarce 1-7
  uint8_t zwi_speich = 0;
  if (digitalRead(SWL) == HIGH)
    zwi_speich = 1;
  if (digitalRead(SWM) == HIGH)
    zwi_speich += 2;
  if (digitalRead(SWR) == HIGH)
    zwi_speich += 4;
  return zwi_speich;

}

void print_wassermenge(float liter) {     // ecranul 1 - cantitatea de apa
  oled.clear();
  oled.setCursor(3, 0);
  oled.print("Cantit. apa");
  oled.setCursor(8, 4);
  oled.print(liter);
  oled.print(" litri");

}

void print_ppm(float ppm) {               // ecranul 2 - ppm dorit
  oled.clear();
  oled.setCursor(9, 0);
  oled.print("Concentr.");
  oled.setCursor(29, 4);
  oled.print((int)ppm);
  oled.print(" ppm ");
}

void print_polw1(unsigned int polwechselzeit1) {
  oled.clear();                           // ecranul 3 - timpul de inversare 1
  oled.setCursor(4, 0);
  oled.print("Inversare 1");
  oled.setCursor(26, 4);
  oled.print(polwechselzeit1);
  oled.print(" sec.");
}

void print_schwelle(float polwechselschwelle) {
  oled.clear();                           // ecranul 4 - pragul de curent
  oled.setCursor(4, 0);
  oled.print(" Prag");
  oled.setCursor(26, 4);
  oled.print(polwechselschwelle);
  oled.print(" mA");
}

void print_polw2(unsigned int polwechselzeit2) {
  oled.clear();                           // ecranul 5 - timpul de inversare 2
  oled.setCursor(4, 0);
  oled.print("Inversare 2");
  oled.setCursor(26, 4);
  oled.print(polwechselzeit2);
  oled.print(" sec.");
}
void print_wassertest(void) {             // ecranul 6 - test apa si intrebarea Start
  oled.clear();

  if (wassertest) {
    oled.setCursor(0, 0);
    oled.print("Test apa: ");
    digitalWrite(START, LOW);
    delay(200);
    adc_wert_a1 = analogRead(1);
    strom_wassertest = (float) (adc_wert_a1 * schrittweite_adc);
    delay(200);
    oled.setCursor(0, 2);
    if (strom_wassertest < schwellenwert_wassertest) {
      oled.print("OK");
    } else {
      oled.print("Nu e bun");
    }
    delay(200);
    digitalWrite(START, HIGH);
    oled.setCursor(0, 4);
    oled.set2X();
    oled.print("Start?");
    oled.set1X();
  } else {
    oled.setCursor(0, 2);
    oled.set2X();
    oled.print("Start?");
    oled.set1X();
  }
}

void erste_zeile_clean() {                // sterge primul rand
  oled.home();
  oled.print("                 ");
}

void zweiSekunden(void) {                 // pauza 2 s, dar citeste butoanele stanga si dreapta
  for (i = 0; i < 100; i ++)
    if ((lese_tasten() == 4) || (lese_tasten() == 1) )
      break;
    else
      delay(20);
}

void software_Reset() {                   // reporneste programul de la inceput, dar
  //  asm volatile ("  jmp 0");           // nu reseteaza perifericele si registrele
}
                                          // calculeaza masa tinta
float errechne_zielmasse(float ppm, float wasser) {
  return (wasser * 1000 / 1000000) * ppm; // masa = (apa * 1000 (grame) / 1000000) * ppm
}
                                          // calculeaza ppm din masa
float masse2ppm(float masse, float liter) {
  return (masse / (liter * 1000 / 1000000));
}

void sek2hhmmss(long int zeit) {          // formateaza ceasul/contorul
  if (zeit > 59) {
    minute++;
    sek = 0;
  }
  if (minute > 59) {
    stunde++;
    minute = 0;
  }
  if (stunde > 9) {                       // o singura cifra, maxim 9
    stunde = 0;
  }
}

ISR(TIMER1_COMPA_vect) {                  // rutina de intrerupere la fiecare 1 s

  adc_wert = analogRead(0);               // masoara U pe divizorul de tensiune
  adc_wert_a1 = analogRead(1);            // masoara I pe suntul de 47 ohm

  filterfactor = 10;                      // factorul filtrului
  filter = ((filter * filterfactor) + adc_wert_a1) / (filterfactor + 1);

  spannung = (float) adc_wert * 0.00244;  // 0,00244140625 (2,5 V / 1024), valoarea exacta conteaza
                                          // Ushunt * 1000 = mV
  strom_mess = (float) (filter * schrittweite_adc);
  strom_mess = (strom_mess / shunt) ;     // I = Ushunt / Rshunt

  Q_messung =  strom_mess  * intervall;   // Coulomb = I * t
  Q_gesamt = Q_gesamt + Q_messung;        // Q adunat
  masse = (Q_gesamt / 1000) * faktor;     // Qgesamt din mC in C
  mah = (Q_gesamt / 1000) * 0.2795476873690739;
  sek2hhmmss(sek);
  akt_ppm = masse2ppm(masse, liter);

  ppm = masse2ppm(masse, liter);
  
  if (display) {
    oled.setCursor(18, 0);                 // OLED randul 1
    sprintf(stringbuf, "%01d:%02d:%02d", stunde, minute, sek);
    oled.print(stringbuf);
    oled.setCursor(18, 2);                 // OLED randul 2
    oled.print(ppm);
    oled.print(" ppm    ");
    oled.setCursor(18, 4);                 // OLED randul 3
    if (lese_tasten() == 2) {
      oled.print((int)(spannung * 67.76)); // factorul masurat al divizorului de tensiune
      oled.print(" Volt      ");

    } else {
      oled.print(mah);
      oled.print(" mAh       ");
    }
    oled.setCursor(18, 6);                 // OLED randul 4
    oled.print(strom_mess);
    oled.print(" mA ");

  } else {
    oled.clear();
  }
  unsigned long currentCounter = i;        // stingere automata a ecranului
  if ((unsigned long)(currentCounter - previousCounter) >= intervaldisplay) {
    display = false;
    if (lese_tasten() >= 1) {
      previousCounter = currentCounter;
    }
  } else {
    display = true;
  }
  if (strom_mess < polwechselschwelle)
    {
      polwechselzeit = polwechselzeit1;
    }
    else
    {
      polwechselzeit = polwechselzeit2;
    }
  if (!(i % (polwechselzeit)))             // inversare de polaritate la 15 s / timpul de baza
  { polaritaet = !polaritaet;
    digitalWrite(START, HIGH);
    delay(500);
    digitalWrite(POLW, polaritaet);
    delay(500);
    digitalWrite(START, LOW);
    if (display) {
      if (polaritaet) {
        oled.setCursor(105, 0); oled.print("-");
      } else {
        oled.setCursor(105, 0); oled.print("+");
      }
    }
  }
  sek++;
  i++;                                     // intervall x i = timpul total
}

void biep(void) {
  tone(AUDIO, 2600);                       // bip
  delay(50);
  noTone(AUDIO);
}

void biep2(void) {
  tone(AUDIO, 2600);                       // bip lung
  delay(1000);
  noTone(AUDIO);
  delay(400);
}

// *** B U C L A   P R I N C I P A L A ***
void loop() {
  do {                                     // inapoi in bucla
    print_wassermenge(liter);
    do {                                   // alege cantitatea de apa
      if (lese_tasten() == 1) {
        if (liter < 5.00)
          if (liter <= 0.79) {
            liter += 0.01 ;
          } else {
            liter += 0.05 ;
          }
        oled.setCursor(8, 4);
        oled.print(liter);
        biep();
      }
      if (lese_tasten() == 2) {
        if (liter > 0.05)
          if (liter < 0.80) {
            liter -= 0.01 ;
          } else {
            liter -= 0.05 ;
          }
        oled.setCursor(8, 4);
        oled.print(liter);
        biep();
      }
      unsigned long currentMillis = millis();
      if ((unsigned long)(currentMillis - previousMillis) >= interval) {
        delay(50);
        if (lese_tasten() == 0) {
          previousMillis = currentMillis;
        }
      } else {
        delay(300);
      }
    } while (lese_tasten() != 4);
    biep();

    print_ppm(ppm);
    do {
      if (lese_tasten() == 1) {
        if (ppm < 1000)
          if (ppm < 20) {
            ppm += 1 ;
          } else {
            ppm += 5 ;
          }
        oled.setCursor(29, 4);
        oled.print((int) ppm);
        oled.println(" ppm  ");
        biep();
      }
      if (lese_tasten() == 2) {
        if (ppm > 1)
          if (ppm < 20) {
            ppm -= 1 ;
          } else {
            ppm -= 5 ;
          }
        oled.setCursor(29, 4);
        oled.print((int) ppm);
        oled.println(" ppm  ");
        biep();
      }
      unsigned long currentMillis = millis();
      if ((unsigned long)(currentMillis - previousMillis) >= interval) {
        delay(50);
        if (lese_tasten() == 0) {
          previousMillis = currentMillis;
        }
      } else {
        delay(300);
      }
    } while (lese_tasten() != 4);
    biep();

print_polw1(polwechselzeit1);
    do {                                   // alege timpul de inversare a polaritatii
      if (lese_tasten() == 1) {
        if (polwechselzeit1 < 600)         // maxim 600 s = 10 min
          polwechselzeit1 += 1 ;
        oled.setCursor(26, 4);
        oled.print(polwechselzeit1);
        oled.print(" sec. ");
        biep();
      }
      if (lese_tasten() == 2) {
        if (polwechselzeit1)               // minim jos
          polwechselzeit1 -= 1 ;
        oled.setCursor(26, 4);
        oled.print(polwechselzeit1);
        oled.print(" sec. ");
        biep();
      }
      unsigned long currentMillis = millis();
      if ((unsigned long)(currentMillis - previousMillis) >= interval) {
        delay(50);
        if (lese_tasten() == 0) {
          previousMillis = currentMillis;
        }
      } else {
        delay(300);
      }
    } while (lese_tasten() != 4);
    biep();
    
    print_schwelle(polwechselschwelle);
    do {                                   // alege timpul de inversare a polaritatii
      if (lese_tasten() == 1) {
        if (polwechselschwelle < 10)       // maxim 10 mA
          polwechselschwelle += 0.1 ;
        oled.setCursor(26, 4);
        oled.print(polwechselschwelle);
        oled.print(" mA ");
        biep();
      }
      if (lese_tasten() == 2) {
        if (polwechselschwelle)            // minim jos
          polwechselschwelle -= 0.1 ;
        oled.setCursor(26, 4);
        oled.print(polwechselschwelle);
        oled.print(" mA ");
        biep();
      }
      unsigned long currentMillis = millis();
      if ((unsigned long)(currentMillis - previousMillis) >= interval) {
        delay(50);
        if (lese_tasten() == 0) {
          previousMillis = currentMillis;
        }
      } else {
        delay(300);
      }
    } while (lese_tasten() != 4);
    biep();
    
    print_polw2(polwechselzeit2);
    do {                                  // alege timpul de inversare a polaritatii
      if (lese_tasten() == 1) {
        if (polwechselzeit2 < 600)        // maxim 600 s = 10 min
          polwechselzeit2 += 1 ;
        oled.setCursor(26, 4);
        oled.print(polwechselzeit2);
        oled.print(" sec. ");
        biep();
      }
      if (lese_tasten() == 2) {
        if (polwechselzeit2)              // minim jos
          polwechselzeit2 -= 1 ;
        oled.setCursor(26, 4);
        oled.print(polwechselzeit2);
        oled.print(" sec. ");
        biep();
      }
      unsigned long currentMillis = millis();
      if ((unsigned long)(currentMillis - previousMillis) >= interval) {
        delay(50);
        if (lese_tasten() == 0) {
          previousMillis = currentMillis;
        }
      } else {
        delay(300);
      }
    } while (lese_tasten() != 4);
    biep();
    
    int eeAddress = 1;                    // scrie in EEPROM
    EEPROM.write(0, 1);
    EEPROM.put(eeAddress, liter);
    eeAddress += sizeof(float); //muta adresa dupa float-ul 'liter'
    EEPROM.put(eeAddress, ppm);
    eeAddress += sizeof(float); //muta adresa dupa float-ul 'ppm'
    EEPROM.put(eeAddress, polwechselzeit1);
    eeAddress += sizeof(unsigned int); //muta adresa dupa 'polwechselzeit1' (e unsigned int, nu float)
    EEPROM.put(eeAddress, polwechselzeit2);
    eeAddress += sizeof(unsigned int); //muta adresa dupa 'polwechselzeit2' (e unsigned int, nu float)
    EEPROM.put(eeAddress, polwechselschwelle);
    
    oled.clear();
    delay(1000);
    do {                                  // ultima verificare a utilizatorului
      oled.setCursor(0, 0);
      oled.print((int)ppm);
      oled.print(" ppm");
      oled.setCursor(0, 2);
      oled.print(liter);
      oled.print(" litri");
      oled.setCursor(0, 4);
      oled.print((int)ppm/5);
      oled.print(" mg/L");
      oled.setCursor(0, 6);
      oled.print("Apa rece");
      taste = lese_tasten();
      zweiSekunden();                     // pauza contra palpairii ecranului, dar citeste tastele
    } while (taste != 4 && taste != 2 && taste != 1); //la apasarea unei taste iese din bucla
    biep();
  } while ( taste != 4 && taste != 2);    // nu se intoarce doar daca tasta = 4 (mergi mai departe)

  delay(1000);
  print_wassertest();                     // test de calitate a apei si intrebarea Start
  do {
    taste = lese_tasten();                // mergi mai departe la orice tasta
  } while (taste != 4);
  biep();

  switch (taste)
  {
    case 1:
    case 2:
    case 4:
      oled.clear();
      zielmasse = errechne_zielmasse(ppm, liter);
      digitalWrite(START, LOW);           // porneste convertorul DC/DC
      TIMER_START
      do {                                // BUCLA DE LUCRU PANA E GATA ARGINTUL COLOIDAL
        delay(100);                       // 0,1 s
        if (lese_tasten() == 7) {         // fac reset software?
          biep();
          software_Reset();
        }
      } while (masse <= zielmasse);       // SFARSITUL BUCLEI DE LUCRU

      digitalWrite(START, HIGH);          // opreste convertorul DC/DC
      TIMER_STOP
      digitalWrite(POLW, LOW);
      oled.setCursor(18, 0);              // OLED randul 1
      sprintf(stringbuf, "%01d:%02d:%02d", stunde, minute, sek);
      oled.print(stringbuf);
      oled.setCursor(18, 2);              // OLED randul 2
      oled.print(ppm);
      oled.print(" ppm    ");
      oled.setCursor(18, 4);              // OLED randul 3
      oled.print(mah);
      oled.print(" mAh       ");
      oled.setCursor(18, 6);              // OLED randul 4
      oled.print("AgC gata");
      for (b = 1; b <= 10; b++ ) {        // gata, 10 bipuri
        biep2();
      }
      break;
  }

  do {                                    // asteapta pana se apasa o tasta
    taste = lese_tasten();
  } while (taste != 4 && taste != 2 && taste != 1);
  Q_gesamt = 0; i = 0; sek = 0; stunde = 0; minute = 0; zielmasse = 0; masse = 0; display = true; // reseteaza contoarele
  delay(1000);
}
