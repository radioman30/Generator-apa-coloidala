# Generator de apă coloidală (argint coloidal) cu Wemos D1 mini

Generator de argint coloidal comandat de un ESP8266. Sursa de ~60 V are curentul limitat, polaritatea se inversează automat, curentul se măsoară cu un INA226, iar generatorul se oprește singur când argintul calculat cu legea lui Faraday atinge concentrația dorită. Se comandă dintr-o pagină web pe propriul punct de acces WiFi.

Proiectul a pornit de la studiul generatoarelor existente (MiniKSMonster, Silverino). Analiza lor și problemele găsite în software sunt documentate aici, iar varianta nouă le repară.

## Conținut

| Folder / fișier | Ce e |
|---|---|
| [`AgGen_D1mini/`](AgGen_D1mini) | **proiectul**: schemă de cablaj interactivă, firmware PlatformIO, listă de componente, punere în funcțiune |
| [`AgGen_D1mini/schema_fritzing.html`](AgGen_D1mini/schema_fritzing.html) | cablajul în stil Fritzing (descarcă fișierul și deschide-l în browser) |
| [`CERCETARE.md`](CERCETARE.md) | principiul (legea lui Faraday, timpi calculați), hardware-ul MiniKSMonster descifrat, comparația proiectelor |
| [`ANALIZA_SOFTWARE.md`](ANALIZA_SOFTWARE.md) | verificarea algoritmului din MiniKSMonsterEX/HDT și Silverino: 9 probleme găsite, între care testul de apă cu unități greșite și `delay()` în întrerupere |
| [`documentatie/DOCUMENTATIE.md`](documentatie/DOCUMENTATIE.md) | documentație despre argint coloidal: OMS, FDA, EFSA, studii independente, NASA, surse din comunitate, plus concluzii pentru AgGen |
| [`originale/`](originale) | proiectele originale studiate, neschimbate: MiniKSMonsterEX (sketch, schemă, cablaje, Gerber), MiniKSMonsterHDT, Silverino (CC BY-NC-SA 3.0, vezi `originale/README.md`) |
| [`traducere/`](traducere) | traduceri în română ale documentației și ale sketch-ului MiniKSMonsterEX (CC BY-NC-SA 3.0, vezi `traducere/LICENTA.md`) |

## Pe scurt

- **Sursa:** 2× Murata NMA0515DC în serie (~60 V, izolată de USB), pornită de un IRLZ44N.
- **Limitarea:** LR12 ca sursă de curent, ~5,5 mA cu 220 Ω.
- **Polaritatea:** releu cu 2 contacte inversoare. Sursa se oprește 0,4 s înainte de fiecare comutare.
- **Măsurarea:** INA226 cu șunt de 4,7 Ω, pas ~0,5 µA; sarcina e adunată la fiecare 100 ms.
- **Oprirea:** la m = Q × 1,118 mg/C = ppm × litri. Mai oprește la supracurent, la lipsă de curent, la timp maxim și dacă se pierde senzorul.
- **Interfața:** pagină web (AP „AgGen”, 192.168.4.1), grafic de curent și tensiune, jurnalul turelor, actualizare prin WiFi, OLED opțional, buton și buzzer.

Stadiu: firmware-ul rulează pe un D1 mini (pagina și setările verificate). Montajul de putere nu a fost construit și testat încă.

## Atenție

- Pe placă sunt **până la ~60 V c.c.** Curentul e limitat, dar nu atinge electrozii cât rulează.
- Concentrația afișată e **calculată** (legea lui Faraday), nu măsurată, și e o limită superioară.
- Argintul coloidal **nu e aprobat ca medicament** (FDA, 21 CFR 310.548) și nu e permis în suplimente alimentare în UE. Consumul repetat poate produce **argirie**, o colorare gri-albăstruie ireversibilă a pielii. Proiectul este un exercițiu de electronică și măsurare, nu un sfat medical.

## Licență

- **Proiectul AgGen** (`AgGen_D1mini/`: schemă, firmware, documentație), `CERCETARE.md` și `ANALIZA_SOFTWARE.md` sunt sub licența **MIT** (`LICENSE`). Oricine le poate folosi, modifica și distribui, inclusiv comercial, cu păstrarea notei de copyright.
- **`originale/` și `traducere/`** sunt lucrări ale altor autori, sau traduceri ale lor, și rămân sub **CC BY-NC-SA 3.0**: cu atribuire, fără folosire comercială.
