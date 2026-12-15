<p align="center"><a href="README.md">🇬🇧 English</a> &nbsp;·&nbsp; <b>🇮🇹 Italiano</b></p>

# PSN-Presepe

Centralina per Arduino Mega 2560 per un presepe modulare a 12 V.

Gestisce un ciclo giorno/notte: **GIORNO → TRAMONTO → CREPUSCOLO → NOTTE → ALBA**. Il ciclo comanda:

- tre strisce RGB analogiche a 12 V: cielo principale, lato tramonto e lato alba;
- due catene WS2811 indirizzabili di stelle che scintillano, STELLE_01 e STELLE_02 (per esempio due zone del cielo);
- 16 relè per motorini, pompe e lampade.

Tutti i parametri della scenografia si possono cambiare con il file `PRESEPE.INI` su una microSD, letto all'accensione.

Questo repository contiene il progetto completo, per entrambe le revisioni della scheda:

- il PCB (KiCad), con gli script che lo generano e lo verificano;
- i file di produzione pronti per un assemblatore chiavi in mano;
- il firmware, con i suoi test;
- la documentazione dei collegamenti per realizzare la centralina su breadboard, senza PCB.

> **Stato.** Il PCB Rev D è stato ordinato a PCBWay con montaggio chiavi in mano (vedi [manufacturing/pcbway-order-2026-10-04](hardware/rev-d/manufacturing/pcbway-order-2026-10-04/README.md)) e le schede montate sono state provate: funziona tutto. La **Rev E** (piccole correzioni più un LED di stato e i punti di misura, stesse dimensioni e morsetti, stesso firmware) è in progettazione in [`hardware/rev-e`](hardware/rev-e); non è ancora stata ordinata. Vedi [Rev E](#rev-e-prossima-revisione).

**Due release della scheda.** Usano lo stesso firmware, lo stesso `PRESEPE.INI` e gli stessi morsetti, quindi il resto di questo README vale per entrambe:

| Release | Cartella | Stato | Da usare per |
|---|---|---|---|
| **Rev D** | [`hardware/rev-d`](hardware/rev-d) | ordinata, montata e provata: funziona | le schede già fatte; riferimento per riordinarla così com'è |
| **Rev E** | [`hardware/rev-e`](hardware/rev-e) | progettata e verificata, non ancora ordinata | il prossimo ordine: impronta del buzzer CEM-1203(42), C1 polarizzato, spaziature 8 mil, LED di stato, punti di misura |

Per caricare il firmware (Mega normale o Mega + WiFi) vedi [Passo passo con l'IDE Arduino](#passo-passo-con-lide-arduino).

![Rev D lato superiore](hardware/rev-d/previews/PSN-Presepe-Mega-RevD-gerber-render-top.png)

## Indice

1. [Struttura del repository](#1-struttura-del-repository)
2. [Come funziona la centralina](#2-come-funziona-la-centralina)
3. [La scheda Rev D](#3-la-scheda-rev-d)
4. [Connettori della scheda (piedinatura dei morsetti)](#4-connettori-della-scheda-piedinatura-dei-morsetti)
5. [Mappa dei pin dell'Arduino Mega](#5-mappa-dei-pin-dellarduino-mega)
6. [Alimentazione, correnti e fusibili](#6-alimentazione-correnti-e-fusibili)
7. [Collegamento dei carichi](#7-collegamento-dei-carichi)
8. [Montaggio su breadboard / prototipo senza PCB](#8-montaggio-su-breadboard--prototipo-senza-pcb)
9. [Firmware](#9-firmware)
10. [Configurazione da microSD (PRESEPE.INI)](#10-configurazione-da-microsd-presepeini)
11. [Regole di progetto del PCB e verifiche](#11-regole-di-progetto-del-pcb-e-verifiche)
12. [Ordinare la scheda](#12-ordinare-la-scheda)
13. [Ricostruire tutto](#13-ricostruire-tutto)
14. [Limiti noti e punti aperti](#14-limiti-noti-e-punti-aperti)
15. [Sicurezza](#15-sicurezza)
16. [Storia delle revisioni](#16-storia-delle-revisioni)

---

## 1. Struttura del repository

```
build.sh                        ricostruzione + verifica di tutte le revisioni del PCB e del firmware con un solo comando
hardware/
  rev-d/                        Rev D, la scheda ordinata a PCBWay (congelata; si ricostruisce con Gerber identici)
    build.sh                    ricostruzione + verifica di questa sola revisione
    build/
      scripts/                  generatore del PCB, collegamento al router, DRC, verifiche indipendenti, esportazioni
      data/                     netlist/pad di riferimento e sessione di sbroglio salvata (routing.ses)
      lib/PSN_RevD.pretty/      footprint personalizzati (shield Arduino Mega, foro di attrezzaggio JLC)
    kicad/                      progetto KiCad 7: scheda, regole, schema (+PDF), libreria locale dei footprint
    manufacturing/              Gerber, mappe di foratura, BOM, file di posizionamento, istruzioni di montaggio, stampa 1:1
      pcbway-order-2026-10-04/  copia CONGELATA dei file inviati davvero a PCBWay (+ SHA256SUMS, note dell'ordine)
    previews/                   immagini della scheda (strati KiCad e rendering fotografico dei Gerber)
    reports/                    DRC, verifiche indipendenti di scheda e Gerber, parità schema/PCB, controllo footprint
  rev-e/                        Rev E, la prossima revisione (stessa struttura di rev-d; non ancora ordinata)
firmware/
  PSN-Presepe/                  tutto il firmware in un solo sketch (PSN-Presepe.ino), PRESEPE.INI di esempio, HEX compilato, flasher Windows
  PSN-Presepe-WiFi/             firmware dell'ESP8266 di una scheda "Mega + WiFi R3" (pagine web, OTA), BIN compilato
  web/                          pannello.html, il pannello di controllo servito dall'ESP8266
  tools/                        fw_compile.sh, esp_compile.sh, flash.sh (Linux/macOS), build_web.py, embed_ini.py, run_tests.sh, test sul PC
    e2e/                        test end-to-end: codice di collegamento del Mega + sketch ESP veri su una seriale simulata con perdite
simulation/                     simulazione Wokwi del cablaggio Rev D (diagramma, chip RGB personalizzato, script del pacchetto)
simulation_web/                 simulatore nel browser del ciclo luci di PRESEPE.INI (apri index.html)
demo/                           le pagine web del WiFi con una scheda simulata, per provarle senza hardware (generate)
.github/workflows/firmware.yml  CI: test sul PC + compilazione dei due firmware
```

Tutto il contenuto di `hardware/rev-d/kicad/`, `manufacturing/` (tranne la cartella congelata dell'ordine), `previews/` e `reports/` è generato da `hardware/rev-d/build.sh`. Modifica gli script, non i file generati (vedi [sezione 13](#13-ricostruire-tutto)).

## 2. Come funziona la centralina

| Elemento | Hardware | Comportamento |
|---|---|---|
| **CIELO** | striscia RGB 12 V ad anodo comune, 3 canali MOSFET PWM | Luce diurna calda, bianco pieno a metà giornata, si spegne di notte, bagliore caldo all'alba |
| **TRAMONTO** (sinistra) | striscia RGB 12 V, 3 canali PWM | Quasi bianca col cielo durante il giorno; ondata rossa (solo canale R) durante il tramonto; spenta nelle altre fasi |
| **ALBA** (destra) | striscia RGB 12 V, 3 canali PWM | Quasi bianca col cielo durante il giorno; ondata rossa (solo canale R) durante l'alba; spenta nelle altre fasi |
| **STELLE_01** | catena WS2811 12 V su D5 (50 pixel di default) | Stelle casuali che compaiono al crepuscolo, scintillano una per una di notte e svaniscono all'alba |
| **STELLE_02** | catena WS2811 12 V su D8 (50 pixel di default) | Come STELLE_01, con i suoi valori: una seconda zona del cielo |
| **Relè 1–16** | Omron G5Q-1, contatti puliti COM/NO/NC | Si accendono e spengono in punti programmabili di ogni fase |
| **Comandi** | pulsanti START/STOP, AVANTI (NEXT), TEST, potenziometro velocità | Pausa/ripresa, avvio e STOP, test delle uscite, scelta di 1 fra 3 durate del ciclo |
| **OLED** | SSD1306 0,96" 128×64 I2C | Fase, avanzamento, durata del ciclo, stato SD, passi di test (opzionale) |
| **Buzzer** | buzzer passivo piezo o magnetico | Bip dei tasti e melodia all'avvio (opzionale) |
| **microSD** | slot push-push sul bordo della scheda | `PRESEPE.INI` con tutti i parametri; senza scheda si usano i valori di default |

Inizio delle fasi di default, in % del ciclo: TRAMONTO 51,28 %, CREPUSCOLO 66,67 %, NOTTE 74,36 %, ALBA 87,18 %. ALBA finisce al 100 %, dove riparte il GIORNO successivo.

Durate del ciclo di default: 39, 117 o 195 secondi, scelte col potenziometro. Con 195 s: GIORNO 100 s, TRAMONTO 30 s, CREPUSCOLO 15 s, NOTTE 25 s, ALBA 25 s.

## 3. La scheda Rev D

- 300 × 180 mm, 2 strati, FR-4 1,6 mm, **rame 2 oz**, HASL, via coperte dal solder mask.
- La scheda è uno shield: si innesta su un **Arduino Mega 2560 R3**, che sta sotto. Gli header della Mega sono montati sul lato inferiore.
- Tutti i collegamenti esterni passano da **morsetti a vite passo 5,08 mm** sui bordi.
- Un solo ingresso a **12 V**. La Mega è alimentata tramite VIN, e la microSD ha un suo regolatore a 3,3 V.

| Blocco | Componenti |
|---|---|
| Ingresso 12 V | J1, condensatore di filtro C1 470 µF |
| Driver RGB | 9 MOSFET logic-level IRLZ44N (Q1–Q9), ognuno con resistenza di gate da 100 Ω e pull-down da 100 kΩ, commutazione sul lato negativo |
| Driver dei relè | 2 × ULN2803A (U1, U2) con diodi di ricircolo interni (pin COM a +12 V), 16 × Omron G5Q-1 DC12 |
| Uscite relè | JR1–JR16, 3 poli COM / NO / NC, zona isolata per 230 V AC (vedi [sezione 11](#11-regole-di-progetto-del-pcb-e-verifiche)) |
| microSD | Hirose DM3AT-SF-PEJM5 push-push con rilevamento scheda, regolatore AMS1117-3.3 da +12 V, traslatore di livello 74LVC125A per SCK/MOSI/CS, pull-up da 10 kΩ |
| Buzzer | BZ1 (passivo, passo 7,6 mm) tramite 220 Ω da D6 |
| Comandi / OLED / potenziometro | Solo morsetti; i componenti stanno fuori dalla scheda |

| Lato superiore (rame + serigrafia) | Lato inferiore (rame + serigrafia) |
|---|---|
| ![sopra](hardware/rev-d/previews/PSN-Presepe-Mega-RevD-top.png) | ![sotto](hardware/rev-d/previews/PSN-Presepe-Mega-RevD-bottom.png) |

Disegno di montaggio: [previews/PSN-Presepe-Mega-RevD-assembly.png](hardware/rev-d/previews/PSN-Presepe-Mega-RevD-assembly.png). Schema: [kicad/PSN-Presepe-Mega-RevD-schematic.pdf](hardware/rev-d/kicad/PSN-Presepe-Mega-RevD-schematic.pdf). Lo schema è generato dalla scheda e usa etichette di rete globali, quindi va letto insieme alle tabelle qui sotto.

### Rev E (prossima revisione)

La Rev E mantiene contorno, morsetti, posizione dei componenti e pin della Rev D, quindi lo stesso firmware va su entrambe. File: [`hardware/rev-e`](hardware/rev-e) (`kicad/`, `manufacturing/`, `previews/`, `reports/`, ricostruiti da `hardware/rev-e/build.sh`). Stato: progettata e verificata con gli stessi controlli automatici della Rev D, **non ancora ordinata**.

| Modifica | Perché |
|---|---|
| Impronta di BZ1 con passo **6,5 mm** (impronta locale `Buzzer_12x9.5RM6.5`) | adatta al buzzer che usa PCBWay, Same Sky CEM-1203(42); sulla Rev D hanno dovuto piegarne i piedini |
| C1 su impronta **polarizzata** (`CP_Radial_D10.0mm_P5.00mm`: piazzola + quadrata, "+" in serigrafia) | la Rev D aveva due piazzole tonde uguali |
| Distanza minima tra le piste **0,22 mm** (regola Rev D 0,20 mm, misurata 0,202 mm) | PCBWay chiede 8 mil (0,2032 mm) con rame da 2 oz |
| **LED di stato** D1 (verde, 3 mm) con RLED 1 kΩ (0805) sul pin D13 della Mega, in alto a sinistra accanto alla microSD | mostra a colpo d'occhio se la centralina è in marcia, in pausa, in TEST o in STOP (vedi [Funzionamento](#funzionamento)) |
| **Punti di misura** TP1–TP5 in fila: +12V, GND, +5V, GND, +3V3 (piazzole metallizzate da 2 mm, nessun componente) | misurare le alimentazioni con il tester senza cercare un piedino; se il puntale scivola può solo cortocircuitare un'alimentazione con GND, mai i 12 V sui 5 V |
| Nessuna via sopra la presa USB-B della Mega (area vietata nella scheda, usata dal router e dal DRC di KiCad) | sulla Rev D era solo controllato dopo |
| Morsetti delle stelle chiamati **J_STELLE_01** / **J_STELLE_02** (serigrafia STELLE_01 / STELLE_02, piste `D5_STELLE_01_DATA` / `D8_STELLE_02_DATA`) | il firmware comanda due catene di stelle uguali; la Rev D dice ancora STELLE / CASETTE |

Lo sbroglio è nuovo (Freerouting) ed è salvato in `hardware/rev-e/build/data/routing.ses`, così la ricostruzione è riproducibile. Prima di ordinare, stampa il PDF 1:1 e verifica sopra buzzer, C1 e LED veri ([Prima di ordinare una nuova revisione](#prima-di-ordinare-una-nuova-revisione)).

## 4. Connettori della scheda (piedinatura dei morsetti)

Il pin 1 è la piazzola quadrata. La funzione di ogni pin è stampata anche sulla serigrafia accanto a ogni morsetto.

### Bordo inferiore, da sinistra a destra

| Morsetto | Pin 1 | Pin 2 | Pin 3 | Pin 4 | Uso |
|---|---|---|---|---|---|
| **J1** POWER 12V | +12 V | GND | | | Ingresso alimentatore |
| **J_OLED** | +5 V (Mega) | GND | SDA (D20) | SCL (D21) | Display OLED |
| **J_START** | D22 | GND | | | Pulsante START/STOP (normalmente aperto) |
| **J_NEXT** | D23 | GND | | | Pulsante AVANTI (normalmente aperto) |
| **J_TEST** | D24 | GND | | | Pulsante TEST (normalmente aperto) |
| **J_POT** | +5 V (Mega) | A0 (cursore) | GND | | Potenziometro esterno lineare da 10 kΩ |
| **J_CIELO** | +12 V | R− | G− | B− | Striscia RGB del cielo (anodo comune) |
| **J_TRAMONTO** | +12 V | R− | G− | B− | Striscia RGB del tramonto |
| **J_ALBA** | +12 V | R− | G− | B− | Striscia RGB dell'alba |
| **J_STELLE** (Rev D) / **J_STELLE_01** (Rev E) | +12 V | GND | DATA (D5) | | Catena WS2811 STELLE_01 |
| **J_CASETTE** (Rev D) / **J_STELLE_02** (Rev E) | +12 V | GND | DATA (D8) | | Catena WS2811 STELLE_02 (sulla Rev D la serigrafia dice ancora CASETTE) |

### Bordi superiore e destro (zona relè)

| Morsetto | Pin 1 | Pin 2 | Pin 3 |
|---|---|---|---|
| **JR1 … JR16** | COM | NO (chiuso a relè acceso) | NC (chiuso a relè spento) |

JR1–JR8 stanno lungo il bordo superiore e JR9–JR16 lungo il bordo destro. Il relè *n* è comandato dal pin D(24+*n*) della Mega: relè 1 = D25 … relè 16 = D40.

**La microSD (J_SD)** è sul bordo superiore, a x ≈ 95 mm. La scheda si inserisce dal bordo e, una volta dentro, sporge di circa 4–5 mm: in una scatola serve una fessura in quel punto.

## 5. Mappa dei pin dell'Arduino Mega

| Pin Mega | Funzione | Note |
|---|---|---|
| D2, D3, D4 | CIELO R, G, B (PWM) | Q1–Q3. D4 usa il Timer0, quindi solo PWM a 8 bit |
| D5 | Dati WS2811 STELLE_01 | |
| D6 | Buzzer | tramite RBZ1 da 220 Ω |
| D7, D11, D12 | TRAMONTO R, G, B (PWM) | Q4–Q6, timer a 16 bit |
| D8 | Dati WS2811 STELLE_02 | |
| D20 / D21 | I2C SDA / SCL | OLED all'indirizzo 0x3C |
| D22, D23, D24 | START, AVANTI, TEST | `INPUT_PULLUP`; il pulsante chiude il pin verso GND |
| D25 … D40 | Relè 1 … 16 | HIGH = relè acceso (tramite ULN2803A) |
| D44, D45, D46 | ALBA R, G, B (PWM) | Q7–Q9, timer a 16 bit |
| D49 | Rilevamento microSD | LOW = scheda inserita (mostrato solo nel log seriale) |
| D50 / D51 / D52 / D53 | microSD MISO / MOSI / SCK / CS | SPI hardware |
| A0 | Potenziometro velocità | |
| VIN | +12 V dalla scheda | la Mega è alimentata dallo shield |
| 5V | solo verso J_OLED / J_POT | |

| D13 | LED di stato | Rev E: LED verde D1 tramite RLED 1 kΩ. Rev D: solo il LED "L" della Mega (sotto lo shield) |
| D14 / D15 | Serial3 TX3 / RX3 | collegamento con l'ESP8266 di una scheda "Mega + WiFi R3" (nessuna pista sul PCB) |

Pin liberi: D9, D10, D16–D19, D41–D43, D47, D48, A1–A15. D9 e D10 possono fare anche PWM.

## 6. Alimentazione, correnti e fusibili

- **Alimentatore:** un unico alimentatore switching a 12 V DC. Va dimensionato sulla somma di:
  - strisce RGB al bianco pieno;
  - catene WS2811 (fino a circa 0,7 W per pixel al bianco pieno per le comuni stringhe WS2811 a 12 V; verifica le tue);
  - bobine dei relè (tutti e 16 accesi: meno di 0,6 A);
  - Mega con OLED (circa 0,1 A).
- **Fusibile** sull'uscita a 12 V dell'alimentatore: **non più di 8 A**. Le piste principali +12 V / GND da 3 mm, 2 oz, portano circa 9 A con 10 °C di riscaldamento.
- **Canali RGB:** ogni canale colore è una pista da 1,5 mm, 2 oz, attraverso un IRLZ44N. Tieni ogni canale entro **4 A**. Una tipica striscia RGB 5050 da 1 m assorbe circa 0,4 A per colore.
- **Contatti dei relè:** contatto NO 10 A / 250 V AC su carico resistivo, contatto NC solo 3 A / 250 V AC (dati Omron G5Q-1). I carichi pesanti vanno su COM–NO. Le piste dei contatti sono doppie, una per strato (2 mm, 2 oz ciascuna), quindi il limite è il relè e non il rame.
  - Motori e altri carichi induttivi hanno un picco di corrente all'accensione: tieni un buon margine.
  - Carichi in corrente continua oltre circa 30 V sono sconsigliati, perché in DC questi contatti faticano a spegnere l'arco.
- **Carichi di segnale:** il G5Q-1 ha contatti di potenza in lega d'argento, fatti per commutare ampere. Correnti molto piccole, come gli ingressi logici (pochi mA), non vengono commutate in modo affidabile. Per quelle usa un relè di segnale con contatti dorati; il carico minimo è nel datasheet Omron.
- **Alimentazione della Mega:** la Mega riduce i 12 V di VIN a 5 V. Quei 5 V alimentano solo OLED e potenziometro, quindi il suo regolatore resta freddo. **Non collegare mai i +12 V al pin 5V della Mega o a un qualsiasi pin di I/O.**
- **USB e 12 V insieme vanno bene:** la Mega sceglie da sola la sorgente di alimentazione. Con la sola USB funzionano Mega, OLED e potenziometro. Relè, strisce e microSD restano senza alimentazione, perché dipendono dai 12 V.

## 7. Collegamento dei carichi

### Strisce RGB analogiche (CIELO / TRAMONTO / ALBA)

Le strisce sono **ad anodo comune** (+12 V in comune). La scheda commuta i ritorni negativi di R, G e B.

```
J_CIELO pin 1 (+12 V) ──► striscia +12V (comune)
J_CIELO pin 2 (R−)    ──► striscia R
J_CIELO pin 3 (G−)    ──► striscia G
J_CIELO pin 4 (B−)    ──► striscia B
```

Non collegare R/G/B di una striscia direttamente a +12 V o a GND.

### Catene WS2811 (STELLE_01 / STELLE_02)

```
J_STELLE_01 pin 1 (+12 V) ──► catena +12V
J_STELLE_01 pin 2 (GND)   ──► catena GND
J_STELLE_01 pin 3 (DATA)  ──[330 Ω, consigliata, all'ingresso della catena]──► catena DIN
```

J_STELLE_02 si collega allo stesso modo. Sulla scheda Rev D i due morsetti si chiamano STELLE e CASETTE.

Sulla scheda non c'è una resistenza in serie al segnale DATA. Metti una resistenza da 330–470 Ω nel filo dati, vicino al primo pixel; conta soprattutto con fili lunghi.

Per catene lunghe porta i +12 V anche all'altra estremità. Il numero di pixel si imposta con `[STELLE_01] numero` e `[STELLE_02] numero`, fino a 100 per catena; 0 lascia la catena inutilizzata.

### Relè (contatti puliti)

Ogni relè è un contatto in scambio indipendente, quindi ogni relè può commutare un circuito diverso. Per esempio, il relè 1 può commutare 230 V AC mentre il relè 2 comanda una pompa a 12 V.

All'interno dello stesso relè, COM, NO e NC devono appartenere allo **stesso** circuito.

Esempio: un motorino a 230 V AC sul relè 1.

```
Rete L (fase, marrone)       ──► JR1 pin 1 COM
JR1 pin 2 NO                 ──► motorino, filo 1
Rete N (neutro, blu)         ──► motorino, filo 2     (non passa dalla scheda)
Rete PE (terra, giallo-verde) ─► terra del motorino, se c'è (non passa dalla scheda)
```

Se l'Arduino si resetta o fa cose strane quando un motore si spegne, metti un soppressore RC in parallelo al motore: 100 Ω + 100 nF, di classe X2 per 250 V AC.

### Pulsanti, potenziometro, OLED

- **Pulsanti:** pulsanti normalmente aperti fra il pin Dxx di ogni morsetto e il GND accanto. Non servono resistenze.
- **Potenziometro:** 10 kΩ lineare (B10K). Un estremo al pin 1 (+5 V), il cursore al pin 2 (A0), l'altro estremo al pin 3 (GND). Se la manopola funziona "al contrario", imposta `[CICLO] pot_invertito`.
- **OLED:** modulo SSD1306 128×64 I2C all'indirizzo 0x3C, collegato 5 V / GND / SDA / SCL.
  - L'ordine dei pin cambia da modulo a modulo: alcuni sono VCC-GND-SCL-SDA, altri GND-VCC-SCL-SDA. Controlla le scritte stampate sul tuo.
  - Tieni il cavo I2C sotto circa 1 m.

## 8. Montaggio su breadboard / prototipo senza PCB

Ogni blocco del PCB si può rifare su breadboard o millefori usando gli stessi pin della Mega, così lo stesso firmware funziona senza modifiche. Regole comuni:

- Un alimentatore a 12 V per i carichi.
- La Mega si alimenta dall'USB o dai 12 V su VIN.
- **Il GND dell'Arduino e lo 0 V dell'alimentatore a 12 V vanno collegati insieme.** La massa comune serve ai dati delle WS2811 e ai gate dei MOSFET.

### 8.1 Un canale colore RGB (da ripetere 9 volte)

Pin: D2/D3/D4 per CIELO, D7/D11/D12 per TRAMONTO, D44/D45/D46 per ALBA.

```
Mega Dx ──[100 Ω]──┬──► Gate   IRLZ44N  (piedinatura TO-220: G - D - S, visto di fronte)
                   │
                [100 kΩ]
                   │
GND ───────────────┴──► Source
Drain ───────────────► filo colore della striscia (R−, G− o B−)
+12 V ───────────────► +12V comune della striscia
```

In alternativa puoi usare moduli MOSFET già pronti. Se un modulo è attivo basso, imposta `[COLORI] pwm_invertito = 1`.

### 8.2 Relè

Sul PCB un ULN2803A assorbe la corrente delle bobine, e i suoi diodi interni assorbono il picco di tensione quando la bobina si spegne:

```
Mega D25..D32 ──► ULN2803A #1 ingressi 1..8 (pin 1..8)     Mega D33..D40 ──► ULN2803A #2 ingressi 1..8
ULN2803A pin 9 = GND, pin 10 (COM) = +12 V
ULN2803A uscita n (pin 19-n) ──► bobina relè −        bobina relè + ──► +12 V
```

Con moduli relè del commercio da 4 o 8 canali, collega IN1…IN16 a D25…D40. La maggior parte di questi moduli è **attiva bassa**: imposta `[RELE] logica = bassa` in `PRESEPE.INI`. Alimenta le bobine dei moduli con un alimentatore adatto, non dal pin 5 V della Mega.

### 8.3 Catene WS2811

```
Mega D5 ──[330 Ω]──► STELLE_01 DIN     Mega D8 ──[330 Ω]──► STELLE_02 DIN
alimentatore 12 V + / 0 V ──► catena +12V / GND, con lo 0 V in comune col GND dell'Arduino
```

### 8.4 Comandi, OLED, buzzer

```
D22 ──[START]── GND      D23 ──[AVANTI]── GND      D24 ──[TEST]── GND
+5V ── estremo pot   A0 ── cursore pot   GND ── altro estremo pot
OLED: VCC → 5V, GND → GND, SDA → D20, SCL → D21
D6 ──[220 Ω]──► buzzer passivo + ; buzzer − ──► GND     (opzionale)
```

### 8.5 microSD

Usa un normale modulo "microSD card adapter" a 5 V, del tipo con regolatore a 3,3 V e traslatore di livello. Una basetta solo a 3,3 V senza traslatore si danneggia.

```
modulo VCC → 5V    GND → GND    MISO → D50    MOSI → D51    SCK → D52    CS → D53
```

Il rilevamento scheda (D49) è opzionale: se il modulo non ha il pin CD, lascia D49 scollegato. Il firmware usa CD solo per il log seriale e decide se la scheda c'è provando a leggerla.

## 9. Firmware

Sorgente: **un solo file**, `firmware/PSN-Presepe/PSN-Presepe.ino` (commenti in italiano). Destinazione: Arduino Mega 2560. Lo stesso file si compila con l'IDE Arduino, con `arduino-cli` e in Wokwi. Il lettore di `PRESEPE.INI` sta fra i marcatori `// ==== CONFIG BEGIN ====` e `// ==== CONFIG END ====`; `firmware/tools/run_tests.sh` estrae quel blocco e lo verifica sul PC.

Librerie: Adafruit NeoPixel, Adafruit GFX, Adafruit SSD1306 (con Adafruit BusIO), Arduino SD; SPI e Wire sono incluse nel core. Versioni usate per l'HEX attuale:

| Libreria | Versione |
|---|---|
| NeoPixel | 1.15.5 |
| GFX | 1.12.6 |
| SSD1306 | 2.5.17 |
| BusIO | 1.17.4 |
| SD | 1.3.0 |

Occupazione: 95,7 kB di flash (37 %, di cui 17,6 kB sono il `PRESEPE.INI` predefinito incorporato), 5,2 kB di RAM statica. Restano circa 3,0 kB per heap e stack; il buffer dell'OLED (1 kB) e quelli dei LED (3 byte per pixel) sono allocati in esecuzione, dopo di che restano liberi circa 1,7 kB.

### Compilazione

- **IDE Arduino:** apri `firmware/PSN-Presepe/PSN-Presepe.ino`, scegli *Arduino Mega or Mega 2560*, poi Carica.
- **Riga di comando:**

  ```sh
  arduino-cli core install arduino:avr
  arduino-cli lib install "Adafruit NeoPixel" "Adafruit GFX Library" "Adafruit SSD1306" "SD"
  firmware/tools/fw_compile.sh                       # -> firmware/PSN-Presepe/build/PSN-Presepe.ino.hex
  firmware/tools/esp_compile.sh                      # firmware dell'ESP8266 (serve il pacchetto esp8266, vedi WiFi sotto)
  firmware/tools/run_tests.sh                        # lettura di PRESEPE.INI, modalità colore, collegamento WiFi, test end-to-end ESP <-> Mega
  ```

Lo sketch dichiara i suoi prototipi esplicitamente, quindi non dipende dalla generazione automatica dei prototipi dell'IDE.

### Caricare l'HEX già compilato

- **Windows:** metti `PSN-Presepe.ino.hex` e `flash-windows.bat` nella stessa cartella ed esegui il BAT. Al primo avvio scarica arduino-cli e trova da solo una Mega originale; con una compatibile CH340 (WeMos e altre) chiede la porta COM.
- **Linux / macOS:** `firmware/tools/flash.sh [porta]`.

Carica il firmware con l'alimentazione a 12 V spenta: durante il caricamento le uscite cambiano stato, e senza 12 V nessun relè può scattare. La Mega può restare innestata sulla scheda, a patto che la spina USB entri ([sezione 14](#14-limiti-noti-e-punti-aperti)).

### Passo passo con l'IDE Arduino

Lo stesso firmware va su entrambe le revisioni della scheda (Rev D e Rev E) e su entrambe le centraline:

- **Arduino Mega 2560** (originale o compatibile): solo il firmware del Mega, parti A e B.
- **"Mega + WiFi R3"** (WeMos / RobotDyn, ATmega2560 + ESP8266 sulla stessa basetta, chip USB CH340): entrambi i firmware, parti A e C.

Scarica il repository (*Code → Download ZIP* su GitHub) ed estrailo in una **cartella nuova e vuota**. Una vecchia cartella dello sketch con file rimasti (per esempio un vecchio `PresepeConfig.cpp`) fa fallire la compilazione con errori *multiple definition*.

**A. Una volta sola: IDE Arduino, librerie, pacchetto ESP8266**

1. Installa l'IDE Arduino 2.x da arduino.cc.
2. *Strumenti → Gestisci librerie*: installa **Adafruit NeoPixel**, **Adafruit GFX Library**, **Adafruit SSD1306** (rispondi *Installa tutto* per aggiungere Adafruit BusIO) e controlla che **SD** (di Arduino) sia installata.
3. Solo per la scheda WiFi: *File → Impostazioni → URL aggiuntive per il Gestore schede*, aggiungi `https://arduino.esp8266.com/stable/package_esp8266com_index.json`; poi *Strumenti → Scheda → Gestore schede*, installa **esp8266** (di ESP8266 Community) versione **3.1.2**.
4. Le schede compatibili con chip USB CH340 (la WeMos e molte Mega) su Windows vogliono il driver CH340: la scheda deve comparire in *Gestione dispositivi → Porte* come "USB-SERIAL CH340 (COMx)".

**B. Arduino Mega 2560**

1. Collega la Mega via USB. Se è già sullo shield, spegni l'alimentatore a 12 V.
2. Apri `firmware/PSN-Presepe/PSN-Presepe.ino`. Deve comparire una sola scheda.
3. *Strumenti → Scheda → Arduino AVR Boards → Arduino Mega or Mega 2560*, *Processore: ATmega2560*, *Porta*: la COM della Mega.
4. **Carica**. L'IDE indica circa 88 kB (34 %) di memoria programma.
5. Controllo: il *Monitor seriale* a **115200 baud** stampa la configurazione all'avvio.

**C. Scheda "Mega + WiFi R3" (due firmware)**

Con la scheda montata i DIP switch restano sotto lo shield: fai C1–C3 con la scheda fuori dallo shield, alimentata solo dall'USB, e **scollega sempre l'USB prima di spostare un DIP**.

*C1 – firmware del Mega*
1. DIP **3 e 4 su ON**, tutti gli altri su OFF. Collega l'USB.
2. Come nella parte B: apri `PSN-Presepe.ino`, scheda *Arduino Mega or Mega 2560*, la COM del CH340, **Carica**.

*C2 – firmware dell'ESP8266*
1. Scollega l'USB. DIP **5, 6 e 7 su ON**, tutti gli altri su OFF (il DIP 7 mette l'ESP8266 in modo programmazione). Collega l'USB.
2. Apri `firmware/PSN-Presepe-WiFi/PSN-Presepe-WiFi.ino`. Compaiono due schede: lo sketch e `pagine_web.h` (le pagine web, generate; deve restare nella stessa cartella).
3. *Strumenti*: **Scheda: Generic ESP8266 Module**, **Flash Size: 4MB (FS:1MB OTA:~1019KB)**, **lwIP Variant: v2 Higher Bandwidth** (pacchetti e buffer TCP più grandi: pagine e file INI arrivano molto più in fretta che con il predefinito *v2 Lower Memory*), **Upload Speed: 115200**, *Porta*: la stessa COM. Le altre voci lasciale come sono.
4. **Carica**. La prima compilazione dura qualche minuto; poi "Connecting…", "Writing at … (100 %)" e "Hard resetting via RTS pin…". Se compare *Failed to connect to ESP8266*, scollega e ricollega l'USB con i DIP 5, 6, 7 ancora su ON e carica di nuovo.
5. Controllo: scollega l'USB, metti il DIP 7 su OFF (5 e 6 restano su ON), ricollega, *Monitor seriale* a 115200: una riga `@HELLO*B4` ogni 2 s vuol dire che il firmware dell'ESP gira e sta chiamando il Mega.

*C3 – impostazione definitiva e montaggio*
1. Scollega l'USB. DIP **1, 2, 3 e 4 su ON**, 5–8 su OFF. Selettore della seriale accanto ai DIP su **RXD3 / TXD3**.
2. Ricontrolla DIP e selettore, poi monta la scheda sullo shield; verifica che sotto niente tocchi il modulo ESP o i DIP.

*C4 – prima prova, senza rete di casa*
1. Metti nello shield una microSD **vuota** formattata FAT32 e accendi con il 12 V: il display mostra **PRESEPE.INI CREATO**. Spegni.
2. Sul PC apri `PRESEPE.INI`, metti `[WIFI] abilitato = 2` (access point), salva, rimetti la microSD e accendi.
3. Durante il ciclo premi **TEST**: la prima schermata mostra `WI-FI ACCESS POINT`, `rete Presepe`, `IP: 192.168.4.1`.
4. Dal telefono collegati alla rete WiFi **Presepe** (password `presepe2026`; se il telefono avvisa che non c'è Internet, resta collegato) e apri **http://192.168.4.1/**, utente **admin**, password **presepe2026**.
5. Poi scegli il modo definitivo in `[WIFI]` (1 = rete di casa con `ssid` e `password`, 3 = rete di casa con l'access point di riserva) e cambia le password di `[AUTENTICAZIONE]` e `[ACCESS_POINT]`.

**Aggiornamenti successivi (senza togliere la scheda):**
- **Mega:** con l'impostazione normale (DIP 1–4 su ON) l'USB arriva al Mega: carica come nella parte B.
- **ESP8266:** via WiFi. Il PC deve essere sulla stessa rete del presepe (in modo access point: collegato alla rete del presepe). In *Strumenti → Porta* scegli la porta di rete **presepe** invece della COM e carica; l'IDE chiede la password di `[AUTENTICAZIONE]`. Senza la porta di rete: `python espota.py -i <IP> -p 8266 -a <password> -f PSN-Presepe-WiFi.ino.bin` (`espota.py` è nella cartella `tools` del pacchetto esp8266 installato). Solo se un firmware dell'ESP non riparte più la scheda va tolta per passare dall'USB (DIP 5, 6, 7). Per sapere quale firmware ESP c'è sulla scheda guarda in fondo al pannello: `Firmware ESP 039, compilato il …` indica data e ora della compilazione.

### Funzionamento

**Avvio:**
1. Carica i valori di default.
2. Legge `/PRESEPE.INI` dalla microSD, oppure `/PRESEPE.TXT` se il primo manca. Se un salvataggio dalla pagina web è stato interrotto da una mancanza di corrente mentre il file nuovo veniva copiato, prima completa quella copia. Se sulla scheda non c'è nessuno dei due file, ci scrive il `PRESEPE.INI` di esempio (valori predefiniti e spiegazioni) e usa quello.
3. Mostra sull'OLED la schermata iniziale "by Vanni 039" per 3 s, sempre (anche con `fastboot = 1`). Premendo TEST in questi 3 s si entra nella modalità colore: l'autotest viene saltato e il ciclo parte quando si esce dalla modalità colore.
4. Mostra lo stato della SD (con `fastboot = 1` solo se `PRESEPE.INI` contiene errori o è appena stato creato):

   | Messaggio OLED | Significato |
   |---|---|
   | `PRESEPE.INI OK` (o `PRESEPE.TXT OK`) | file letto, nessun errore |
   | `INI CON ERRORI` | file letto con errori; indica quanti sono e la prima riga sbagliata |
   | `PRESEPE.INI CREATO` | scheda presente senza file: il file di esempio è appena stato scritto (resta 4 s, anche con `fastboot = 1`) |
   | `MANCA PRESEPE.INI` | scheda presente, nessun file, e la scheda non si è potuta scrivere (protetta o piena) |
   | `SD ASSENTE` | nessuna scheda |

5. Esegue l'autotest (circa 22 s), con una melodia opzionale che suona durante l'autotest. Saltato con `fastboot = 1`.
6. Avvia il ciclo dall'inizio del GIORNO, in marcia secondo `partenza = marcia`; con `partenza = pausa` (predefinito) resta invece tutto spento, come in STOP, finché non si preme START o AVANTI.

**Avvio rapido** (`[SISTEMA] fastboot`, predefinito **1** dalla release 038): mantiene solo i 3 s della schermata iniziale e salta la schermata della SD (tranne se il file ha errori), l'autotest e la melodia, così la scena parte subito. Con `fastboot = 0` l'avvio è completo, e `autotest_avvio` e `melodia_avvio` decidono se eseguire autotest e melodia (la melodia suona solo durante l'autotest, quindi con `autotest_avvio = 0` `melodia_avvio` non ha effetto).

**Pulsanti:**

| Pulsante | Azione |
|---|---|
| **START/STOP** | Pressione breve (al rilascio): pausa o ripresa; riparte esattamente da dove si era fermato. In modalità TEST, esce dal TEST. **Tenuto 2 s: STOP**: tutto spento (relè, anche quelli forzati con `forzaN = on`, strisce, le due catene di stelle); l'OLED mostra `STOP` e TEST è ignorato. Una pressione breve in STOP è **PLAY**: il ciclo riparte dall'inizio del GIORNO, a ciclo continuo. Pensato per le cerimonie. |
| **AVANTI (NEXT)** | Durante il ciclo (continuo o dei 2 cicli, anche in pausa): pressione breve (al rilascio) = **STOP**, tutto spento (relè, strisce, stelle). Il salto alla fase successiva resta dalla pagina web. **Nel ciclo continuo, tenuto 5 s**: le strisce fanno 3 lampi bianchi (1 s accese, 0,5 s spente) e da lì il presepe va da solo in STOP dopo **2 ore**; Allo STOP, se Grp_02_01 (Luci fisse, 220 V) era acceso, dopo lo spegnimento viene riacceso e rispento 3 volte a 2 s di distanza (finisce spento), per sbloccare il relè. Con lo spegnimento a tempo attivo, AVANTI tenuto altri 5 s = **+30 minuti** (2 lampi bianchi, popup `+30 MIN`, il tempo restante sul display si aggiorna); si può ripetere. STOP e un nuovo avvio annullano lo spegnimento a tempo. Durante i lampi il display mostra `2 ORE` / `Spegnimento a tempo`; poi in alto a destra il tempo che manca (`OFF 1:47`, ore:minuti; nell'ultimo minuto `OFF 0:42s`). Nei 2 cicli lo stesso angolo mostra `CICLO 1/2`, `CICLO 2/2`. **In STOP** (o all'accensione con `partenza = pausa`): pressione breve (al rilascio) = fa 2 cicli dall'inizio del GIORNO e poi torna tutto spento; **tenuto 5 s** = ciclo continuo con i 3 lampi bianchi e lo spegnimento automatico dopo 2 ore (il ciclo continuo senza spegnimento si avvia con START breve). |
| **TEST** | Entra in modalità TEST, poi scorre 34 prove (con `[WIFI] abilitato` 1, 2 o 3 la prima schermata mostra lo stato del WiFi: indirizzo IP e `<nome>.local`, in modo access point anche il nome della rete; `non collegato` con 1, `cerco la rete...` con 3 mentre sta ancora provando, `ESP non risponde` in modo access point quando l'ESP8266 non risponde): ogni colore di ogni striscia, i colori di STELLE_01 e di STELLE_02, tutto insieme (le tre strisce in bianco pieno, le due catene di stelle e tutti i 16 relè accesi), poi i relè 1–16 uno alla volta, con il loro nome se definito, e per ultimo il potenziometro: il display mostra dal vivo la lettura di A0, la sua posizione nella corsa `pot_min..pot_max` e la durata del ciclo che sceglie. Durante il TEST il tempo del ciclo è fermo. |
| **Potenziometro** | Sceglie una delle tre durate del ciclo; la modifica vale quando la manopola si ferma. |

**Monitor seriale** (115200 baud): all'avvio stampa tutta la configurazione in uso, compresi tutti gli eventi dei relè, poi una riga di stato periodica (`debug_ms`).

**LED di stato** (D13: LED verde D1 sulla Rev E; sulla Rev D solo il LED "L" della Mega sotto lo shield):

| LED | Significato |
|---|---|
| acceso fisso | avvio in corso |
| lampo breve ogni 2 s | ciclo in marcia, `PRESEPE.INI` letto senza errori |
| doppio lampo ogni 2 s | ciclo in marcia, ma `PRESEPE.INI` ha errori, manca, o non c'è la microSD |
| 1 s acceso, 1 s spento | pausa |
| lampeggio veloce | TEST o modalità colore |
| spento | STOP |

### Modalità colore (trovare i valori R, G, B per le tappe)

Premi **TEST durante i 3 s della schermata iniziale** ("by Vanni", in basso `TEST = modo colore`): invece del ciclo normale parte la modalità colore. Va bene anche tenerlo premuto dall'accensione. Relè e stelle restano spenti.

1. **Scelta della striscia.** La striscia proposta si accende di **bianco**, le altre restano spente. **AVANTI** scorre ALBA → CIELO → TRAMONTO → ALBA…; **START** conferma.
2. **Regolazione.** Le pressioni brevi di **START / AVANTI / TEST** scelgono il canale **R / G / B**, e il potenziometro lo regola da 0 a 255.
   - **Aggancio:** dopo la scelta di un canale la manopola non cambia nulla finché non arriva al valore attuale del canale. Il display indica da che parte girare (`gira + verso 220`), poi scrive `agganciato`. Così, passando da R a G, il verde non salta al valore del rosso.
   - **Regolazione fine:** **due clic entro 1 s** sullo stesso tasto del canale. Da lì tutta la corsa della manopola copre solo ±16 intorno al valore attuale; per agganciarla porta la manopola al centro. Altri due clic tornano alla regolazione normale. Il display mostra `FINE`.
   - La striscia parte dal colore della sua prima tappa accesa. Il colore passa dalla stessa correzione gamma e dagli stessi limiti `lum_*` della scena, quindi il valore trovato è esattamente quello da scrivere nella tappa.
3. Il display mostra striscia, canale attivo, R G B e una riga pronta da copiare (`tappa: 246, 220, 208`). Il monitor seriale stampa la stessa riga a ogni variazione.
4. **START tenuto 2 s** torna alla scelta della striscia (ogni striscia ricorda i suoi valori); **TEST tenuto 2 s** esce e fa partire il ciclo normale. Non viene salvato nulla: i valori vanno copiati in `PRESEPE.INI`.

### Simulazione

Il firmware gira invariato nel simulatore Wokwi con il cablaggio Rev D: barre RGB, le due catene di stelle, relè come LED, OLED, pulsanti, potenziometro e microSD. `PSN-Presepe.ino` si incolla così com'è nel `sketch.ino` di Wokwi. Wokwi non accetta file `.ini`, quindi la configurazione va in un file del progetto chiamato `PRESEPE.TXT`, che il firmware legge quando manca `PRESEPE.INI`. Progetto online: <https://wokwi.com/projects/479833442709933057>. Vedi [simulation/README.md](simulation/README.md).

Per provare i valori di `PRESEPE.INI` senza hardware, apri [`simulation_web/index.html`](simulation_web/index.html) nel browser: incolli il file e vedi lungo il ciclo le strisce CIELO, TRAMONTO e ALBA, le due catene di stelle e i relè. Vedi [simulation_web/README.md](simulation_web/README.md).

### WiFi (scheda Mega + WiFi R3)

Lo stesso firmware e la stessa scheda Rev D funzionano anche con una scheda **"Mega + WiFi R3"** (WeMos / RobotDyn: ATmega2560 ed ESP8266 sulla stessa basetta, stessa impronta del Mega) al posto dell'Arduino Mega. Con `[WIFI] abilitato = 0` (il predefinito) si comporta esattamente come un Mega normale, e lo stesso HEX va bene per entrambi.

**Prova le pagine senza hardware:** [demo/](demo/README.md) le fa girare nel browser con una scheda simulata.

Con `abilitato = 1` l'ESP8266 si collega alla rete WPA/WPA2 indicata in `[WIFI]`; con `abilitato = 2` invece crea una sua rete (access point, vedi sotto); con `abilitato = 3` prova prima la rete di casa e apre l'access point se non si collega. In tutti i casi offre due pagine, protette da utente e password di `[AUTENTICAZIONE]`:

- **`http://presepe.local/`** (oppure `http://<IP>/`): il pannello di controllo. Mostra la fase, il punto del ciclo e i colori delle strisce, e ha *Pausa / Avvia*, *Fase successiva*, *Entra in test*, *Modifica configurazione* e *Stop: spegni tutto* (lo stesso STOP di START tenuto 2 s; la pagina mostra allora solo il pulsante *Play*, e i comandi di test sono rifiutati fino a Play). In test (dalla pagina, o con TEST sulla scheda) mostra:
  - le tre strisce: scegli TRAMONTO / CIELO / ALBA, prendi un colore dal gradiente e regola la luminosità con la levetta, oppure scrivi R, G, B (*Spegni* spegne la striscia); la striscia segue subito, e il colore compare come riga `cielo = %, R, G, B` pronta da copiare;
  - le catene di stelle (*Stelle 01* / *Stelle 02*), un pulsante per ogni pixel (`numero` del file) per accenderli e spegnerli uno alla volta, più *Tutti accesi / Tutti spenti*;
  - i 16 relè con il loro nome, ON/OFF uno per uno;
  - *Bip del buzzer* ed *Esci dal test* (il ciclo prosegue, in marcia o in pausa come era prima del test).
- **`http://presepe.local/config`**: `PRESEPE.INI` così com'è sulla scheda, nello stesso editor del [simulatore web](simulation_web/README.md), con l'anteprima del ciclo e l'elenco degli errori. *Salva sul presepe* scrive il file (il precedente resta come `PRESEPE.BAK`, *Ripristina il file precedente* li scambia); *Riavvia il presepe* fa ripartire il Mega, che rilegge la scheda. Prima di salvare l'editor chiede conferma se il file ha errori o spegne il WiFi. Il file viene prima inviato tutto in `PRESEPE.NEW`; se il trasferimento si interrompe, resta il file vecchio. Se manca la corrente mentre `PRESEPE.NEW` viene copiato sopra il file vecchio, la copia viene completata alla riaccensione successiva (file segnale `PRESEPE.CMT`). L'editor invia al massimo 24000 caratteri, in parti di circa 2 kB di righe intere (l'ESP8266 ha troppa poca memoria per tutto il file in una richiesta); se una parte si perde il salvataggio viene annullato e sulla microSD resta il file di prima.
  - Vista **Grafico** (quella iniziale; *Testo* mostra il file così com'è): scegli una fase e ogni striscia (Tramonto, Cielo, Alba) e i relè hanno una corsia da 0 a 100 % di quella fase. Le tappe sono pallini sopra la sfumatura che ne risulta (tondo = *morbida*, quadrato = *lineare*, tratteggiato = predefinito del firmware, scritto nel file appena lo cambi), gli eventi relè sono etichette con il numero. Tocca o trascina una corsia per spostare il punto di anteprima; trascina un pallino per cambiarne il %; toccalo per modificare colore (cursori R/G/B, ruota colori, colori pronti e quelli già usati), posizione, curva e nota; *+ tappa* / *+ evento* ne aggiunge uno nel punto di anteprima, poi *Duplica* / *Elimina* / *Annulla*. Ogni modifica riscrive solo le righe di quella striscia (o le righe `rele`) in quella sezione di fase e ne conserva i commenti; i limiti (20 tappe per striscia, 64 eventi relè) sono indicati su ogni corsia.
  - Anche ogni `[COSTELLAZIONE]` del file ha una corsia, con la sfumatura della sua luce nella fase e i momenti che ci cadono: ↑ inizia ad accendersi, ↑ accesa del tutto, ↓ inizia a spegnersi, ↓ spenta (tratteggiati = tempi delle stelle, scritti nel file appena li sposti). Trascina un momento per cambiarne il %; toccalo per spostarlo in un'altra fase o tornare ai tempi delle stelle. Gli spostamenti che la spegnerebbero prima di essere accesa del tutto vengono rifiutati. Qui si danno solo i tempi: stelle, nome, luminosità, modo e colore si impostano nella vista *Costellazioni*.
  - Vista **Costellazioni**: elenca le sezioni `[COSTELLAZIONE]` del file; *+ Nuova costellazione* ne aggiunge una. Per quella scelta: nome, luminosità, modo e un colore proprio facoltativo, e sotto le due catene di stelle come pulsanti numerati, 10 per riga: tocca una stella per agganciarla alla costellazione o sganciarla (le stelle colorate sono già in una costellazione, il colore dice quale; una stella già presa da un'altra viene rifiutata). Sulla scheda la costellazione scelta si accende sul cielo vero (test da web, il ciclo è fermo finché non premi *Torna al ciclo*), così vedi quale stella è quale; con *Solo vederla accesa* un tocco accende solo quella stella senza cambiare il file. Ogni modifica riscrive solo quella sezione (le righe `stelle`, con le serie come `01:3-5`); i tempi si danno nella vista *Grafico*. Il firmware del Mega non cambia: legge già queste sezioni.
  - Il palco del simulatore (e della demo) mostra le due catene di stelle pixel per pixel, 10 per riga: le stelle a caso e le costellazioni (cerchiate) con i loro tempi e modi.
  - Sul presepe l'editor è sempre dal vivo e non c'è il palco a schermo: alla prima azione (una fase, una tappa, un tocco su una corsia, una prova) il presepe entra in TEST e le strisce e i relè veri seguono l'anteprima (gli stessi comandi `S` / `R` del pannello); anche le stelle e le costellazioni, calcolate dal Mega stesso nello stesso punto del ciclo (`S 3 intero centesimi 0`) con il file salvato sul presepe: dopo aver cambiato i loro tempi premi *Salva sul presepe* per vederli. *Torna al ciclo* chiude il test e il ciclo continua; lo stesso succede chiudendo o lasciando la pagina. *Prova la fase* fa scorrere la fase scelta sulle strisce a velocità reale (durata del ciclo scelta con la manopola). Niente viene salvato finché non premi *Salva sul presepe*. La demo e il simulatore su GitHub tengono il palco a schermo, perché lì la scheda non c'è.
  - Dopo la lettura la riga di stato dice quanto ci ha messo e quanto di quel tempo è servito alla scheda per leggere la microSD (`X-Tempo` dall'ESP) e quanto alla rete.
  - Il browser tiene una copia del file con la sua firma (CRC-32 e dimensione, calcolati dal Mega sulla scheda). All'apertura la pagina manda la firma: se il file sulla microSD non è cambiato la scheda risponde senza rimandarlo e l'editor apre la copia in una frazione di secondo. Se il file è cambiato (modificato dal PC, salvato da un altro telefono, ripristinato) viene riletto per intero. Dopo un salvataggio la copia diventa il nuovo file. Servono entrambi i firmware di questa versione; con un firmware del Mega precedente il file viene sempre letto per intero.
  - Quando il file deve viaggiare, l'ESP lo manda compresso con gzip (circa 6 kB invece di 16 kB per il file di esempio) e il browser lo decomprime da solo (`Content-Encoding: gzip`). La riga di stato mostra la dimensione compressa. Se in quel momento l'ESP ha poca memoria libera lo manda non compresso e la riga di stato lo dice.

Il Mega resta il padrone di tutto: l'ESP8266 fa solo da ponte tra la rete e la `Serial3` del Mega (D14/D15, non usati dalla scheda). Se la rete non c'è o la password è sbagliata la scheda parte e funziona normalmente; la schermata di TEST mostra `non collegato` (`cerco la rete...` con `abilitato = 3`) e l'ESP continua a provare a collegarsi.

**DIP switch** (sulla scheda WeMos, sotto lo shield una volta montata: impostali prima di innestarla, con il cavo USB scollegato):

| DIP su ON | L'USB è collegata a | Uso |
|---|---|---|
| 3, 4 | ATmega2560 | caricare solo il firmware del Mega |
| 5, 6, 7 | ESP8266, modo programmazione | caricare il firmware dell'ESP |
| 5, 6 | ESP8266, in funzione | monitor seriale dell'ESP (debug) |
| 1, 2, 3, 4 | ATmega2560, **e** `Serial3` dell'ATmega ↔ ESP8266 | **uso normale** (il Mega si può ancora caricare via USB) |

Il selettore della seriale accanto ai DIP deve stare su **RXD3 / TXD3**. Tutti gli altri DIP su OFF.

**Prima installazione e aggiornamenti:** passo passo in [Passo passo con l'IDE Arduino](#passo-passo-con-lide-arduino) (parte C). In breve: firmware del Mega con DIP 3, 4 su ON; firmware dell'ESP con DIP 5, 6, 7 su ON; poi DIP 1–4 su ON e selettore su RXD3 / TXD3. Senza IDE l'ESP si può caricare con `esptool.py --port PORTA write_flash 0x0 firmware/PSN-Presepe-WiFi/PSN-Presepe-WiFi.ino.bin`.

Gli aggiornamenti successivi dell'ESP si possono fare via WiFi (IDE Arduino → *Porta* → porta di rete `presepe`, password di `[AUTENTICAZIONE]`), senza togliere la scheda dallo shield. Dopo aver modificato le pagine (`firmware/web/pannello.html` o `simulation_web/simulator.template.html`) esegui `python3 firmware/tools/build_web.py` (rigenera anche [demo/](demo/README.md)) e ricompila il firmware dell'ESP.

**Access point (`abilitato = 2`).** Per i posti senza rete WiFi (chiesa, piazza, mostra). L'ESP8266 crea la rete descritta in `[ACCESS_POINT]`, pronta all'uso così com'è: collega il telefono a **Presepe** (password `presepe2026`) e apri `http://192.168.4.1/`. Il telefono può avvisare che la rete non ha Internet: scegli di restare collegato. La schermata di TEST mostra nome della rete e indirizzo. Chiavi:

| Chiave | Predefinito | Significato |
|---|---|---|
| `ssid` | `Presepe` | nome della rete, 1–32 caratteri (virgolette ammesse) |
| `password` | `presepe2026` | WPA2, 8–63 caratteri; vuota = rete aperta (sconsigliato) |
| `canale` | `6` | canale WiFi 1–13; cambialo se molte reti vicine usano lo stesso |
| `nascosta` | `0` | 1 = rete nascosta (non compare nell'elenco, va aggiunta a mano sul telefono) |
| `max_client` | `4` | dispositivi collegati insieme, 1–8 |
| `ip` | `192.168.4.1` | indirizzo della centralina, rete /24, ultimo numero 1–55; i telefoni ricevono indirizzi da ultimo numero + 99 a + 199 (.100–.200 con il predefinito) |
| `attesa` | `60` | solo con `abilitato = 3`: secondi di tentativi sulla rete di casa prima di aprire l'access point (10–600) |
| `portale` | `0` | 1 = portale: qualsiasi indirizzo scritto nel browser porta al pannello, e molti telefoni lo aprono da soli appena collegati ("Accedi alla rete") |

**Automatico (`abilitato = 3`).** L'ESP8266 prova la rete di casa di `[WIFI]` come con 1. Se non si collega entro `attesa` secondi (`[ACCESS_POINT]`, predefinito 60, 10–600) apre l'access point come con 2 e resta così fino al riavvio successivo; la schermata di TEST mostra allora `WI-FI ACCESS POINT`. Se la rete di casa si è collegata, la centralina resta su quella anche se poi cade (si ricollega da sola). Con `ssid` vuoto l'access point si apre subito. Comodo quando il presepe passa da casa a un altro posto: la stessa microSD va bene per entrambi.

`[WIFI] nome` vale anche qui: `http://<nome>.local` (sui telefoni che supportano `.local`). Se cambi queste chiavi e premi *Riavvia il presepe*, l'ESP riparte con la nuova rete: il telefono va ricollegato.

**Sicurezza.** Le pagine usano l'autenticazione HTTP Basic su HTTP semplice: la password viaggia in chiaro sulla rete di casa. In modo access point cambia anche la password della rete: chi la conosce arriva alla pagina di accesso. Usa la scheda solo su una rete fidata e non riutilizzare una password importante. Il monitor seriale avvisa se è ancora in uso la password predefinita.

**Problemi:** l'access point non compare sul telefono → `nascosta = 1`, oppure dispositivo solo 5 GHz; se la connessione cade prova un altro `canale`. `non collegato` → controlla SSID e password (8–63 caratteri, rete a 2,4 GHz: l'ESP8266 non vede il 5 GHz). La pagina non si apre per nome → alcuni Android non risolvono `.local`, usa l'IP. Pagine lente o ferme in caricamento → il pannello mostra `risposta … ms` accanto al segnale: qualche decina di ms è normale; centinaia di ms o più con un `segnale` debole (sotto circa −75 dBm) indicano la rete (avvicina la scheda o il ripetitore). L'ESP8266 tiene la radio sempre accesa (niente risparmio energetico) e le pagine non aspettano i font di Google, quindi si aprono anche su una rete senza Internet. Per controllare il collegamento tra Mega ed ESP8266 indipendentemente dalla rete, metti per un momento `abilitato = 2`: se la schermata di TEST mostra `ESP non risponde` invece di un indirizzo, controlla DIP 1, 2, il selettore RXD3, oppure il firmware dell'ESP (non caricato).

## 10. Configurazione da microSD (PRESEPE.INI)

Copia [`firmware/PSN-Presepe/PRESEPE.INI`](firmware/PSN-Presepe/PRESEPE.INI) nella **radice** di una microSD o microSDHC (2–32 GB, FAT16/FAT32), oppure inserisci semplicemente una scheda vuota: all'accensione il firmware ci scrive lo stesso file (con alcune righe iniziali che lo spiegano e i ritorni a capo CR LF di Windows), pronto da modificare sul PC. Le schede da 64 GB in su escono formattate exFAT, che la libreria SD di Arduino non legge: riformattale prima in FAT32.

La scheda viene letta all'accensione, e di nuovo dopo *Riavvia il presepe* dalla pagina web ([WiFi](#wifi-scheda-mega--wifi-r3)). Se `PRESEPE.INI` manca, il firmware cerca `PRESEPE.TXT` con lo stesso contenuto (comodo per Wokwi, o se Windows ha salvato il file come `.txt`). Il file di esempio contiene esattamente i valori di default, e ogni chiave è spiegata in italiano nei commenti. Il firmware ne tiene una copia in flash (`INI_PREDEFINITO`): dopo aver modificato `PRESEPE.INI` esegui `python3 firmware/tools/embed_ini.py`, `python3 firmware/tools/build_web.py` (la demo usa lo stesso file) e `python3 simulation_web/build_simulator.py`; `run_tests.sh` (e quindi la CI) fallisce finché uno di questi non è aggiornato.

| Sezione | Chiavi |
|---|---|
| `[CICLO]` | `durata1..3` (s, 10–86400), `pot_min`, `pot_max`, `pot_invertito`, `partenza = marcia / pausa` (pausa = parte spento) |
| `[FASI]` | % di inizio di `tramonto`, `crepuscolo`, `notte`, `alba` (1–99, devono essere strettamente crescenti) |
| `[RELE]` | `logica = alta / bassa`, `nome1..16` (max 12 caratteri, senza virgole; definiscili prima degli eventi che li usano), `forza1..16 = auto / on / off` |
| `[GIORNO]`, `[TRAMONTO]`, `[CREPUSCOLO]`, `[NOTTE]`, `[ALBA]` | cosa succede in quella fase: `cielo` / `tramonto` / `alba = %, R, G, B [, morbida / lineare]` (colori delle strisce, fino a 20 tappe per striscia) e `rele = RELÈ, ON/OFF, %` (fino a 64 eventi in tutto), vedi sotto |
| `[COLORI]` | `lum_cielo / lum_tramonto / lum_alba` (%), `gamma`, `pwm_invertito` |
| `[STELLE_01]`, `[STELLE_02]` | una sezione per catena di stelle, stesse chiavi e stessi valori predefiniti: `numero` (≤ 100, 0 = non usata), `attive`, `lum_min / lum_max`, `livello_notte`, `scintillio_min / max` (ms), `colore` (tinta in %). Le vecchie sezioni `[STELLE]` e `[CASETTE]` non vengono più lette (contano come errori) |
| `[COSTELLAZIONE]` | una sezione per costellazione (fino a 8): un gruppo di stelle con i suoi tempi, mai fra quelle scelte a caso. `nome` (per l'editor), `stelle` come `catena:numero` (`01` = STELLE_01, `02` = STELLE_02, numeri da 1) separate da virgole, `da-a` per una serie, per esempio `01:3, 01:7, 01:12-14, 02:5`; `luminosita` 0..255 (predefinita 80); `accendi` e `spegni` come `FASE % - FASE %` (da dove a dove sale / scende, per esempio `accendi = CREPUSCOLO 40 - NOTTE 10`; predefinito: come le stelle, tutto il crepuscolo e tutta l'alba; un tratto può scavalcare la fine del ciclo); `colore` (tinta in %, predefinito il colore della catena di ogni stella); `modo` = `insieme` (tutte insieme, luce fissa), `una_alla_volta` (salendo compaiono una dopo l'altra, prima STELLE_01 poi STELLE_02 in ordine di numero, scendendo se ne vanno al contrario) `scintilla` (insieme, ogni stella scintilla come le altre, spegnendosi del tutto per un tratto), `tremolio_tutte` (la luce oscilla fra due livelli senza mai spegnersi, tutte le stelle insieme) o `tremolio_sfalsato` (lo stesso, ogni stella per conto suo); per questi due `tremolio = min - max` dà i livelli in % di `luminosita` (predefinito `50 - 100`) e `periodo` la durata di un'oscillazione completa in ms (predefinito 3000). Una stella può stare in una costellazione sola: una stella sbagliata o ripetuta scarta tutta la riga `stelle`; quelle oltre `numero` vengono tolte; tempi che si spengono prima di essere accesi del tutto tornano ai tempi delle stelle. Se le stelle libere sono meno di `attive`, se ne accendono meno a caso. Il file di esempio ha la *Cometa* attiva (10 stelle di STELLE_01 a piena luminosità, `modo = tremolio_sfalsato` fra il 5 e il 90 % (oscillazione di 5 s), accesa in tutte le fasi: `accendi = GIORNO 0 - GIORNO 0`, `spegni = ALBA 99 - ALBA 100`, quindi cala solo nell'ultimo 1 % dell'alba) e un esempio commentato |
| `[SISTEMA]` | `fastboot` (predefinito 1), `buzzer`, `beep_hz`, `beep_ms`, `melodia_avvio`, `autotest_avvio` (entrambi solo con `fastboot = 0`), `oled`, `debug_ms` |
| `[WIFI]` | `abilitato` (0 senza file; il file di esempio ha 3 con `ssid = wifi_presepe`, `password = presepe2026`: metti 0 con un Arduino Mega normale; 1 = rete di casa, 2 o `ap` = access point, 3 o `auto` = rete di casa, access point se non si collega), `ssid` (≤ 32 caratteri), `password` (vuota = rete aperta, altrimenti 8–63 caratteri, WPA/WPA2), `nome` (nome in rete, fino a 24 tra lettere, cifre e `-`, non all'inizio; predefinito `presepe` → `http://presepe.local`) |
| `[ACCESS_POINT]` | rete creata con `abilitato = 2` (o 3 senza rete di casa): `ssid` (predefinito `Presepe`), `password` (predefinita `presepe2026`), `canale` (1–13, predefinito 6), `nascosta` (0/1), `max_client` (1–8, predefinito 4), `ip` (predefinito `192.168.4.1`), `portale` (0/1), `attesa` (s, 10–600, predefinito 60, solo per 3); vedi [WiFi](#wifi-scheda-mega--wifi-r3) |
| `[AUTENTICAZIONE]` | `utente` e `password` (1–32 caratteri ciascuno) chiesti dalla pagina web (predefiniti `admin` / `presepe2026`; sono anche la password OTA dell'ESP8266) |

**File scritti per un firmware precedente:** rinomina `[STELLE]` in `[STELLE_01]` e sostituisci `[CASETTE]` (con `accendi`, `spegni`, `fuoco`, `dissolvenza_ms`) con una sezione `[STELLE_02]` con le stesse chiavi di `[STELLE_01]`. Il modo più semplice è partire dal nuovo file di esempio: su una microSD senza `PRESEPE.INI` viene scritto all'accensione.

I valori di testo di `[WIFI]`, `[ACCESS_POINT]` e `[AUTENTICAZIONE]` si possono scrivere tra virgolette doppie, così possono contenere `;`, `#` o spazi all'inizio e alla fine: `password = "la;mia#password"`. Le virgolette non fanno parte del valore. Altrove (per esempio nei nomi dei relè) le virgolette sono caratteri normali. Le righe sono al massimo di 126 caratteri.

### Le sezioni di fase: colori delle strisce e relè

Tutto quello che succede in una fase si scrive nella sezione di quella fase: `[GIORNO]`, `[TRAMONTO]`, `[CREPUSCOLO]`, `[NOTTE]` o `[ALBA]`. Ogni `%` è riferito a quella fase: 0 = inizio della fase, 50 = metà, 100 = fine.

**Colori delle strisce ("tappe").** Una riga è una tappa:

```ini
cielo    = %, R, G, B [, curva]
tramonto = %, R, G, B [, curva]
alba     = %, R, G, B [, curva]
```

In quel punto la striscia ha esattamente quel colore (0–255, `0, 0, 0` = spenta). Fra due tappe consecutive della stessa striscia il colore cambia gradualmente, anche attraversando più fasi; dopo l'ultima tappa del ciclo la striscia va verso la prima tappa del ciclo successivo. I decimali si scrivono col punto (`33.33`).

La **curva** (facoltativa) indica come la striscia *arriva* a questa tappa dalla precedente: `morbida` (predefinita) parte piano, accelera e rallenta arrivando (smoothstep); `lineare` mantiene una velocità costante.

Regole:
- Il 100 % di una fase è lo stesso istante dello 0 % della successiva. Scrivi sia il colore di inizio (0) sia quello di fine (100) di ogni fase in cui la striscia lavora, con lo stesso colore nei due punti, così ogni sezione si legge da sola.
- Per tenere spenta una striscia in un tratto, metti una tappa `0, 0, 0` all'inizio e una alla fine del tratto.
- Per un'accensione rapida, metti una tappa `0, 0, 0` e, poco dopo, il colore acceso, per esempio a 0 e all'1 %. Più le due tappe sono vicine, più l'accensione è rapida (va bene anche `0.5`).
- Le righe di strisce diverse si possono mescolare in qualsiasi ordine, e anche le sezioni di fase possono stare in qualsiasi ordine: il firmware ordina da solo nel tempo le tappe di ogni striscia. Due tappe della stessa striscia nello stesso punto mantengono l'ordine del file e fanno un cambio istantaneo.
- Le righe di una striscia in una fase sostituiscono le tappe predefinite **solo di quella striscia in quella fase**; le altre fasi restano predefinite. Fino a 20 tappe per striscia in tutto.

Per esempio il tramonto (valori predefiniti):

```ini
[TRAMONTO]
cielo    =   0, 210,  82,  18     ; calda all'inizio del tramonto (come a fine giorno)
cielo    =  30,  16,  16,  16     ; perde colore fino a un bianco tenue
cielo    =  38,   0,   0,   0     ; spenta...
cielo    = 100,   0,   0,   0     ; ...fino a fine tramonto
tramonto =   0,   0,   0,   0     ; spenta all'inizio del tramonto
tramonto =   1,  18,   0,   0     ; si accende rapidamente, rosso tenue
tramonto =  10, 255,   0,   0     ; picco: rosso pieno
tramonto =  82,  16,   0,   0     ; cala fino a un rosso tenue
tramonto = 100,   0,   0,   0     ; spenta a fine tramonto
rele     = Grp_01_03, ON,  30     ; Grp_01_03 acceso al 30 % del tramonto
rele     = Grp_01_04, ON,  35     ; Grp_01_04 acceso al 35 % del tramonto
rele     = Grp_03_01, ON,  50     ; Grp_03_01 acceso a metà tramonto
rele     = Grp_01_01, OFF, 70     ; Grp_01_01 e Grp_01_02 spenti al 70 % del tramonto
rele     = Grp_01_02, OFF, 70
```

Per aggiungere un colore intermedio, per esempio un passaggio arancio fra il picco rosso e il rosso tenue, basta una riga in mezzo: `tramonto = 60, 140, 30, 10`.

**Relè.** Una riga è un evento: `rele = RELÈ, ON|OFF, %`. RELÈ è 1–16, `Grp_GG_RR` (relè = (GG − 1) × 4 + RR) o un nome definito in `[RELE]`. Un relè mantiene lo stato fino al suo evento successivo nello stesso ciclo; all'inizio di ogni ciclo (GIORNO 0 %) i relè non forzati con `forzaN` ripartono spenti. Per tenerne uno acceso a cavallo della fine del ciclo aggiungi `rele = N, ON, 0` in `[GIORNO]`. La prima riga `rele` valida sostituisce tutta la tabella di eventi predefinita (predefinito: Grp_02_01 "Luci fisse" acceso a GIORNO 0 % e mai spento (acceso per tutto il ciclo, si spegne solo in STOP), Grp_02_02 "Locanda" acceso a GIORNO 0 % e spento al 2 % (resta accesa a cavallo della fine del ciclo), Grp_01_02 "Mercato 2" acceso al 75 %, Grp_01_01 "Mercato 1" all'80 % e Grp_02_04 "Fuoco grotta" al 95 % del GIORNO; Grp_02_02 "Locanda" al 5 %, Grp_03_02 "Casa mulino" al 20 %, Grp_01_03 "Castello" e Grp_03_03 "Casa liv 21" al 30 %, Grp_01_04 "Case liv 3" al 35 %, Grp_03_01 e Grp_03_04 "Casa liv 22" al 50 % e Grp_02_03 "FuocoLocanda" al 90 % del TRAMONTO; Grp_01_01 e Grp_01_02 spenti al 70 % del TRAMONTO, Grp_03_02 al 15 %, Grp_01_04, Grp_03_01 e Grp_03_03 al 20 %, Grp_03_04 al 25 % e Grp_02_04 al 95 % della NOTTE, Grp_01_03 al 5 % e Grp_02_03 al 10 % dell'ALBA). Fino a 64 eventi.

Esempio: il motorino del mulino sul relè 1 gira dal 10 % del GIORNO fino a quando arriva la notte.

```ini
[RELE]
nome1 = Mulino

[GIORNO]
rele = Mulino, ON, 10

[NOTTE]
rele = Mulino, OFF, 0
```

Il cielo predefinito è: caldo a fine ALBA e a inizio GIORNO, quasi bianco (80 % della strada) al 15 %, bianco pieno dal 45 % al 55 %, di nuovo quasi bianco all'85 %, caldo a fine GIORNO; nel TRAMONTO sbiadisce e dal 35 % sale fino a un blu notte (9, 7, 255), raggiunto al 20 % del CREPUSCOLO, che resta per tutta la NOTTE e fino al 38 % dell'ALBA, poi schiarisce mentre l'alba sbiadisce fino al colore caldo del giorno. Le strisce del tramonto e dell'alba nel GIORNO accompagnano il cielo (spente a inizio e fine giorno, quasi bianche dal 15 % all'85 %) e nella loro fase fanno l'ondata rossa.

Gestione degli errori:
- Una riga sbagliata viene saltata e contata, e quella chiave mantiene il valore di default.
- Percentuali delle fasi non crescenti, una corsa del potenziometro sotto 30 (`pot_max − pot_min`), `lum_min` maggiore di `lum_max` o `scintillio_min` maggiore di `scintillio_max` tornano ai valori di default e contano ciascuno come un errore; l'OLED mostra allora `valori incoerenti` al posto del numero di riga.
- `attive` maggiore di `numero` viene ridotto a `numero` senza errore.

## 11. Regole di progetto del PCB e verifiche

### Isolamento dei contatti dei relè (230 V AC)

| Distanza | Regola | Misurata |
|---|---|---|
| Rame dei contatti relè ↔ qualsiasi rame a bassa tensione (SELV) | ≥ 6,0 mm | 6,47 mm |
| Contatti di relè diversi | ≥ 5,0 mm | 5,23 mm |
| COM / NO / NC dello stesso relè | ≥ 2,0 mm | 2,15 mm |
| Contatti dei relè ↔ bordo scheda | ≥ 3,0 mm | rispettata |
| Contatti dei relè ↔ fori non di rete | ≥ 6,0 mm | 8,7 mm |

Non ci sono via sulle reti a tensione di rete.

Le 48 reti dei contatti (COM/NO/NC × 16) collegano ciascuna un solo pin del relè al suo morsetto, quindi i 230 V non raggiungono mai il resto della scheda. Questo viene controllato in automatico.

### Controlli automatici (`hardware/rev-d/reports/`)

| Controllo | Risultato |
|---|---|
| DRC di KiCad con classi di rete e regole di isolamento personalizzate | **0 violazioni, 0 non collegati** |
| Controprove: ogni regola di isolamento forzata a un valore impossibile, un'esecuzione per regola | tutte e 4 le regole scattano, quindi sono attive |
| `verify.py`: verifica geometrica indipendente con shapely, senza KiCad | **tutti i controlli superati** (distanze per coppia di classi, isole di rame, larghezze, netlist rispetto alla Rev B + modifiche documentate, piedinature di relè/ULN/MOSFET, cablaggio microSD rispetto ai pin del firmware) |
| `verify_gerbers.py`: verifica indipendente dei file Gerber X2 / Excellon | **tutti i controlli superati** |
| Schema ↔ PCB (netlist di kicad-cli) | 363 / 363 pin coincidono |
| `check_mega_footprint.py` | 32 / 32 pin e 4 / 4 fori dell'UNO R3 coincidono con il footprint ufficiale di KiCad (0,000 mm); fori e header propri della Mega coincidono con le quote pubblicate della Mega R3 |
| `compare_gerbers.py` rispetto ai file inviati a PCBWay | geometria identica, primitiva per primitiva |

La distanza minima tra rame sulla scheda è 0,202 mm (7,95 mil).

## 12. Ordinare la scheda

### PCBWay (chiavi in mano, usato per il primo ordine)

1. **Assembly → SMT/THT**. Scegli turnkey, single pieces, **both sides** (entrambi i lati).
   - Unique parts: 20; SMD parts: 12; BGA/QFP: 0; through-hole parts: 86.
   - Accetta alternative solo per i passivi.
2. **PCB:**
   - 300 × 180 mm, 2 strati, FR-4, 1,6 mm, 6/6 mil (PCBWay lo porta a 8/8 con 2 oz), foro minimo 0,3 mm;
   - HASL senza piombo, via coperte (tented), **2 oz**, rimozione del codice prodotto.
3. **Caricamento dei file:**

   | Campo | File |
   |---|---|
   | Gerber | `hardware/rev-d/manufacturing/PSN-Presepe-Mega-RevD-gerbers.zip` |
   | BOM | `…-BOM-PCBWay.csv` (codici produttore e note di montaggio) |
   | Centroid | `…-Centroid-PCBWay.csv` (comprende MCU1 sul lato inferiore) |
   | Other files | `…-Assembly-Instructions.pdf` (header Mega sul lato inferiore, fori ICSP vuoti, note sulle polarità) |

4. Attendi la revisione (*audit*) e il DFM. Il costo dei componenti viene quotato solo dopo la revisione.

I file e le impostazioni esatte dell'ordine del 2026-10-04 sono congelati in `hardware/rev-d/manufacturing/pcbway-order-2026-10-04/`.

### JLCPCB (alternativa)

Gerber + `…-BOM-JLCPCB.csv` + `…-CPL-JLCPCB.csv`. Fori di attrezzaggio: *Added by Customer* (TH1–TH3 sono già sulla scheda).

JLCPCB monta un solo lato, quindi **gli header della Mega vanno saldati a mano.**

### Prima di ordinare una nuova revisione

Stampa `…-1to1-A3-top.pdf` al 100 % e verificaci sopra i componenti veri.

## 13. Ricostruire tutto

Requisiti (versioni usate):

| Strumento | Versione | Scopo |
|---|---|---|
| KiCad | 7.0.11 | API Python `pcbnew` e `kicad-cli` |
| Python | 3 | con `shapely`, `gerbonara`, `reportlab`, `Pillow` |
| `rsvg-convert` | | immagini |
| `zip` | | archivio dei Gerber |
| arduino-cli | 1.1.1 | con arduino:avr |
| compilatore C++14 | | test sul PC (`run_tests.sh`) |
| Node.js | | facoltativo: controllo della sintassi degli script delle pagine in `run_tests.sh` |
| Freerouting 2.2.4 + Java 25 | | solo per rifare lo sbroglio da zero |

```sh
./build.sh                    # tutto in ./out: ogni hardware/rev-* (sbroglio riprodotto da build/data/routing.ses) + firmware
hardware/rev-d/build.sh       # una sola revisione, in hardware/rev-d/out (idem per hardware/rev-e)
UPDATE_REPO=1 hardware/rev-d/build.sh   # come sopra, poi aggiorna kicad/ manufacturing/ previews/ reports/ di quella revisione
REROUTE=1 FREEROUTING_JAR=/percorso/freerouting-2.2.4.jar JAVA=/percorso/java hardware/rev-e/build.sh   # sbroglio da zero (FR_TIMEOUT, predefinito 900 s)
SKIP_PCB=1 ./build.sh         # solo firmware del Mega (quello dell'ESP: firmware/tools/esp_compile.sh)
SKIP_FIRMWARE=1 ./build.sh    # solo PCB (REVS="rev-d" per scegliere le revisioni)
```

Come funziona la catena del PCB (`hardware/<rev>/build/scripts/pipeline.sh`):
1. Piazza tutti i footprint a partire dalla netlist di riferimento (`build_board.py`).
2. Scrive le classi di rete e le regole di isolamento (`make_rules.py`).
3. Pre-sbroglia i percorsi di rete, le piste di alimentazione e le zone vietate (`route_mains.py`).
4. Sbroglia con Freerouting, oppure riproduce la sessione salvata.
5. Importa la sessione (`import_ses.py`), completa i collegamenti rimasti con un router A* (`complete_routes.py`), toglie le via di uscita inutilizzate (`cleanup.py`), poi esegue il DRC finale.

`make_release.sh` poi aggiorna i dati di revisione, esporta tutto ed esegue tutte le verifiche indipendenti. `package.sh` dispone il risultato come in questo repository.

La sessione di sbroglio salvata rende la ricostruzione deterministica: una ricostruzione pulita da questo albero produce una geometria identica ai Gerber ordinati. Freerouting invece non è deterministico, quindi rifare lo sbroglio da zero dà un tracciato diverso, ma comunque verificato.

A ogni build KiCad assegna nuovi identificativi interni (`tstamp`) a tutti gli elementi della scheda, quindi in git `hardware/*/kicad/*.kicad_pcb` mostra grandi differenze anche quando non è cambiato nulla. Per giudicare una ricostruzione usa `reports/` della revisione (soprattutto `gerber-equivalence-vs-pcbway-order.txt`), non il diff testuale.

KiCad 8–10 aprono i file di KiCad 7, ma gli script sono scritti per l'API Python di KiCad 7.

## 14. Limiti noti e punti aperti

- **Passo dei fori di BZ1 (Rev D; corretto nella Rev E).** L'impronta di BZ1 della Rev D (`Buzzer_12x9.5RM7.6`) ha i fori a 7,6 mm, ma il buzzer acquistato per il montaggio, Same Sky CEM-1203(42), ha i pin a 6,5 mm (disegno del datasheet, misura confermata da PCBWay con il calibro). Sulle schede Rev D PCBWay ha piegato i pin verso l'esterno, quindi il buzzer resta un po' sollevato dalla scheda; con pin da 5,3 mm la saldatura resta corretta. La Rev E usa un'impronta a passo 6,5 mm.
- **Segno di polarità di C1 (Rev D; corretto nella Rev E).** L'impronta di C1 della Rev D (`C_Radial_D10.0mm_H12.5mm_P5.00mm`) ha due piazzole tonde uguali e nessun "+" sulla serigrafia. PCBWay l'ha montato giusto ricavando la polarità dalla BOM (piazzola 1 = +12 V, piazzola 2 = GND). La Rev E usa un'impronta polarizzata (piazzola + quadrata e segno "+").
- **Spazio per la spina USB.** La presa USB-B della Mega finisce circa 1,7 mm all'interno del bordo dello shield, e lo shield sta circa 11 mm sopra la Mega. Le spine USB voluminose potrebbero non entrare fino in fondo. In quel caso usa una spina sottile, degli header impilabili, oppure stacca la Mega per programmarla. Sopra la presa USB e il jack di alimentazione non c'è rame sullo shield.
- **Dati WS2811:** sulla scheda manca la resistenza in serie, va aggiunta da 330 Ω nel cavo ([sezione 7](#7-collegamento-dei-carichi)).
- **Blu del CIELO (D4):** è sul Timer0, quindi resta a PWM 8 bit. TRAMONTO e ALBA (e R/G del CIELO) sono su timer a 16 bit e in un firmware futuro potrebbero passare a PWM da 10–12 bit.
- **Distanza minima (Rev D; corretta nella Rev E)** di 0,202 mm (7,95 mil) sulla Rev D, mentre PCBWay indica 8 mil per il rame da 2 oz. La differenza è di 1 µm, molto al di sotto della tolleranza di incisione, ed è stata segnalata a PCBWay con l'ordine. La Rev E è sbrogliata con 0,22 mm e controllata contro gli 8 mil.
- **ERC non eseguito.** `kicad-cli` 7 non ha l'ERC; le connessioni sono dimostrate dalla parità schema ↔ PCB e dalle verifiche indipendenti.
- **I Gerber ordinati riportano revisione "C"** nell'attributo di intestazione X2 `ProjectId`, residuo del cartiglio. È solo estetico, non incide sulla produzione ed è corretto negli script. Vedi la cartella congelata dell'ordine.
- **Avvisi di annotazione:** i riferimenti `J_*` fanno segnalare a KiCad avvisi di annotazione. Sono innocui.

## 15. Sicurezza

- La zona relè (bordi superiore e destro) è a **tensione di rete** ogni volta che la rete è collegata a un morsetto, anche con il relè spento.
- Monta la scheda in una scatola chiusa e isolante.
- Proteggi con un fusibile la linea di rete che alimenta i relè.
- Stacca la rete prima di toccare la scheda.
- Tieni separati i cavi di rete da quelli a bassa tensione, con percorsi distinti.
- Prova l'hardware nuovo prima con i contatti dei relè scollegati, oppure con carichi a bassa tensione.
- Tratta qualsiasi circuito a bassa tensione collegato a un relè vicino a uno di rete con la stessa prudenza dei cavi di rete.

## 16. Storia delle revisioni

| Rev | Sintesi |
|---|---|
| A | Prima versione PCB della centralina su breadboard (revisionata, non prodotta). |
| B | Shield per Arduino Mega con relè, MOSFET e morsetti (versione precedente del repository). |
| C | Correzioni per la produzione: pin NO/NC del G5Q-1 corretti, footprint DIP-18 dell'ULN2803A, resistenza in serie al buzzer, isolamenti 6 / 5 / 2 mm, piste di alimentazione da 3 mm, fori di attrezzaggio JLCPCB, suite di verifica completa. |
| D | microSD push-push con regolatore 3,3 V e traslatore di livello; il firmware legge `PRESEPE.INI` all'avvio (con valori di default incorporati); potenziometro di bordo sostituito dal morsetto J_POT; catena CASETTE gestita nel ciclo; file per il montaggio chiavi in mano PCBWay. |
| E | (in progettazione, non ordinata) BZ1 a passo 6,5 mm, C1 polarizzato, distanza minima 0,22 mm, LED di stato su D13, punti di misura per +12V / GND / +5V / GND / +3V3, nessuna via sopra la presa USB della Mega, morsetti delle stelle J_STELLE_01 / J_STELLE_02; sbroglio nuovo. Stessi contorno, morsetti e firmware della Rev D. |

---

Licenza: non ancora scelta. Aggiungi un file `LICENSE` per definire come PSN-Presepe può essere riutilizzato.

Di **Vanni Brutto**
