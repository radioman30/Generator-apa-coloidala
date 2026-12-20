# Analiza algoritmului software

Analizate: `MiniKSMonsterEX/sketch/sketch.ino` (602 linii), `MiniKSMonsterHDT.ino` v0.2 (988 linii; arhivele `-0.2` și `-master` sunt identice) și `silverino.ino` (250 linii).

**Pe scurt:** formula e corectă. Contorul de sarcină și legea lui Faraday dau ppm corect, iar testul autorului Silverino confirmă calculul la secundă. Implementarea EX are însă un test de apă care practic nu poate trece, un afișaj „mg/L” greșit și o pauză la inversarea polarității care nu există în realitate. Niciuna nu strică ppm-ul calculat, dar trebuie știute.

---

## 1. Algoritmul, pas cu pas (EX și HDT; Silverino e la fel, cu INA219)

```
setări: V (litri), ppm_țintă
masa_țintă [g] = V · 1000 / 10⁶ · ppm          = V[L] · ppm / 1000
pornește sursa (START = LOW), pornește Timer1 la 1 Hz
la fiecare secundă (ISR):
    adc   = analogRead(A1)                       // tensiunea pe șuntul de 47 Ω
    filtru = (filtru·10 + adc) / 11               // medie exponențială, τ ≈ 11 s
    I[mA] = filtru · 2,490 mV / 47 Ω
    Q[mC] += I · 1 s
    masa[g] = Q/1000 · 0,001118083                // M_Ag / (z·F) = 107,868 / 96485
    ppm   = masa / (V/1000)
    la fiecare N secunde: inversează polaritatea (releu)
bucla principală: așteaptă până masa > masa_țintă, apoi oprește sursa, 10 bipuri
```

### Verificarea formulelor

| Element | Valoare în cod | Corect? |
|---|---|---|
| Constanta Faraday pentru Ag | 0,001118083 g/C | **da**: 107,8682 / 96485,33 = 0,0011180 g/C |
| ppm ↔ masă | ppm = g / (L·10⁻³) = mg/L | **da** |
| Pasul ADC | 2,490 mV (teoretic 2,5 V / 1024 = 2,441 mV) | calibrat de autor pe referința LM336 reală, +2 % |
| Rezoluția curentului | 2,49 mV / 47 Ω = **53 µA** pe treaptă | suficientă la 1–10 mA; la 1 mA, o treaptă = 5 % |
| Domeniul curentului | 2,5 V / 47 Ω = 53 mA | larg, sursa limitează oricum la ~10 mA |
| mAh | Q[C] · 0,27955 | **+0,6 % greșit**: corect e 1/3,6 = 0,27778; doar pentru afișare |

**Verificare practică:** Silverino, 5 mA, 0,4 L, 50 ppm → 20 mg → 17,89 C → 3578 s = **59 min 38 s**. Autorul a notat în cod „1 h 00 min 25 s”. Diferența de 0,8 % e în toleranța INA219.

---

## 2. Probleme găsite, în ordinea importanței

### 2.1 Testul de apă din EX nu poate trece (bug real)

```cpp
adc_wert_a1 = analogRead(1);
strom_wassertest = (float)(adc_wert_a1 * schrittweite_adc);   // rezultatul e în mV pe șunt, NU în mA
if (strom_wassertest < schwellenwert_wassertest)               // 1.5
```

Valoarea comparată e **tensiunea pe șunt în mV**, nu curentul. Pragul de „1,5” înseamnă 1,5 mV / 47 Ω = **0,032 mA**. Orice citire ADC ≥ 1, adică orice curent peste ~0,05 mA, dă „Mangelhaft” (necorespunzător).

- **HDT a reparat bug-ul:** împarte la șunt (linia 297), deci pragul devine 1,5 mA, cum era intenția.
- În EX testul e oprit implicit (`wassertest = false`), de aceea bug-ul nu se observă.

### 2.2 Pauza de 1 s la inversarea polarității nu există

```cpp
ISR(TIMER1_COMPA_vect) { ...
    digitalWrite(START, HIGH);   // oprește sursa
    delay(500);
    digitalWrite(POLW, polaritaet);   // comută releul
    delay(500);
    digitalWrite(START, LOW);    // pornește sursa
```

Intenția era: oprește sursa, așteaptă, comută releul, așteaptă, pornește sursa. Dar `delay()` este **în rutina de întrerupere**, unde întreruperile sunt oprite.

Am verificat codul `delay()` și `micros()` din core-ul Arduino AVR instalat pe PC și am simulat comportamentul. Contorul de depășiri al Timer0 rămâne înghețat, iar `micros()` sare înapoi cu ~1 ms la fiecare tur al lui TCNT0. Scăderea fără semn `micros() - start` devine atunci uriașă, iar `delay(500)` **se termină în 1–2 ms**, indiferent de pornire (simulat pentru 18 valori inițiale ale TCNT0).

Consecințe:
- releul comută practic **sub tensiune**, cu sursa repornită după ~2 ms. Releul are timp de acționare de câțiva ms, deci contactele se mută cu sursa pornită. La ~60 V și câțiva mA apare scântei mică, iar contactele se uzează în timp, dar nu e periculos;
- ceasul afișat nu pierde secunde, cum s-ar fi crezut;
- sarcina numărată **nu** e afectată.

### 2.3 Afișajul „mg/L” e de 5 ori mai mic

```cpp
oled.print((int)ppm/5);
oled.print(" mg/L");
```

În apă, 1 ppm = 1 mg/L. Ecranul de confirmare arată de exemplu „50 ppm / 10 mg/L”, ceea ce e greșit: corect e 50 mg/L. Nu are efect asupra procesului. Probabil e o rămășiță a unei conversii din alt proiect.

### 2.4 Variabila `ppm` e suprascrisă de întrerupere

`ppm` ține ținta setată, dar ISR-ul o rescrie cu valoarea calculată (`ppm = masse2ppm(...)`, linia 280). Masa țintă e calculată înainte de pornire, deci tura curentă nu e afectată. La tura următoare însă meniul pornește de la valoarea atinsă (de exemplu 50,04 în loc de 50), iar pașii de ±5 lasă zecimale ascunse. Afectează doar cosmetica și ținta următoare, cu sub 0,1 %.

### 2.5 Citire neatomică a unui `float` partajat

Bucla `while (masse <= zielmasse)` citește `masse` (4 octeți) în timp ce ISR-ul o poate scrie. Pe AVR, o citire întreruptă la jumătate poate da o valoare amestecată, iar dacă aceasta iese mai mare decât ținta, procesul se oprește prea devreme. Probabilitatea e foarte mică, pentru că scrierea are loc o dată pe secundă și durează câteva µs. Corect ar fi să se citească cu `cli()` / `sei()` în jur. Același lucru e valabil în Silverino pentru `current_mA` și `masse`.

### 2.6 Filtrul de curent: întârziere și valoare veche

- Filtrul exponențial (τ ≈ 11 s) pornește de la 0 la prima tură. Pierderea totală e de aproximativ 11 s × curentul final, adică ~1,5 % din sarcină la o tură de 37 min la 3 mA. Procesul se oprește cu atât **mai târziu**, deci ppm-ul real iese puțin peste țintă.
- `filter` **nu e resetat** între ture (linia 600 resetează tot, mai puțin filtrul). Tura a doua pornește cu curentul de la finalul primei, deci eroarea aproape dispare. Efectul e inconsecvent, dar mic.

### 2.7 Variabila `i` folosită de două ori

`i` este contorul de secunde al ISR-ului (pentru inversare și stingerea ecranului), dar și variabila de buclă din `zweiSekunden()` din meniu. La pornire, `i` are o valoare rămasă (0–100), deci prima inversare vine la un moment arbitrar. E inofensiv, doar un stil de programare fragil.

### 2.8 Timp de inversare 0

EX permite timp de inversare 0. Pe AVR, `i % 0` dă un rezultat nedefinit: practic inversare doar la `i = 0`, deci deloc după aceea. HDT verifică explicit (`if (polwechselzeit != 0)`). Silverino are o problemă înrudită: `sek % (polwechselzeit*60)`, dar `sek` se resetează la fiecare 60 s, deci orice valoare >1 min tot la 1 min ar inversa. Valoarea e fixă la 1 în cod, așa că nu se vede.

### 2.9 Ecranul scris din întrerupere

EX și HDT scriu pe OLED din ISR (I²C prin polling, ~20–30 ms pe cadru). Merge, pentru că în ISR nu se mai așteaptă nimic altceva, dar blochează butoanele și `millis()` pe durata scrierii. Silverino scrie pe LCD tot din ISR.

---

## 3. Ce NU poate ști algoritmul (limite de principiu)

1. **Randamentul de 100 %.** Faraday dă argintul plecat din anod. Argintul redepus pe catod (crusta gri) și cel care se depune pe fundul vasului sunt numărate, dar nu mai sunt în apă. Cu inversarea polarității, crusta se redizolvă parțial, iar acesta e și unul din motivele inversării.
2. **Forma argintului.** Calculul nu face diferența între ioni (Ag⁺) și particule.
3. **Reacții secundare.** La tensiuni mari se descompune și apa, care consumă curent fără să dizolve argint. Cu curent mic și apă curată efectul e mic, dar existent. Calculul supraestimează puțin ppm-ul.

Ppm-ul afișat este deci **o limită superioară** a argintului total dizolvat, nu o măsurătoare.

---

## 4. Concluzie

| Proiect | Formula | Implementare | Recomandare |
|---|---|---|---|
| MiniKSMonsterEX | corectă | test de apă greșit, mg/L greșit, pauză de releu inexistentă | de folosit **cu testul de apă oprit** sau cu fix-ul din HDT |
| MiniKSMonsterHDT | corectă | test de apă reparat, timp rămas; păstrează `delay()` în ISR | cea mai bună dintre cele trei pe hardware-ul original |
| Silverino | corectă | simplu și verificat; fără test de apă; inversare fixă la 1 min | bun ca modul de numărat separat |

Remedieri simple pentru EX/HDT, dacă le construiești:
1. testul de apă: `strom_wassertest /= shunt;`, ca în HDT;
2. „mg/L”: afișează `ppm`, nu `ppm/5`;
3. mută comutarea releului din ISR în `loop()`, cu pauze reale (de exemplu 100 ms oprit → releu → 100 ms → pornit);
4. citește `masse` cu întreruperile oprite;
5. resetează `filter = 0` la final, sau mai bine renunță la filtru și integrează curentul brut, cu mai multe citiri pe secundă.

Le pot aplica într-o copie a sketch-ului, dacă vrei.
