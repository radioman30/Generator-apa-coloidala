# Traducere în română

Conținut:
1. README-urile celor trei proiecte;
2. descrierea proiectului Silverino (`Projektbeschreibung_Silverino.pdf`, 6 pagini);
3. glosarul termenilor germani din cod, de pe ecran și din schemă.

Sketch-ul MiniKSMonsterEX tradus (comentarii și texte de pe ecran) e în `sketch_ro/sketch_ro.ino`. Logica e identică cu originalul. Am verificat: după scoaterea comentariilor și a textelor, codul e același linie cu linie. Numele variabilelor au rămas în germană, ca să se potrivească cu originalul, iar semnificația lor e în glosar. Nu l-am compilat: lipsea biblioteca SSD1306Ascii, dar codul e același cu originalul.

---

## 1. README-uri

### MiniKSMonster (EX)

> **MiniKSMonster**: generator de argint coloidal
> Componente și plăci: https://www.silbermonster.de/bauteile-platinen/
> Componente de la Reichelt: https://bit.ly/35Z2m8e
> Instrucțiuni de construcție: https://www.silbermonster.de/bauanleitung/
> Biblioteca SSD1306Ascii pentru ecrane OLED mici: https://github.com/greiman/SSD1306Ascii
> Bootloader Optiboot pentru Arduino și Atmel AVR: https://github.com/Optiboot/optiboot
>
> Informațiile despre acest proiect au fost întocmite cu cea mai mare grijă. Totuși, erorile nu pot fi excluse complet. Autorii/dezvoltatorii nu își asumă nicio răspundere juridică pentru eventualele erori rămase și urmările lor.
>
> Orice comercializare e permisă doar cu acordul nostru expres!
>
> Cablajul e în formatul Abacom Sprint-Layout. Programul de vizualizare pentru tipărire se găsește aici: http://www.abacom-online.de/updates/Sprint-Layout60_Viewer.exe

### MiniKSMonsterHDT

> **MiniKSMonsterHDT**: generator de argint coloidal
> (Componente, plăci, instrucțiuni: încă necompletate.)
> Biblioteca SSD1306Ascii și bootloader-ul Optiboot: ca mai sus.
>
> MiniKSMonsterHDT (µ-Silver by HDT) e o ramificație a MiniKSMonsterEX, respectiv a MiniKSMonster.
>
> Scopul acestei ramificații e un nou proiect de construit acasă, cu microcontroler, pe http://www.kolloidal-silber.de. Hardware-ul MiniKSMonster-ului original trebuie simplificat, funcțiile software reduse la minimum și, per total, crescute șansele de reușită la construcția proprie.
>
> Proiectul e încă într-un stadiu incipient și de aceea nu e publicat oficial. Când va fi, aici va apărea și un link către instrucțiunile de construcție.
>
> (Același paragraf despre răspundere și comercializare ca la EX.)

### Silverino

> **silverino**: un sketch Arduino pentru comanda unui generator de argint coloidal
> 04.01.2017 PetS: program de test pentru LCD Keypad Shield
> 04.01.2017 PetS: program de test pentru introducerea datelor (ppm 10–200, apă 0,1–1,0 l)

---

## 2. Silverino: descrierea proiectului

*Peter S., 17.01.2017*

Ideea Silverino a venit de la Hans-Dieter Teuteberg, din grupul de Facebook „Kolloidales Silber Geräte Technik”. Trebuia să fie un modul universal care, măsurând sarcina Q (= curent × timp) și folosind legile lui Faraday ale electrolizei, să afișeze dinamic cantitatea de argint produsă și dizolvată, în ppm (părți per milion).

Utilizatorul introduce ppm-ul dorit și cantitatea de apă. Modul măsoară curentul în fiecare secundă cu un senzor, afișează ppm-ul produs până acum pe un LCD cu două rânduri și se oprește la atingerea țintei. Pentru folosire ulterioară, Silverino are 3 ieșiri digitale care pot fi legate după nevoie: o ieșire Start/Stop, una de inversare a polarității la fiecare minut și una de semnal sonor.

### Hardware necesar

Pentru ca realizarea să fie cât mai simplă, rapidă și ieftină, s-au ales module gata făcute din proiectul Arduino:
- 1 × Arduino Uno (https://www.arduino.cc/en/Main/ArduinoBoardUno);
- 1 × LCD Keypad Shield (http://www.robotshop.com/media/files/PDF/wiki-dfr0009.pdf);
- 1 × INA219, pentru măsurarea curentului (https://www.adafruit.com/products/904);
- mărunțișuri: cablu-panglică, baretă cu pini pe un rând și mufa potrivită, mufă cu 6 pini.

### Software necesar

- Mediul de programare Arduino (IDE): https://www.arduino.cc/en/Main/Software. Aici alegi installer-ul de Windows sau varianta potrivită pentru alt sistem de operare.
- Software-ul Silverino propriu-zis: https://github.com/KSGeraeteSelbstbau/silverino. Apeși butonul verde „Clone or Download” din dreapta, apoi „Download zip”.
- Biblioteca Adafruit pentru modulul de curent INA219: https://github.com/adafruit/Adafruit_INA219. Și aici: butonul verde „Clone or Download”, apoi „Download zip”.

**ATENȚIE!** Modulul „ArduinoINA219”, care se poate instala din managerul de biblioteci, **nu** funcționează cu acest software. Folosește descărcarea de mai sus.

### Instalarea și compilarea software-ului

1. IDE-ul Arduino se instalează sub Windows cu dublu-clic. Apoi conectezi Arduino Uno prin cablu USB. Din meniul Instrumente → Placă alegi, dacă e nevoie, Arduino/Genuino Uno, iar în același meniu verifici portul. De obicei apare „portul serial virtual COMx (Arduino/Genuino Uno)”, pe care îl vezi și în Managerul de dispozitive la „Porturi (COM și LPT)”. Unele clone Arduino nu sunt recunoscute, pentru că trebuie instalat întâi driverul.
2. Dezarhivezi biblioteca INA219 descărcată, redenumești folderul în `Adafruit_INA219` și îl copiezi (la mine, pe Win10) aici: `C:\Users\NumeUtilizator\Documents\Arduino\libraries\Adafruit_INA219`. Merge și din meniul Schiță → Include bibliotecă → Adaugă bibliotecă .ZIP. Biblioteca Adafruit INA219 trebuie să apară apoi în listă.
3. Dezarhivezi software-ul Silverino unde vrei (de exemplu pe Desktop) și deschizi fișierul sursă `Desktop\silverino-master\silverino-master\src\silverino.ino` cu dublu-clic.
4. Compilarea și încărcarea programului se fac într-un singur pas: apeși săgeata spre dreapta din bara verde închis. Arduino Uno trebuie să fie conectat.

### Asamblarea hardware-ului (versiune experimentală)

1. Întâi lipești baretele de pini pe LCD Keypad Shield. Un semn, aici alb, ajută la montarea în poziția corectă.
2. Faci cablul de legătură dintre Arduino Uno și modulul de curent INA219. Ce urmează e doar o propunere; se poate și lipi, după preferință.

Se leagă doar 4 pini: magistrala I²C (SDA și SCL) și alimentarea (Vcc și GND). Pinii lui Arduino Uno sunt ocupați de shield, așa că alimentarea se ia de pe baretele lipite pe shield. SDA și SCL nu erau scoase pe shield-ul meu. Am luat 2 pini dintr-o baretă, i-am îndoit la 90°, i-am lipit și i-am pus între shield și Uno.

*(Paginile 3–4: fotografii.)* Pe fotografii se văd mufa I²C cu pinii îndoiți și bareta pentru INA219. Pe conectorul ICSP cu 6 pini, care trece prin shield, sunt disponibili și pinii 11, 12 și 13. Acolo sunt scoase Start/Stop, inversarea polarității și ieșirea audio. Pentru test se pot lega un difuzor piezo și 2 LED-uri cu rezistor în serie.

### Test

După ce asamblezi componentele și încarci programul, poți face un prim test de pornire. Modulul afișează ecranul de start timp de 3 secunde. Apoi setezi ppm-ul dorit cu tastele UP/DOWN. Cu SELECT, cursorul trece la meniul Apă, unde setezi cantitatea tot cu UP/DOWN. La următorul SELECT, Silverino începe măsurarea.

### Folosirea modulului

Modulul de măsurare a curentului se intercalează pe linia de masă (GND). La proiectul „7 III” se taie legătura la pinul 4 al releului și se intercalează acolo. **Modulul trebuie să măsoare înaintea inversorului de polaritate!**

Când se atinge masa țintă, adică ppm-ul dorit, procesul se oprește, iar pinul Start/Stop trece pe LOW. În plus, pe ieșirea audio se generează un semnal sonor.

Stânga sus e afișat timpul scurs, iar sub el ppm-ul produs până acum. În dreapta sus e curentul măsurat în acel moment, iar sub el cantitatea de apă setată, necesară pentru calculul ppm.

### Observații finale

Software-ul e simplu, iar aproape toate variabilele sunt globale, adică vizibile din toate părțile programului. Nu e un stil de programare foarte bun, dar grăbește dezvoltarea și nu strică la un program atât de scurt, care rămâne destul de ușor de urmărit.

Neplăcut e faptul că nu s-a putut măsura direct în rutina de întrerupere. Din ce am cercetat, procesorul nu suportă întreruperi imbricate, iar protocolul I²C folosește sigur o întrerupere proprie. De aceea INA219 măsoară permanent într-o buclă. O dată pe secundă, bucla e întreruptă, ultima valoare măsurată e salvată, iar ppm-ul e calculat și afișat. În practică metoda pare să meargă foarte bine: seriile de măsurători confirmă tabelul de comparație aproape 100 %.

Avem deci un aparat care măsoară sarcina Q și ne afișează cantitatea de argint dorită, în ppm.

Critici constructive, erori găsite și sugestii, vă rog pe Facebook: https://www.facebook.com/peter.schmidt.52831

*„Capitala Republicii Bananelor”, ianuarie 2017 ;-)*

---

## 3. Glosar

### Variabile și funcții din cod (germană → română)

| Germană | Română | Semnificație |
|---|---|---|
| `liter` | litri | cantitatea de apă |
| `polaritaet` | polaritate | starea releului |
| `wassertest` | test apă | testul de conductivitate la pornire |
| `akt_ppm` | ppm actual | |
| `taste` | tastă | butonul apăsat |
| `polwechselzeit1/2` | timp de inversare 1/2 | secunde între inversări |
| `polwechselschwelle` | prag de inversare | curentul (mA) care alege timpul 1 sau 2 |
| `spannung` | tensiune | |
| `strom_mess` | curent măsurat | |
| `strom_wassertest` | curent la testul de apă | |
| `schwellenwert_wassertest` | prag test apă | |
| `shunt` | șunt | rezistorul de măsură, 47 Ω |
| `Q_gesamt` | Q total | sarcina adunată (mC) |
| `Q_messung` | Q măsurat | sarcina din ultima secundă |
| `Q_remain` (HDT) | Q rămas | |
| `faktor` | factor | 1,118 mg/C (Faraday) |
| `schrittweite_adc` | pasul ADC | mV pe treaptă |
| `zielmasse` | masa țintă | |
| `masse` | masa | argintul calculat până acum (g) |
| `intervall` | interval | 1 s |
| `stunde`, `minute`, `sekunde` | oră, minut, secundă | |
| `bildwechsel` (HDT) | schimbare de ecran | |
| `lese_tasten()` | citește tastele | |
| `print_wassermenge()` | afișează cantitatea de apă | |
| `errechne_zielmasse()` | calculează masa țintă | |
| `masse2ppm()` | masă → ppm | |
| `zweiSekunden()` | două secunde | |
| `biep()` | bip | |
| `eingabe_benutzer()` (Silverino) | introducere de la utilizator | |
| `zeile1` | rândul 1 | |

### Texte de pe ecran

| Original | În `sketch_ro.ino` |
|---|---|
| Wassermenge | Cantit. apa |
| Liter | litri |
| KS Staerke (tăria argintului coloidal) | Concentr. |
| Umpolzeit 1 / 2 | Inversare 1 / 2 |
| Schwelle | Prag |
| Sek. | sec. |
| Wassertest | Test apa |
| OK / Mangelhaft | OK / Nu e bun |
| Wasser kalt | Apa rece |
| Start? | Start? |
| KS fertig | AgC gata |

Ecranul OLED folosește un font fără diacritice, de aceea textele sunt fără ă, â, î, ș, ț.

### Termeni din schemă și din documentație

| Germană | Română |
|---|---|
| Kolloidales Silber (KS) | argint coloidal |
| Bauteile und Platinen | componente și plăci |
| Bauanleitung | instrucțiuni de construcție |
| Platinenlayout | cablaj (desen PCB) |
| Bestückungsplan / component scheme | plan de echipare |
| Polwender / Polwechsel | inversor / inversare de polaritate |
| Relais | releu |
| Strommessmodul | modul de măsurare a curentului |
| Stiftleiste / Buchse | baretă cu pini / mufă |
| Flachbandkabel | cablu-panglică |
| einschleifen | a intercala (în serie) |
| Masse | masă (GND) |
| Ladung | sarcină electrică |
| Zielmenge | cantitate țintă |
| Selbstbau | construcție proprie |
