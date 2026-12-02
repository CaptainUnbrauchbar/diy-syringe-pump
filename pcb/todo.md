# To-Do-Liste Platine – PCB v1.3 (nächste Iteration)

Ideen und Verbesserungen für die nächste Platinen-Revision (**PCB v1.3**, nach dem Aufbau und Test der aktuellen Platine):

## Mikrocontroller & Schnittstellen

- [ ] **Umstieg von gestecktem Pico 2 auf aufgelöteten STM32-IC + eigene SMD-USB-C-Buchse (Portfolio-Upgrade):**
  - **Motivation:** Eigenes STM32-Hardware-Design direkt auf dem Carrier-Board (Industrie-/Medizintechnik-Standard fürs Portfolio), bündige USB-C-Buchse direkt an der Platinenkante (dort, wo aktuell die USB-Fassung sitzt), deutlich geringere Bauhöhe und Wegfall der Buchsenleisten.
  - **Auswahl STM32-Typ (Mindestanforderung ≥ 256 KB SRAM wegen 134,4 KB Vollbild-Framebuffer `GFXcanvas16`):**
    - Kandidaten im gut prüfbaren **LQFP-64**-Gehäuse (0,5 mm Pitch, ~50 GPIOs):
      - **STM32F405RGT6** (Cortex-M4F, 168 MHz, 1 MB Flash, 192 KB SRAM; Klassiker mit sehr gutem JLC-Bestand)
      - **STM32G474RET6** (Cortex-M4F, 170 MHz, 512 KB Flash, 128 KB SRAM – knapp mit Vollbild-Canvas, sonst Teil-Bands)
      - **STM32H562RGT6** (Cortex-M33, 250 MHz, 1 MB Flash, **640 KB SRAM**; moderner Nachfolger der F4-Reihe mit viel RAM-Reserve)
  - **Benötigte Peripherie auf dem PCB v1.3:**
    - **USB-C-Buchse (16-Pin SMD, z. B. `TYPE-C-31-M-12`):** direkt an der Gehäusekante, mit 2 × 5,1 kΩ (`CC1`/`CC2` nach GND für 5 V / USB 2.0 Device), ESD-Schutz (`USBLC6-2SC6`) an `D+`/`D-` und `VBUS`-Erkennung (Spannungsteiler an GPIO statt Pico-`WL_GPIO2`).
    - **Eigener 3,3-V-Regler (aus `+5V`):** Da der interne 3,3-V-Regler des Pico entfällt, eigener Abwärtsregler oder LDO auf dem Board (z. B. Synchron-Buck `TLV62569DBVR` oder LDO ≥ 500 mA für STM32, Display, FRAM, INA226, HX711 und Pull-ups).
    - **Takt & Entkopplung:** 8-MHz- oder 16-MHz-SMD-Quarz (HSE, nötig für exaktes USB-Timing und präzise Schrittmotor-Raten), je ein 100-nF-Keramikkondensator pro `VDD`-Pin + 4,7 µF Sammel-Kerko, `VDDA`/`VSSA` über Ferritperle/RC-Glied gefiltert.
    - **Programmier- & Boot-Zugang:** 2×5-Pin-SWD-Stecker (1,27 mm Cortex-Debug oder 4-Pin-JST/Stiftleiste: `SWDIO`, `SWCLK`, `NRST`, `GND`, `3V3`, optional `SWO`) + `BOOT0`-Taster (oder Jumper) für den eingebauten ROM-USB-DFU-Bootloader über die USB-C-Buchse.
  - **Schaltungsvereinfachung durch LQFP-64 (~50 GPIOs):**
    - Der **I²C-Port-Expander `TCA9555` (`0x20`) kann komplett entfallen**: Tastenmatrix (3×2), `~INT` (LTC2955), `CHG_STAT` (BQ24133), `INA_ALERT`, `WDT_EN` (STWD100), `ALM_SET`/`ALM_CLR`/`ALM_STATE` und die rote Duo-LED (`LED_RED`, jetzt ebenfalls mit echter Hardware-PWM dimmbar!) können direkt an freie STM32-Pins angeschlossen werden.
    - Kein RP2350-ADC-Erratum E9 mehr; zudem steht die interne Referenzspannung (`VREFINT`) zur Selbstüberwachung der 3,3-V-Schiene zur Verfügung.
  - **Firmware- & Simulator-Anpassungen für v1.3:**
    - Hardware-Abstraktion (`hw/`) für STM32: Schrittmotor-ISR über Hardware-Timer (`TIM2`/`TIM5`, 32-Bit), Display-SPI mit DMA, Reset-Ursache über `RCC->CSR`, überlebende Reboot-Marker (`INFU`/`CHRG`) in den Backup-Registern (`RTC->BKP0R`/`BKP1R`, mit `PWR_EnterBkUpAccess`) statt `watchdog_hw->scratch`.

## Display

- [ ] **Großes Bar-Display statt 2,4″ (nächste Platine, vom Nutzer „v3“ genannt; Entscheidung 28.10.2026):** Auf v2 kommt
  vorerst ein 2,4″ ST7789 (320 × 240, SPI) an J2. Für die nächste Platine soll ein breites Bar-Display möglich werden,
  bevorzugt **4,58″ IPS 960 × 320** mit kapazitivem Touch: BuyDisplay ER-TFT4.58-1, ST7701S, RGB 18 Bit + 3-Draht-SPI,
  Modul 117,9 × 40,4 × 2,0 mm, aktiv 110,3 × 36,8 mm, Touch GT911. Begründung, Messungen, Bilder, Varianten:
  `docs/Vorschlag_Touchdisplay.md`.
  - **Warum v2 das nicht kann:**
    - An J2 liegen nur SCK, MOSI, DC, RES, CS (GP10/11/18/19/22), kein MISO.
    - Versorgung nur 3,3 V vom Regler des Pico (empfohlen ≤ 300 mA Last); kein I²C am Stecker (nur TP10/TP11).
    - Alle 26 GPIOs sind belegt, und das Panel braucht RGB (über 20 Leitungen).
  - **Ansteuerung, eine davon wählen:**
    1. **EVE BT817** (LCSC/JLC C3228597, DigiKey) auf der Platine oder einer Pultplatine: 12-MHz-Quarz, NOR-Flash für
       Schriften und Bilder, LED-Treiber, 40-pol. FPC fürs Panel, 6-pol. FPC für den Touch. Der Pico (oder STM32)
       spricht SPI oder QSPI.
    2. **ESP32-S3** als Bedienprozessor (RGB, PSRAM, LVGL) über UART; zweite Firmware.
    3. Bei einem STM32 mit LTDC (z. B. STM32U5 oder H7; der STM32H562 hat keins, prüfen) das RGB-Panel direkt treiben.
       Siehe Punkt „Umstieg auf STM32“.
  - **Anforderungen an den Displaystecker:**
    - eigene **+5-V-Versorgung** mit eigener Sicherung (≥ 500 mA) und eigener 3,3-V-Regler fürs Display, getrennt vom
      Analogteil der Wägezelle (HX711 heute am selben 3,3-V-Netz);
    - SPI **mit MISO**, CS, Reset/PD, INT;
    - I²C für den Touch;
    - PWM fürs Hintergrundlicht.
  - **Gehäuse:** Pult und Öffnung für 117,9 × 40,4 mm (+ Touchglas); D01 und D27 bleiben.
  - **Firmware:** alle Bildschirme für 960 × 320 neu (mit EVE: Zeichenlisten statt Bildpuffer, Touch über Tags).

## Audio / Signalgeber

- [ ] **Passiver Schallwandler (Piezo / magnetischer Buzzer) für mehrstimmige Töne und Melodien (`GP28`):**
  - **Hintergrund:** Auf der aktuellen Platine (`Plan_Carrier_v2.md` Abschnitt 3.10) teilen sich die normalen Firmware-Töne (`GP28` über `Q1`/`Q_BZ1`) und der analoge Stromausfall-Alarm (`Q_PF` aus den Speicher-Elkos `C_SC1–C_SC3`) über die Doppel-Schottkydiode `D_BZ1` (`BAT54C`) einen einzelnen **aktiven** Piezo (`GPD14075YB-3V` mit integriertem Oszillator). Dadurch kann die Hardware bei reiner Gleichspannung nur eine feste Tonhöhe erzeugen.
  - **Ziel für PCB v1.3:** Einen **passiven Schallwandler** (passiver Piezo oder magnetischer SMD-Transducer mit Freilaufdiode) für den PWM-Ausgang am Pico (`GP28`) vorsehen, damit mehrstimmige Töne wie der **Dreiklang-Begrüßungsgong beim Einschalten** (A5 → C#6 → E6) und die **umgekehrte Tonfolge beim Ausschalten** (E6 → C#6 → A5) sowie abgestufte Hinweis-/Alarmtöne direkt über `analogWriteFreq()` / PWM auf der Hardware abgespielt werden können.
  - **Optionen für die Schaltung in v1.3:**
    1. **Getrennte Schallwandler:** Aktiver Piezo bleibt exklusiv am analogen Stromausfall-Alarm (`C_SC1–C_SC3` → `Q_PF`, braucht keinen Oszillator), und `GP28` treibt einen eigenen kleinen passiven Schallwandler (mit Selbsttest über Strom-/Rückkopplung oder akustische Prüfung).
    2. **Ein einzelner passiver Schallwandler für beides:** Falls weiterhin nur ein Bauteil bestückt werden soll, bekommt der analoge Stromausfall-Zweig (`ALM_BUS`) einen einfachen Rechteck-Oszillator (z. B. Schmitt-Trigger-Inverter `74LVC1G14` mit RC-Glied auf ~2,7–3,2 kHz), der den passiven Schallwandler im Stromausfall-Fall aus den Speicher-Elkos taktet (`D_BZ1` entfällt bzw. führt PWM-Pfad und Alarm-Oszillator zusammen).

## Stromversorgung & Einschalt-Zuverlässigkeit (Befund 28./29.11.2026)

- [x] **v2-Muster-Mod gegen `RT6154`-Kaltstart-/Einschalt-Hänger & `LTC2955`-Selbsthaltefalle (am v2-Muster unter langen Stresstests in allen Zuständen verifiziert):**
  - **Befund (30.10. & 28.11.2026):**
    1. Beim kalten Einstecken von USB (`VSYS = 0 V`) und beim schnellen Ein-/Ausschalten am Akku lief `3V3_EN` (Pin 37, interner Teiler `100 kΩ / 150 kΩ` an `VSYS`) zu früh während der noch steigenden `VSYS`- bzw. `+5V`-Rampe (`TPS54302` 5-ms-Soft-Start + `Q_SW1`-Anlauf) hoch. Der onboard `RT6154` des Pico 2 W verhakte sich reproduzierbar in einem hochohmigen ~50-Ω-Zustand (`+3.3V ≈ 1,73–1,99 V`, alle ICs kalt, Backlight & Pico-LED aus, Windows `USB\VID_0000&PID_0002` Fehler 43). `100 nF` (`τ = 6 ms`) reichten zwar für 10/10 kaltes USB-Stecken, kippten aber am Akku im schnellen Ein/Aus-Test (~1 von 5–6 Zyklen), weil `3V3_EN` genau am Rand des 5-ms-Soft-Starts des `TPS54302` auslöste.
    2. **Selbsthaltefalle am `LTC2955`:** Weil `R_KILL1` (`10 kΩ`) `PWR_KILL` direkt an `+3.3V` zieht und die `V_KILL`-Schwelle bei nur `0,80 V` liegt (`0,76–0,84 V`), hielt selbst ein hängendes `+3.3V = 1,794 V` den `LTC2955` dauerhaft EIN (`VSYS_SW = 11,4 V`, `+5V = 5,22 V`), sodass das Gerät eingefroren blieb, bis der Akku getrennt bzw. `3V3_EN` kurz auf `GND` gezogen wurde.
  - **Endgültige verifizierte 2-Schicht-Lösung direkt am Pico 2 W (Akku-, USB-, Hard-Off- & Watchdog-Stresstests alle bestanden):**
    - **`1 µF` Keramik** zwischen **Pico Pin 37 (`3V3_EN`)** und **Pin 38 (`GND`)** *(ersetzt `100 nF`)*: verzögert den `RT6154`-Start auf **~28 ms** (`τ = 60 ms`), sicher hinter dem `5-ms`-Soft-Start des `TPS54302` und mit > 270 ms Reserve zur `304-ms`-Blanking-Zeit des `LTC2955`.
    - **`4,7 kΩ` Entladewiderstand** zwischen **Pico Pin 39 (`VSYS`)** und **Pin 38 (`GND`)**: entlädt `VSYS` nach dem Abschalten/Abziehen schnell unter `0,4 V` (`0 µA` Ruhestrom am Akku, weil `D1` sperrt; im Betrieb ~1 mA).
    - **`5,6 kΩ` (oder `4,7 kΩ`) Pull-down** zwischen **Pico Pin 16 (`GP12` / `PWR_KILL`)** und **Pin 18 (`GND`)**: Sicherheitsnetz gegen die Selbsthaltefalle – fällt `+3.3V` auf `~1,80 V` (max `1,99 V`), sinkt `PWR_KILL` auf `0,54–0,71 V < 0,76 V` → `LTC2955` schaltet `Q_SW1` nach `512 ms` automatisch ab. Im Watchdog-Reset (`+3.3V = 3,30 V`, `GP12` hochohmig/~50 kΩ PD) bleibt `PWR_KILL` bei `0,99–1,11 V > 0,84 V` → weiter 100 % reset-fest.
    - *Optional:* **`1N4148`** (Anode Pin 37 `3V3_EN` → Kathode Pin 39 `VSYS`) entlädt den `1-µF`-Kondensator beim Abschalten/USB-Abziehen in `< 2 ms`.
- [x] **Endabnahme am v2-Muster (29.11.2026):** Lange Stresstests in allen Zuständen (schnelles Ein/Aus am Akku, kaltes USB-Stecken, Hard-Off, Watchdog-Reset) bestanden – kein Hänger mehr aufgetreten.
- [ ] **Eigener 3,3-V-Regler mit sauberem UVLO/Soft-Start & schneller Rail-Entladung (PCB v1.3 / v3):**
  - Beim Umstieg auf STM32 (bzw. eigenem 3,3-V-Regler aus `+5V`) definierten `EN`-UVLO-Teiler (erst einschalten, wenn `+5V` sicher stabil über ~4,3 V liegt, mit Hysterese bzw. Verzögerung > 20 ms) sowie definierten Entladepfad vorsehen, damit beim schnellen Ein-/Ausschalten nie ein Einschalt-Hänger entstehen kann.
- [ ] **`LTC2955` `PWR_KILL`-Unterspannungsschutz gegen Selbsthaltefalle (PCB v1.3 / v3):**
  - **Lösung für v1.3 / v3:** Dedizierten Open-Drain-Spannungsmonitor (Reset-Supervisor mit ~2,63 V Schwelle, z. B. `APX803S-26` / `TPS3809` / `NCP302`) parallel an `PWR_KILL` setzen (oder zumindest Spannungsteiler wie am v2-Muster) → fällt `+3.3V` jemals unter ~2,6 V, zieht der Supervisor `PWR_KILL` auf `GND` und der `LTC2955` schaltet `Q_SW1` innerhalb von 60 µs automatisch ab (während des normalen Einschaltens greift die 512 ms Blanking-Zeit des `LTC2955`), während Watchdog-Resets bei intakten 3,3 V weiterhin reset-fest bleiben.
- [ ] **`LTC2955` `PB`-Leitung zum Bedienfeld entstören (PCB v1.3 / v3):**
  - Auf v2 hängt das Bedienfeld-Kabel (`J_PWR1`) direkt am `PB`-Pin (nur interner `900-kΩ`-Pull-up). Für v1.3 / v3 gemäß `LTC2955`-Datenblatt Fig. 11/12 einen externen **`10-kΩ`-Pull-up** (nach `VIN` bzw. `VLDO`/geschaltet) bzw. **`5,1 kΩ` + `100 nF`** RC-Filter direkt am `PB`-Pin vorsehen, um Kontaktprellen und Einkopplungen auf der Tasterleitung sicher zu unterdrücken.
- [ ] **`INA226`-Eingangsschutz (PCB v1.3 / v3):** `10 Ω` Vorwiderstände an `IN+`/`IN-` (TI-Datenblattempfehlung gegen hohe `dV/dt`-Transienten).

## Mechanische Anpassungen

- PCB Umriss fräsbar machen (z. B. 2 mm Radius an den Ecken, keine scharfen Kanten) für bessere Fertigung und Montage.

## HX711

- Direkt auf pcb integrieren um platz zu sparen?                        