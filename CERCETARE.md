# Cercetare: generatoare de argint coloidal cu microcontroler

Sursa: fișierele din `D:\Apa argintata` (3 proiecte, 3 PDF-uri), citite pe 20.12.2026.

## 1. Ce e în folder

| Fișier | Ce conține |
|---|---|
| `MiniKSMonsterEX-master.zip` | Proiectul complet SilberMonster: schemă (PDF), cablaj (Sprint-Layout `.lay6` + Gerber), plan de echipare (JPG), sketch Arduino (ATmega328P, OLED, 3 butoane). Fork KSGeraeteSelbstbau, cu 19 commit-uri în urma originalului `SilberMonster-de/MiniKSMonster`. |
| `MiniKSMonsterHDT-0.2.zip`, `-master.zip` | Fork „µ-Silver by HDT”: același hardware, software simplificat, plus timp rămas, opțiune LCD 1602 și ecran care alternează. Cele două arhive sunt identice. Proiectul era „în stadiu incipient”, nepublicat oficial. |
| `silverino-master.zip` | Silverino (2017): Arduino Uno + LCD Keypad Shield + INA219. Doar contorul de ppm. Sursa de tensiune și inversorul de polaritate sunt externe. Are și o descriere de 6 pagini (PDF, germană). |
| `Componente și plăci...pdf` | Pagina de componente silbermonster.de, în română: piese de la Reichelt, cam 80 €, electrozi de argint 999,9, apă bidistilată. Spune: „nu e potrivit pentru începători”. |
| `KSGeraeteSelbstbau_...pdf` | Pagina GitHub a fork-ului EX. Nu aduce informații noi. |
| `Need help with current control...pdf` | Fir de discuții pe forumul Arduino. Singura idee tehnică utilă: boost DC-DC comandat prin PWM până la ~27 V, cu reglaj după curentul măsurat pe un rezistor și o limită de ~1 mA pe inch² de electrod. |

## 2. Principiul: legea lui Faraday

Toate cele trei proiecte calculează argintul **din sarcina electrică trecută prin apă**, nu din măsurători pe apă:

- masa de argint dizolvată la anod: **m = Q · M / (z · F)** = Q · 107,868 / (1 · 96485) = **1,118 mg pe coulomb** (constanta `faktor = 0.001118083` g/C din cod);
- la apă, ppm = mg/L, deci ppm = m[mg] / V[L];
- programul adună curentul în fiecare secundă (Q = Σ I·t) și oprește sursa când masa atinge ținta.

### Timpi calculați

| Apă | Țintă | Argint | Sarcină | la 1 mA | la 3 mA | la 5 mA |
|---|---|---|---|---|---|---|
| 0,25 L | 10 ppm | 2,5 mg | 2,24 C | 37 min | 12 min | 7,5 min |
| 0,5 L | 10 ppm | 5 mg | 4,47 C | 1 h 15 | 25 min | 15 min |
| 0,5 L | 20 ppm | 10 mg | 8,94 C | 2 h 29 | 50 min | 30 min |
| 0,4 L | 50 ppm | 20 mg | 17,9 C | 4 h 58 | 1 h 39 | **59,6 min** |

Ultimul rând se potrivește cu testul autorului Silverino din comentariile codului: „LM317, 5 mA, 0,4 l, 50 ppm → 1 h 00 min 25 s, perfect”. Contorul funcționează corect.

### Ce **nu** spune calculul

- Faraday dă argintul **ieșit din anod** cu randament 100 %. Nu spune cât e sub formă de ioni (Ag⁺) și cât sub formă de particule. Nu ține cont nici de argintul depus pe catod (crusta gri care apare pe electrodul negativ), care se scade din apă.
- Un TDS-metru măsoară conductivitatea, adică practic doar partea ionică, deci nu confirmă valoarea calculată.
- Particulele se pot verifica doar calitativ: efectul Tyndall, cu un fascicul laser care se vede prin lichid. Concentrația reală necesită un laborator (spectrofotometrie UV-Vis sau AAS/ICP).

## 3. Hardware-ul MiniKSMonster (din `schematic.pdf` și planul de echipare)

Am refăcut schema funcțional. Valorile componentelor sunt de pe schemă. Ce scrie „probabil” e dedus din valori, nu e scris explicit.

```
5 V ──PFRA030 (siguranță resetabilă)──┬── ZD 5,1 V (protecție) ── GND
                                       │
          BC327 PNP (comutator, comandat de D9 „START”, activ în 0)
                                       │
               NMA0515DC ×2 (convertoare izolate 5 V → ±15 V, 1 W)
               ieșirile legate în serie → probabil ~60 V
               (pe ieșire e o diodă Zener ZF62 = 62 V, protecție)
                                       │
               LR12N3-G (regulator liniar până la 100 V) cu 115 Ω
               → probabil limitator de curent: 1,2 V / 115 Ω ≈ 10 mA maxim
                                       │
        releu FTR-B4CA (2 contacte inversoare, 4,5 V) = inversor de polaritate
        comandat de D10 „POLW” prin BC337 + 1N4002 (diodă de stingere)
                                       │
                 electrozi de argint în apă
                                       │
        șunt 47 Ω 0,1 % → A1 (curent), protejat cu ZF 4,7 V
        divizor 220 k / 3,3 k → A0 (tensiune, factor 67,76)
        LM336-2,5 → AREF (referință 2,5 V pentru ADC)
```

Restul plăcii: ATmega328P la 16 MHz (bootloader Optiboot, programare cu USBasp), OLED SSD1306 128×64 pe I²C, 3 butoane (D6/D7/D8), buzzer pe D5. A doua placă (`2nd-board`) este pentru suportul electrozilor, cu magneți neodim. Este alimentat la 5 V de pe USB.

**Ideea de bază:** sursa are tensiune mare, ca să pornească în apă distilată, care conduce foarte slab. Curentul e limitat, pentru că pe măsură ce argintul intră în apă, conductivitatea crește și curentul ar crește necontrolat.

## 4. Software: ce face fiecare și ce probleme are

| | MiniKSMonsterEX | MiniKSMonsterHDT | Silverino |
|---|---|---|---|
| Măsurare curent | ADC intern pe șunt 47 Ω, rezoluție ~52 µA, filtru 1:10 | la fel | INA219 pe I²C (16 V / 400 mA) |
| Setări | litri, ppm, două timpi de inversare + prag de curent | litri, ppm, un timp de inversare | ppm 10–200, 0,1–1 L |
| Inversare polaritate | 15 s / 10 s, comutată după prag de curent | 10 s (sau minute) | la 1 min |
| Test apă | da: curent <1,5 mA = OK | da, cu afișare mA | nu |
| Extra | salvare EEPROM, stingere ecran | timp rămas, LCD sau OLED | minimal |

**Probleme găsite în cod** (valabile la toate trei, în grade diferite):

1. **Testul de apă din EX nu poate trece:** compară milivolți pe șunt cu un prag gândit în mA. HDT îl repară.
2. **`delay(500)` în întreruperea de timer** (EX, HDT): în ISR, `delay()` se termină în ~2 ms (verificat pe core-ul Arduino AVR, prin simulare). Pauza de 1 s la inversarea polarității nu există, iar releul comută practic sub tensiune. Sarcina numărată nu e afectată.
3. **Afișajul „mg/L” e greșit.** EX scrie `ppm/5` ca „mg/L”. Pentru apă, ppm = mg/L, deci valoarea afișată e de 5 ori mai mică decât cea reală.
4. **mAh ușor greșit:** factorul 0,27955 față de 1/3,6 = 0,27778, deci +0,6 %. Nu contează în practică.
5. **Silverino:** `current_mA` (float) e scris în `loop()` și citit în ISR fără protecție, iar ecranul LCD e scris din ISR. Merge, dar e fragil.

Analiza completă, cu toate cele 9 probleme: `ANALIZA_SOFTWARE.md`. Traducerea: `traducere/`.

## 5. Parametri practici din surse

Doar ce apare în materialele din folder:
- apă **distilată sau bidistilată**; testul de apă cere sub 1,5 mA la pornire;
- „apă rece” (mesaj în EX înainte de start);
- electrozi de argint 999,9 sau 999,99;
- inversare de polaritate la 10–15 s (EX, HDT) sau la 1 min (Silverino), ca electrozii să se consume uniform și să se curețe de depuneri;
- tensiune: ~27 V pe forum, probabil ~60 V cu limitare de curent la MiniKSMonster;
- densitate de curent: ~1 mA pe inch² (~6,5 cm²) de electrod scufundat (forum).

## 6. Fapte de sănătate și reglementare (pe scurt)

- **SUA:** FDA (1999, 21 CFR 310.548) a stabilit că produsele cu argint coloidal pentru uz intern sau extern **nu sunt recunoscute ca sigure și eficiente** pentru nicio afecțiune.
- **UE:** argintul nu e pe lista mineralelor permise în suplimente alimentare (Directiva 2002/46/CE).
- **Riscul cunoscut** la consum repetat este **argiria**: colorarea gri-albăstruie a pielii, ireversibilă. Argintul mai poate scădea absorbția unor antibiotice și a tiroxinei.
- Însuși site-ul SilberMonster (PDF-ul din folder) scrie că nu oferă diagnostic sau tratament și nu promite vindecare.

Ca proiect de electronică (sursă de curent constant, contor de sarcină, automatizare) e interesant. Folosirea apei rezultate e decizia ta, iar informațiile de mai sus sunt contextul.

## 7. Propunere: versiune cu ESP32-S3

Ai deja ESP32-S3 Nano / DevKitC și știi lanțul de build (PlatformIO). O versiune modernă ar repara problemele de mai sus:

| Bloc | Soluție propusă | De ce |
|---|---|---|
| Sursă | modul boost MT3608 sau XL6009 reglat la ~30 V (sau păstrezi NMA0515DC ×2) | piese ieftine, la îndemână |
| Curent constant | sursă de curent cu amplificator operațional + MOSFET (sau LM334 / LR12 + rezistor), consemn din PWM filtrat sau DAC extern | curent fix 0,5–5 mA, nu doar limitat |
| Măsurare | INA226 (șunt 10 Ω) sau ADS1115 pe șunt | 1 µA rezoluție, independent de ADC-ul ESP32 |
| Polaritate | releu DPDT (ca originalul) sau punte H cu MOSFET | punte H: fără clicuri și fără uzură |
| Interfață | pagină web pe AP propriu (ca la VU-metru) + OLED opțional | setări, grafic curent/tensiune, istoric |
| Siguranță | oprire la curent anormal, la timp maxim, la scurtcircuit între electrozi | atingerea electrozilor = curent mare |
| Opțional | laser + fotodiodă pentru efect Tyndall | indicație calitativă că s-au format particule |

Software: tic de 100 ms dintr-un task dedicat, sarcina numărată doar când sursa e pornită, inversarea polarității fără `delay()`, timp rămas calculat din curentul mediu și jurnal salvat pe flash.

Dacă vrei, pot face schema (pagină gen Fritzing + `.fzz`, ca la VU-metru) și firmware-ul.
