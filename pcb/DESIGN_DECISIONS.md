# Designentscheidungen – DIY Perfusor Carrier Board v2

Stand 15.10.2026 (Schaltplan v2 fertig und geprüft, Korrekturen aus dem Review 14.10. nach Anleitung 12 eingebaut,
Layout begonnen).
Kurzfassung der festgelegten Entscheidungen. Herleitung, Rechnungen und Stückliste stehen in `Plan_Carrier_v2.md`
(Abschnittsnummern in Klammern), die Zeichenschritte in `alt/` (Anleitungen 1–9, erledigt). Der Text von v1 (12-V-Ladenetzteil,
Ideal-Diode mit AO3401A, Schiebeschalter) ist überholt und nur noch in der Git-Historie (bis Commit `3c59062`).

---

## 1. Systemarchitektur

- **Konzept:** Trägerplatine für Pico 2 W, BTT TMC2209 und HX711 (gesteckt), dazu Laden, Akkuschutz, Ein/Aus,
  Überwachung und Stromausfall-Alarm auf der Platine. Ersetzt den Halter D17, keine fliegenden Leitungen im Gehäuse.
- **Fertigung:** **4 Lagen** (JLC04161H-7628, 1,6 mm: F.Cu Signale, In1 GND, In2 Versorgung, B.Cu Signale), JLCPCB mit
  SMD-Bestückung als Economic PCBA (geht auch mit 4 Lagen), 5 Leiterplatten, davon 3 bestückt. 135 SMD-Teile bestückt JLC (Feld `LCSC`), 39 Teile lötest du
  selbst (Feld `LCSC_Hand`): 13 SMD-Teile je Board aus Gruppe 1 + 2 und alle THT-Teile (6, 8).
- **Umriss:** bis 111 × 53,5 mm auf den 4 Domen von D01, Höhenzonen vorn 19 mm, Mitte 40 mm, unter dem Mitnehmer
  5,4 mm (`Platine_v2_Umriss.dxf`, `Platine_v2_Zonen.dxf`, `../docs/Vorschlag_Akku_Platine_Bedienfeld.md` Abschnitt 4).
- **Blätter:** Hauptblatt, StepDown, Buzzer (bis Anleitung 11 „LowPassFilter“), Charge_PowerPath, Battery_BMS, Power_Switch, Monitoring,
  Power_Fail_Alarm, Input Management.

```
15 V Netzteil ─ F1 Polyfuse ─ TVS ─► BQ24133 (Laden + Power-Path) ─► VSYS_PP
                                          │
LiPo 3S ─ F_BAT1 5 A ─ Shunt INA226 ─────┘ (BATFET)
   └ BAT_NEG ─ BQ77915 (CHG/DSG-FETs, Balancing) ─ GND

VSYS_PP ─► LTC2955 + P-FET (Ein/Aus-Taster) ─► VSYS_SW ─► TMC2209 (VMOT)
                                                  └──────► TPS54302 ─► +5V ─► Pico VSYS, Servos, Summer
```

## 2. Stromversorgung (3.1–3.8)

| Baustein | Entscheidung |
|---|---|
| Netzteil | Mean Well GSM36E15-P1J, 15 V / 2,4 A, medizinisch (2 × MOPP), Hohlstecker 5,5/2,1 an der Rückwand → J3 |
| Akku | Gens ace 3S1P 1100 mAh LiPo, XT30 (J14, Pin 1 = BAT_NEG) über Adapter Deans → XT30, Balancer JST-XH 4P (J15) |
| Laden + Power-Path | TI BQ24133: Ladestrom 0,58 A, Eingangsstrom 2,05 A, Timer 4,4 h, TS-NTC 103AT (Laden 1,5–45 °C) |
| Überspannung | OVPSET-Teiler 47 kΩ / 4,7 kΩ → Abschaltung 17,6 V (16,7–18,5 V). Sicherer Wert, solange das Netzteil nicht gemessen ist |
| Akkuschutz | TI BQ7791501 auf der Platine: OV 4,25 V, UV 2,8 V je Zelle, Balancing, Shunt 5 mΩ, Low-Side-FETs AO4406A |
| Sicherung | Kfz-Mini-Flachsicherung 5 A (Littelfuse 0297005), direkt eingelötet (Anleitung 8) |
| Ein/Aus | ADI LTC2955-2 mit P-FET AO4407A: kurzer Druck → INT an die Firmware, 5,3 s → hart aus; KILL von GP12; schaltet beim Einstecken des Netzteils ein (Ladeanzeige), ON-Teiler an VIN_F hinter F1 und TVS (verpolfest). 3 × bei JLC vorbestellt (wie der BQ7791501) |
| 5 V | TPS54302 aus VSYS_SW, 13 kΩ → 5,18 V, Eingang 2 × 10 µF / 50 V in 1206, Spule FXL0630 10 µH. Feed-Forward 68 pF parallel zu R6, 100 nF am Ausgang, EN-Teiler 330 kΩ / 68 kΩ (Start ≈ 7 V, Stopp ≈ 6 V) |
| 3,3 V | Regler des Pico, versorgt die ganze Logik |
| Messung | INA226 am 20-mΩ-Shunt (Strom, Spannung, Ladungszählung). Zweiter Kanal VBAT_SENSE (1 MΩ / 220 kΩ an GP26) an BAT_POS vor der Sicherung: Vergleich mit VBUS des INA226 zeigt eine durchgebrannte Sicherung. VIN_SENSE an GP27 mit 1 MΩ / 220 kΩ. ~ALERT des INA226 an P16 |

## 3. Überwachung und Ausfallsicherheit (3.9–3.11)

- **Watchdog** STWD100 (1,6 s) an RUN, Kick von GP20, freigegeben über WDT_EN (Expander P12, Pull-up = aus).
  RUN mit 10 kΩ nach 3,3 V und 100 nF nach GND entstört (R_RUN1, C_RUN1).
- **TMC-EN mit 10-kΩ-Pull-up:** Ohne aktives Signal (Reset, Absturz) ist der Motor aus.
- **Port-Expander** TCA9555 (0x20) an I²C0 (GP16/17): Tastenmatrix P00–P04, CHG_STAT P10, PWR_INT P11, WDT_EN P12,
  ALM_SET/ALM_CLR/ALM_STATE P13–P15, INA_ALERT P16, LED_RED P17; P05–P07 frei. Tastenspalten über 1 kΩ an J8,
  Zeilen, INA_ALERT und ALM_STATE mit 10 kΩ nach 3,3 V.
- **FRAM** FM24CL64B (0x50): Infusionsfortschritt, Zyklenzähler, Fehlerprotokoll.
- **Stromausfall-Alarm:** Merkschaltung mit Piezo BZ_ALM1, gespeist aus 3 × 2200 µF / 10 V (C_SC1–C_SC3, Ø 10 × 16,
  Anleitung 11). Piept ≈ 3–4 s, wenn +5 V während einer Infusion wegfällt; bei geordnetem Ausschalten still.
  N-FETs der Merkschaltung AO3400A (wie Q1, vorher 2N7002).

## 4. Module und Signale (3.12)

- **Pico 2 W** auf zwei 1×20-Buchsenleisten, Versorgung über VSYS mit Schottky-Diode D1. Antennenbereich ohne Kupfer.
- **BTT TMC2209 v1.3** (J12/J13): UART über GP8 mit 1 kΩ und GP9 direkt an Pin 4, Pin 5 offen. Motorausgänge
  A2/A1/B1/B2 wie auf dem Modul beschriftet → J9.
- **HX711** (J10/J11) an 3,3 V, Wägezelle an J1.
- **Display** ST7789 an SPI1 (GP10/11), CS GP22, RES GP18, DC GP19 → J2.
- **Eingänge** (Blatt Input Management): Endschalter links/rechts (GP21/GP15, Öffner), Flansch (GP14), Start/Stopp
  (GP13) je mit 10 kΩ Pull-up am Stecker und RC-Filter 1 kΩ / 100 nF am Pico. Endschalter am Öffner (C–NC):
  Kabelbruch = „ausgelöst“. Flanschschalter am Schließer (C–NO, schließt bei sitzender Spritze nach GND): Kabelbruch =
  „Spritze fehlt“, Firmware `FLANGE_ACTIVE_HIGH = false` (festgelegt 15.10.2026, vorher auch an NC).
- **Servos** an J7 über Polyfuse F_SERVO1 (1,5 A) und 1 kΩ in den Signalleitungen (GP5, GP0).
- **Summer** an GP28 allein (Netz BUZZER) über 10 kΩ aufs Gate von Q1, 100 kΩ Pull-down. Seit Anleitung 11 **ein
  Summer für alles:** Q1 schaltet über den P-FET Q_BZ1 (Gate 10 kΩ an +5V) +5 V auf den Piezo BZ_ALM1; Normalweg und
  Alarmweg über die Doppel-Schottkydiode D_BZ1 (BAT54C), im Normalweg R_BZ1 0 Ω als Platz für einen Vorwiderstand.
  BZ1 (Stecker) und D2 entfallen. Firmware: Selbsttest-Ton beim
  Einschalten. **Rote Bedienfeld-LED an P17** des Expanders über R3 22 kΩ (ein/aus statt PWM). Der Tiefpass (C8) entfällt.
- **Inbetriebnahme:** Testpunkte TP1–TP17 (u. a. BAT_NEG und die Gates der BMS-FETs), Jumper JP_ALM (Alarm-Summer),
  JP_AUTOON (Auto-Ein), JP_WDT (Watchdog → RUN), gesteckt = Betrieb; Reset-Taster SW_RST1 an RUN.

## 5. Steckverbinder

| Ref | Funktion | Typ |
|---|---|---|
| J1 | Wägezelle | JST-XH 4P |
| J2 | Display | JST-XH 8P |
| J3 | Netzteil 15 V | Schraubklemme 5,08 mm |
| J4 / J5 / J6 | Endschalter links / rechts, Flansch | JST-XH 2P |
| J7 | Servos vorn und hinten (gemeinsam) | JST-XH 4P |
| J8 | Bedienfeld (Matrix, Start/Stopp, LEDs) | JST-XH 10P |
| J9 | Schrittmotor | JST-XH 4P |
| J14 | Akku | XT30U-M |
| J15 | Balancer (Pin 1 = B−, Pin 4 = B+ rot) | JST-XH 4P |
| J_PWR1 | Ein/Aus-Taster | JST-XH 2P |
| J_NTC1, J_NTC_BMS1 | NTC am Akku für Lader und BMS | JST-XH 2P |

## 6. Stand

- Schaltplan fertig (13.10.2026): Anleitungen 1–9 umgesetzt, alle Befunde des Prüfberichts erledigt, LCSC-Felder
  vollständig, ERC ohne Fehler.
- Anleitung 11 (13.10.) und Anleitung 12 (15.10., Review-Korrekturen) umgesetzt und geprüft: 214 Bauteile, ERC ohne
  Fehler, LCSC-Felder vollständig. Offen: Leiterplatte aus Schaltplan aktualisieren (F8).
- Nächster Schritt: Layout. Dabei J15 im Bestückungsdruck mit „B− B1 B2 B+ (rot = B+)“ beschriften und die Jumper mit
  „gesteckt = Betrieb“.
