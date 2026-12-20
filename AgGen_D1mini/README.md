# AgGen: generator de argint coloidal pe Wemos D1 mini

Pornește de la ideea MiniKSMonster (sursă de ~60 V cu limitare de curent, inversare de polaritate, oprire după legea lui Faraday). Hardware-ul și software-ul sunt refăcute pentru ESP8266 și repară problemele găsite în `../ANALIZA_SOFTWARE.md`:

| Problema în original | Aici |
|---|---|
| curent măsurat cu ADC-ul intern pe 47 Ω (~53 µA pe treaptă) | INA226 cu șunt de 4,7 Ω: ~0,5 µA pe treaptă, zero învățat automat |
| test de apă cu unități greșite (mV comparați cu mA) | testul compară mA cu mA: 2 s de așezare, 1 s de măsură |
| `delay()` în întrerupere, releu comutat sub tensiune | sursa se oprește 0,4 s, releul comută, sursa repornește după 60 ms |
| „mg/L” = ppm/5 | ppm = mg/L, afișat corect |
| citiri neprotejate între întrerupere și buclă | totul rulează în `loop()`, fără întreruperi proprii |
| fără protecții | supracurent 2 s, fără curent 60 s, timp maxim, senzor pierdut |

## Fișiere

| Fișier | Conținut |
|---|---|
| `schema_fritzing.html` | cablajul în stil Fritzing, interactiv; deschide-l în browser |
| `firmware/` | proiect PlatformIO pentru `d1_mini` |

## Componente

| Ref. | Componentă | Note |
|---|---|---|
| — | Wemos D1 mini (ESP8266) | alimentat din USB, 5 V / minim 500 mA |
| PS1, PS2 | Murata NMA0515DC (sau NMA0515SC) | 5 V → ±15 V izolat, 1 W; ieșirile în serie dau ~60 V |
| U3 | LR12N3-G (Microchip), TO-92 | regulator liniar până la 100 V, folosit ca sursă de curent |
| R4 | 220 Ω | curent maxim 1,2 V / 220 Ω ≈ 5,5 mA (120 Ω → 10 mA, cu LR12 mai cald) |
| U2 | modul INA226 | **scoate R100 de pe modul și pune 4,7 Ω 1 %** (Rs) |
| K1 | releu 5 V cu 2 contacte inversoare | HK19F-DC5V-SHG, Omron G5V-2-5VDC sau similar |
| Q1 | IRLZ44N (MOSFET logic-level) | comută intrarea convertoarelor |
| Q2 | BC337 | comandă releul |
| VD1 | 1N4148 | diodă de stingere pe bobina releului |
| ZD1 | Zener 62 V (BZX85C62 sau 1N5372) | protecție pe ieșirea de 60 V |
| C1 | 100 µF / 16 V | pe intrarea convertoarelor |
| C2 | 1 µF / 100 V, film | pe ieșirea de 60 V |
| C3 | 100 nF ceramic | pe A0 |
| R1 / R2 | 100 Ω / 100k | poarta lui Q1 (R2 îl ține blocat la pornire) |
| R5 / R6 | 1k / 10k | baza lui Q2 |
| R3 | 220k | descarcă C2 după oprire |
| R7 | 6,8 MΩ | divizor pentru citirea tensiunii pe A0 (până la ~71 V) |
| R8 | 100 Ω | în serie cu buzzerul |
| F1 | siguranță resetabilă 0,5 A | pe intrarea convertoarelor |
| BZ1 | difuzor piezo pasiv | |
| S1 | buton | Start/Stop |
| U4 | OLED 0,96″ SSD1306 I²C (opțional) | adresa 0x3C |
| X1 | bornă cu 2 căi | spre electrozi |
| — | 2 electrozi de argint 999,9 | sârmă sau bară, ~2 mm, 8–10 cm scufundați |

Pinii (din `firmware/src/config.h`):

| D1 mini | GPIO | Funcție |
|---|---|---|
| D1 | 5 | SCL (INA226, OLED) |
| D2 | 4 | SDA |
| D3 | 0 | buton Start/Stop la GND |
| D4 | 2 | LED de pe placă: clipește cât rulează |
| D5 | 14 | START: poarta lui Q1, 1 = sursa de 60 V pornită |
| D6 | 12 | releul de polaritate, prin Q2 |
| D8 | 15 | buzzer |
| A0 | — | tensiunea după limitator, prin 6,8 MΩ |

## Firmware

```
cd firmware
pio run -t upload            # prima dată pe USB
```

După aceea poți urca și prin WiFi, de la `http://192.168.4.1/update`, cu fișierul `.pio/build/d1_mini/firmware.bin`.

Pagina de comandă:
1. Te conectezi la rețeaua WiFi **AgGen**, parola **argint123**.
2. Deschizi **http://192.168.4.1**.
3. Opțional, rețeaua de acasă se setează din pagină; apoi pagina e la http://aggen.local.

Ce găsești în pagină:
- concentrația (calculată / țintă), curentul, tensiunea, timpul scurs și rămas, argintul (mg) și sarcina (C), plus o bară de progres;
- butoanele Start, Start fără test de apă și Stop;
- graficul curentului și al tensiunii pe toată tura;
- setările: litri, ppm, inversarea polarității (s), testul de apă și pragul lui, alarma de supracurent, curentul minim, timpul maxim, valoarea șuntului, calibrarea tensiunii;
- ultimele 10 ture (jurnal în flash).

Butonul S1 face Start, cu test de apă dacă testul e activ, sau Stop.

**Cum se oprește:** când m = Q · 1,118 mg/C ajunge la ppm × litri. Atunci sursa se oprește și se aud 10 bipuri. Erorile se anunță cu 3 bipuri lungi și mesajul afișat în pagină.

## Punere în funcțiune

1. **Fără convertoare și fără electrozi.** Urcă firmware-ul, deschide pagina și verifică „INA226 OK” (butoanele Start sunt active). Pe serial, la 115200, apare starea la fiecare 5 s.
2. **Testează comenzile cu un multimetru:**
   - la Start, D5 trece pe 3,3 V și Q1 conduce;
   - la inversare (pune 5 s în setări), releul face clic, iar sursa e oprită 0,4 s înainte;
   - la Stop, totul revine pe 0.
3. **Montează convertoarele, dar nu și electrozii.**
   - La Start ar trebui să ai ~55–60 V pe C2.
   - Pe X1 vei vedea aceeași tensiune (fără sarcină), iar curentul ~0.
   - După ~90 s apare „fără curent 60 s”, ceea ce e corect fără electrozi.
4. **Calibrează tensiunea.** Măsoară cu multimetrul pe ieșire și scrie valoarea în „Calibrare tensiune”.
5. **Testează limitarea:**
   - pune un rezistor de 1 kΩ / 0,5 W pe X1 în loc de electrozi;
   - curentul trebuie să se oprească la ~5,5 mA, iar tensiunea pe rezistor să fie ~5,5 V;
   - alarma de supracurent (8 mA implicit) nu trebuie să sară.
6. **Abia acum pune electrozii în apă distilată.** La start, testul de apă măsoară de obicei câteva zecimi de mA. Peste 1,5 mA înseamnă apă care conduce prea bine: nu e distilată, sau vasul e murdar.

## Siguranță

- **Pe placă sunt până la ~60 V c.c.** Curentul e limitat la ~5,5 mA, iar sursa e izolată de USB, dar nu atinge electrozii și zona roșie cât rulează.
- **Convertoarele se opresc** prin Q1 la Stop, la eroare și la repornirea plăcii: R2 ține poarta la GND cât ESP8266 pornește.
- **Calculul Faraday** dă argintul plecat din anod și e o limită superioară: o parte se redepune pe celălalt electrod sau pe fund. Vezi `../ANALIZA_SOFTWARE.md`, secțiunea 3.
- **Consumul de argint coloidal** nu e aprobat ca tratament, iar folosirea repetată poate da argirie. Vezi `../CERCETARE.md`, secțiunea 6.

## Ce nu e verificat

Firmware-ul rulează pe un D1 mini: pornește, face punctul de acces, iar pagina, setările și refuzul de Start fără INA226 au fost verificate. Montajul de putere nu a fost construit, deci tura completă (test de apă, inversare, oprire la țintă) nu e încă testată pe hardware. Pinii LR12 și NMA0515DC trebuie verificați în foile de catalog înainte de lipire: desenul îi arată după funcție, nu după numărul pinului.
