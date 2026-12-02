# Anleitung 11: Ein Summer für alles, kleinere Speicher-Elkos

Stand 13.10.2026. Schaltplanänderung während der Platzierung (Anleitung 10). Gleicher Aufbau wie die Anleitungen 1–9:
**Worum es geht**, **Ausführen**, **Kontrolle**. Rechnung und Begründung: `../Plan_Carrier_v2.md` Abschnitt 3.10.

| Teil | Was | Blatt |
|---|---|---|
| A | Speicher-Elkos: 3 × 2200 µF / 10 V (Ø 10 × 16) statt 2 × 6800 µF (Ø 12,5 × 25) | Power_Fail_Alarm |
| B | Hauptsummer BZ1 (Stecker) entfällt, der Alarm-Piezo BZ_ALM1 piept auch für normale Meldungen | LowPassFilter, Power_Fail_Alarm |
| C | LCSC-Nummern, ERC, Netzliste | alle |

Neue Teile: BAT54C (C37704, Preferred: keine Extended-Gebühr), AO3401A und 10 kΩ (beide Basic, schon in der
Stückliste), 3 Elkos Rubycon 10PX2200MEFC10X16 (C136023, von Hand). Es entfallen BZ1 (JST-XH 2P) und D2 (1N4148W).

---

## Schritt 0 – Vorbereitung

1. In KiCad **Leiterplatte speichern**, dann `git add pcb && git commit -m "PCB v2: Platzierung begonnen"`.
2. Schaltplan-Editor öffnen.

---

## Teil A – Speicher-Elkos (Blatt Power_Fail_Alarm)

**Worum es geht:**
- Die Elkos Ø 12,5 × 25 mm passen nirgends gut auf die Platine.
- Neu: **3 × Rubycon 10PX2200MEFC10X16**, 2200 µF / 10 V, Ø 10 mm, 16 mm hoch (laut Datenblatt bis 17,5 mm mit
  Wulst), Raster 5 mm. Datenblatt: `../datasheets/Rubycon_PX_10PX2200MEFC10X16.pdf`.
- Sie passen in Zone A (19 mm) und seit `D05_Korrektur_2` auch in Zone C unter dem Mitnehmer (17,4 mm, X 70–154).
- Zusammen 6,6 mF statt 13,6 mF. Der Alarm piept damit ≈ 3–4 s statt 7–9 s (festgelegt 13.10.2026: Die Dauer ist
  nicht wichtig).

**Ausführen:**
1. C_SC1 → **E**:
   - Wert `2200uF 10V`
   - Footprint `Capacitor_THT:CP_Radial_D10.0mm_P5.00mm`
   - Feld `LCSC_Hand`: Inhalt löschen (das Skript trägt in Teil C die neue Nummer ein).
2. C_SC2 genauso.
3. C_SC2 kopieren (**Strg+C**, **Strg+V**), als **C_SC3** daneben setzen und wie die anderen beiden anschließen:
   Pluspol an das Netz **VSC**, Minuspol an **GND**.

**Kontrolle:** Drei gleiche Elkos parallel zwischen VSC und GND. Alle drei mit `2200uF 10V` und dem D10-Footprint.

---

## Teil B – Ein Summer für alles

**Worum es geht:**
- Bisher gab es zwei Summer:
  - BZ1: Stecker für einen externen Hauptsummer an +5 V, geschaltet von Q1 (GP28) nach Masse.
  - BZ_ALM1: Piezo auf der Platine, nur für den Stromausfall-Alarm. Strom aus den Speicher-Elkos über Q_PF und JP_ALM1.
- Neu piept **BZ_ALM1 für beides**. Die beiden Quellen kommen über eine **Doppel-Schottkydiode BAT54C** (gemeinsame
  Kathode) zusammen:
  - **Normal:** GP28 → Q1 zieht das Gate des neuen P-FETs **Q_BZ** (AO3401A) nach Masse → Q_BZ schaltet +5 V →
    Diode 1 → Piezo.
  - **Stromausfall:** wie bisher Speicher-Elkos → Q_SC → Q_PF → JP_ALM1 → Diode 2 → Piezo.
- Die Dioden sind nötig, damit kein Weg in die falsche Richtung leitet:
  - Diode 1: Ohne sie würden die Speicher-Elkos beim Alarm über die Body-Diode von Q_BZ die tote +5-V-Schiene speisen.
  - Diode 2: Ohne sie würde ein normaler Piepton über die Body-Diode von Q_PF die Alarmschiene ALM_BUS anheben und die
    Merkschaltung schärfen.
- Die Firmware bleibt gleich: GP28 high = Ton.
- Der Alarm ist nicht mehr ganz redundant (ein Piezo für beides). Dafür piept die Firmware beim Einschalten kurz und
  zeigt so, dass der Piezo funktioniert (Plan 3.10, Firmware-Pflicht).

**Ausführen:**
1. **Blatt LowPassFilter:**
   1. **BZ1 löschen** (Stecker J_BUZZER) und **D2 löschen** (Freilaufdiode, beim Piezo nicht nötig).
   2. Q1, R8 und R9 bleiben. Q1 Drain ist jetzt frei.
   3. Neuen P-FET einfügen: Q_SC1 vom Blatt Power_Fail_Alarm kopieren (AO3401A, SOT-23) oder **A** → `AO3401A`.
      Referenz **Q_BZ1**.
      - **Source** → +5V
      - **Gate** → Drain von Q1
      - **Drain** → neues globales Label **`BZ_5V`** (Strg+L, Form „Passiv“)
   4. Widerstand **R_BZG1** einfügen (Wert `10k`, Footprint `Resistor_SMD:R_0603_1608Metric`) zwischen **Gate von Q_BZ1**
      und **+5V**. Er hält Q_BZ1 aus, solange Q1 nicht leitet.
   5. Optional: Netz zwischen Q1 Drain und Gate Q_BZ1 lokal `BZ_G` benennen (macht die Netzliste lesbarer).
2. **Blatt Power_Fail_Alarm:**
   1. Die Leitung zwischen **JP_ALM1 Pin 2** und **BZ_ALM1 Pin 1 (+)** löschen.
   2. **D_BZ1** einfügen: **A** → `BAT54C` (Bibliothek Diode, Footprint `Package_TO_SOT_SMD:SOT-23`).
      Im Symbol prüfen: Pin 3 ist die gemeinsame Kathode (K), Pins 1 und 2 sind die Anoden.
      - **Pin 1 (Anode 1)** → globales Label **`BZ_5V`**
      - **Pin 2 (Anode 2)** → **JP_ALM1 Pin 2**
      - **Pin 3 (Kathode)** → **BZ_ALM1 Pin 1 (+)**
   3. BZ_ALM1 Pin 2 bleibt an GND.
3. Im Blatt Power_Fail_Alarm den Text am Summer anpassen, z. B. „Summer für Alarm und Meldungen“.

**Kontrolle:**
- Q_BZ1: S = +5V, G = Q1 Drain + R_BZG1, D = BZ_5V.
- D_BZ1: Pin 1 = BZ_5V, Pin 2 = JP_ALM1, Pin 3 = BZ_ALM1 +.
- Auf dem Blatt LowPassFilter gibt es keinen Summer und keinen Stecker mehr.

---

## Teil C – LCSC-Nummern, ERC, Netzliste

1. Schaltplan speichern, **KiCad schließen** (Schaltplan und Leiterplatte, keine `~*.lck`-Dateien mehr).
2. Im Ordner `diy-syringe-pump`, zuerst Probelauf:
   ```
   for f in pcb/pump_carrier_pcb/*.kicad_sch; do python pcb/tools/lcsc_eintragen.py "$f"; done
   ```
   Erwartet: C_SC1–C_SC3 → `LCSC_Hand` C136023, D_BZ1 → C37704, Q_BZ1 → C15127, R_BZG1 → C25804, keine Zeile
   „UNBEKANNT“. Dann dasselbe mit `--write` am Ende.
3. KiCad öffnen, **ERC**: keine Fehler. Die Warnung „Globales Label kommt nur einmal vor“ darf es für `BZ_5V` nicht
   geben (zwei Stellen).
4. Mir Bescheid geben: Ich prüfe die Netzliste über `kicad-cli`.
5. **Leiterplatte → Aus Schaltplan aktualisieren (F8):** BZ1 und D2 verschwinden, C_SC3, Q_BZ1, R_BZG1 und D_BZ1 kommen
   dazu, C_SC1/C_SC2 bekommen den kleineren Footprint.
6. `git add pcb && git commit -m "PCB v2: ein Summer, Speicher-Elkos 3 x 2200 uF (Anleitung 11)"`.

**Platzierung (Anleitung 10, Teil 6.4):**
- Speicher-Elkos stehend in Zone A, B oder in Zone C (X 70–154). In Zone C bleibt über ihnen ≈ 0,9 mm Luft zum
  Mitnehmer, wenn sie ganz aufsitzen.
- BZ_ALM1 so, dass er gut hörbar ist (nicht unter dem Pico, nicht unter einem Modul). Am Muster prüfen, ob man ihn durch
  das geschlossene Gehäuse laut genug hört.
