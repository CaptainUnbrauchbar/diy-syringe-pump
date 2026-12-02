# Einkaufsliste: Teile zum Selbstlöten und Zubehör (Carrier-PCB v2)

Stand 13.10.2026 abends (3 bestückte Boards, Anleitungen 8, 9 und 11 eingerechnet). JLC bestückt alle SMD-Teile außer den 13 je Board aus Abschnitt A2;
hier steht nur, was du selbst lötest oder außerhalb der Platine brauchst.
Preise: LCSC-Einzelpreise am 12.10.2026 (Abfrage `pcb/tools/jlc_teile.py`), ohne Gewähr.
LCSC hat bei Centartikeln oft Mindestmengen (5–100 Stück); das ändert die Summe nur um ein paar Cent bis 2 \$.

## Empfehlung Händler

1. **LCSC, zusammen mit der JLC-Bestellung verschickt.**
   - LCSC und JLC gehören zusammen. Eine LCSC-Bestellung lässt sich an die JLC-Bestellung anhängen und kommt im **selben Paket**.
   - Statt eines zweiten Pakets kostet das nur etwas mehr Porto für das zusätzliche Gewicht.
   - Ablauf laut LCSC-FAQ: JLC-Bestellung zuerst aufgeben, dann bei LCSC an der Kasse „mit JLCPCB-Bestellung kombinieren“ wählen.
   - Gleiche Währung und gleiches Kundenkonto. Die kombinierte Bestellung lässt sich danach nicht mehr trennen.
   - Klappt das nicht: LCSC einzeln mit „Global Direct Standard Line“. Dabei sind Steuern laut LCSC schon enthalten.
   - **Alles in Abschnitt A, A2 und B gibt es bei LCSC**, für 3 Boards zusammen etwa **27–31 \$**.
2. **Netzteil in Deutschland** (Medizin-Netzteil, Euro-Stecker; nicht bei LCSC):
   - Mean Well GSM36E15-P1J, gefunden ab etwa 15,70 € (Fortec Power), bei Amazon etwa 29 €.
   - Versandkosten der Händler vor dem Bestellen vergleichen.
3. **Deans→XT30-Adapterkabel:** Das gibt es nicht bei LCSC. Fertig konfektioniert im RC-Fachhandel oder bei Amazon (wenige Euro).
   Den Akku selbst nicht umlöten.

**Bestelldatei:** `LCSC_Bestellung_Handbestueckung.csv` enthält A, A2 und B mit den Mengen auf die LCSC-Mindest- und
Staffelmengen aufgerundet (Bestand und Preise geprüft 17.10.2026, zusammen ≈ 39 \$). Hochladen im LCSC-BOM-Tool.

## A – Auf die Platine (von Hand gelötet)

**Mengen für 3 bestückte Boards** (5 Leiterplatten, 3 davon bestückt; Entscheidung 13.10.2026), mit etwas Reserve.

| Teil | Wofür | je Board | Menge | LCSC | ca. \$/Stk |
|---|---|---|---|---|---|
| Buchsenleiste 1×20, 2,54 mm, 8,5 mm hoch | Pico (A1, zwei Leisten) | 2 | 6 | C22373906 | 0,20 |
| Buchsenleiste 1×8, 2,54 mm | TMC2209 (J12, J13) | 2 | 6 | C42431840 | 0,11 |
| Buchsenleiste 1×6, 2,54 mm | HX711 (J10) | 1 | 3 | C40877 | 0,09 |
| Buchsenleiste 1×4, 2,54 mm | HX711 (J11) | 1 | 3 | C2718488 | 0,08 |
| JST B2B-XH-A (2-polig, Original JST) | J4, J5, J6, J_NTC1, J_NTC_BMS1, J_PWR1 (BZ1 entfällt, Anleitung 11) | 6 | 20 | C158012 | 0,04 |
| JST B4B-XH-A | J9 Motor, J1 Wägezelle, J7 Servos, J15 Balancer | 4 | 13 | C144395 | 0,06 |
| JST B8B-XH-A | J2 Display | 1 | 3 | C157972 | 0,15 |
| JST B10B-XH-A | J8 Bedienfeld | 1 | 3 | C144400 | 0,18 |
| AMASS XT30U-M | J14 Akku | 1 | 3 | C99101 | 0,23 |
| Schraubklemme 2-polig 5,08 mm (KF128) | J3 Netzteil-Eingang | 1 | 3 | C474952 | 0,19 |
| Elko 100 µF / 35 V, 6,3 × 11 mm, RM 2,5 | C2 (TMC), C_IN1 (Lader-Eingang) | 2 | 7 | C165537 | 0,09 |
| Elko 470 µF / 10 V, 8 × 11,5 mm, RM 3,5 | C1 (Servos) | 1 | 4 | C350136 | 0,09 |
| Elko 2200 µF / 10 V, Rubycon 10PX2200MEFC10X16 (Ø 10 × 16 mm, RM 5) | C_SC1–C_SC3 Stromausfall-Alarm (Anleitung 11) | 3 | 10 | C136023 | 0,24 |
| Kfz-Mini-Flachsicherung 5 A, Littelfuse 0297005.WXNV (1000 A bei 32 V abschaltbar), **direkt eingelötet** | F_BAT1 | 1 | 6 | C151093 | 0,13 |
| Aktiver Piezo-Summer GPD14075YB-3V (Ø 14 mm, Raster 7,6 mm, 3–25 V) | BZ_ALM1, Alarm und Meldungen (Anleitung 11) | 1 | 3 | C530420 | 0,82 |
| Stiftleiste 1×2, 2,54 mm | JP_ALM, JP_AUTOON, JP_WDT (Anleitung 9) | 3 | 10 | C32713268 | 0,02 |
| Jumper-Kappe 2,54 mm, geschlossen | dto., gesteckt = Betrieb | 3 | 12 | C100114 | 0,01 |

**Akkusicherung:** wird direkt eingelötet (Footprint `Fuse_Blade_Mini_directSolder`, Anleitung 8). Der früher geplante
Halter Keystone 3568 entfällt, LCSC hat ihn nicht. Tauschen nur durch Auslöten; vorher schaltet ohnehin das BMS ab.

**Speicher-Elkos statt Superkondensator** (Anleitung 8): Der Superkondensator C118884 existiert bei LCSC nicht mehr,
LCSC führt keine 5,5-V-Superkondensatoren. Seit Anleitung 11 drei kleine Elkos statt zwei großer (passen unter den
Mitnehmer), Alarm ≈ 3–4 s. Die 6800-µF-Elkos (C1597482) nicht mehr bestellen.

**Hauptsummer:** Der externe Summer am Stecker BZ1 entfällt (Anleitung 11). BZ_ALM1 auf der Platine piept für alles.

## A2 – SMD-Teile zum Selbstlöten (Gruppe 1 und 2, Entscheidung 13.10.2026)

Diese sieben Sorten bestückt JLC nicht. Das spart 7 × 3 \$ Extended-Gebühr (`alt/Anleitung_07_Hauptblatt_aufraeumen.md`, Teil A3).
Mengen hier für **3 Boards** plus Reserve. LCSC verkauft Kleinteile oft erst ab 5–10 Stück, deshalb die runden Zahlen.

| Teil | Wofür | je Board | Bestellmenge | LCSC | ca. \$/Stk |
|---|---|---|---|---|---|
| AO4406A (N-FET 30 V, SOIC-8) | Q_AC1, Q_RB1, Q_CHG1, Q_DSG1 | 4 | 15 | C2944312 | 0,12 |
| AO4407A (P-FET 30 V, SOIC-8) | Q_BAT1, Q_SW1 | 2 | 10 | C2841482 | 0,13 |
| FM24CL64B-GTR (FRAM, SOIC-8) | U_FRAM1 | 1 | 4 | C9829 | 1,45 |
| Shunt 20 mΩ 1 % 1 W, 1206 (RLS12FTCR020) | R_AC1, R_SR1, R_INA1 | 3 | 10 | C163047 | 0,04 |
| Shunt 5 mΩ 1 % 2 W, 2512 (RLM25FEER005) | R_SNS1 | 1 | 5 | C185817 | 0,05 |
| Polyfuse 3 A / 30 V, 2920 (BSMD2920-300-30V) | F1 | 1 | 5 | C7190311 | 0,22 |
| Polyfuse 1,5 A / 24 V, 1812 (JK-MSMD150-24V) | F_SERVO1 | 1 | 5 | C369174 | 0,06 |

Zusammen ≈ 11 \$. Lötreihenfolge, Werkzeug und die kritischen Pinlücken stehen in `alt/Anleitung_07_Hauptblatt_aufraeumen.md`
unter „Hinweise für später“.

## B – Kabel und Zubehör außerhalb der Platine

| Teil | Wofür | Menge | LCSC | ca. \$/Stk |
|---|---|---|---|---|
| NTC 10 kΩ, **B = 3435** (MF52A103F3435), bedrahtet | Akkutemperatur für Lader und BMS, 2 je Board +1 Reserve | 7 | C84036 | 0,05 |
| Einbaubuchse 5,5/2,1 mm zum Einschrauben, 10 A (DC-099) | Rückwand D15 → J3, 1 je Gerät | 3 | C51927442 | 0,74 |
| XT30U-F (Kabelbuchse) | falls du das Akkukabel selbst baust | 1 | C99102 | 0,21 |
| XH-Gehäuse 2-polig (TJC3-2Y) | Gegenstücke zu den B2B (6 je Gerät) | 20 | C22374317 | 0,02 |
| XH-Gehäuse 4-polig (TJC3-4Y) | Motor, Wägezelle, Servos (3 je Gerät, +2) | 11 | C22374319 | 0,04 |
| XH-Gehäuse 8-polig (TJC3-8Y) | Display (+1) | 4 | C22374323 | 0,03 |
| XH-Gehäuse 10-polig (TJC3-10Y) | Bedienfeld (+1) | 4 | C22374325 | 0,03 |
| XH-Crimpkontakte (TJC3-T) | für alle Gehäuse, mit Reserve | 200 | C22374382 | 0,01 |

**Zum NTC:**
- Bitte keinen der verbreiteten „10k 3950“-NTCs nehmen.
- Lader und BMS sind auf den 103AT mit B = 3435 abgestimmt.
- Mit 3950 verschieben sich die Temperaturgrenzen um mehrere Grad.

**Zum Crimpen:**
- Für die XH-Kontakte brauchst du eine passende Crimpzange (z. B. Engineer PA-09 oder eine günstige SN-28B).
- Ohne Zange: fertig gecrimpte JST-XH-Kabelsätze (Amazon, AliExpress). Dann entfallen Gehäuse und Kontakte aus der Liste.
- Bei den Gehäusen und Kontakten alles aus **einer** Serie nehmen (hier TJC3), damit sie sicher zusammenpassen.

**Nicht nötig:**
- Gegenstück für J15: Das ist der Balancer-Stecker des Akkus selbst.
- Gegenstück für J14 auf der Akkuseite: Das ist das Adapterkabel.

## C – Netzteil und Akku-Adapter (nicht LCSC)

| Teil | Menge | Bezug | ca. Preis |
|---|---|---|---|
| Mean Well GSM36E15-P1J (15 V, 2,4 A, medizinisch) | 1 | Fortec Power / EVE / Conrad / Amazon | 15,70–29 € |
| Adapterkabel Deans-T (Stecker) → XT30 (Buchse) | 1 | RC-Fachhandel / Amazon | wenige € |
| Silikonlitze 18 AWG rot/schwarz | nach Bedarf | falls nicht vorhanden | – |

## Summe

- Für 3 Boards: auf die Platine und Zubehör bei LCSC (A + B) **etwa 16–20 \$**,
  dazu die SMD-Teile zum Selbstlöten (A2) **etwa 11 \$**,
  dazu wenig Zusatzporto, wenn es mit dem JLC-Paket kommt.
- Netzteil etwa 16–29 € je Gerät, Adapterkabel wenige Euro.

Quellen:
[LCSC-FAQ: LCSC- und JLCPCB-Bestellungen kombinieren](https://www.lcsc.com/zh-TW/faqs/ordering-quotation/combine-lcsc-jlcpcb-orders);
[Fortec Power GSM36E15-P1J](https://www.fortec-power.de/Mean-Well-GSM36E15-P1J-Medizinisches-Steckernetzteil-80-264VAC-15V-2-4A);
[EVE GSM36E15-P1J](https://www.eve.de/mean-well-stecker-netzteil-serie-gsm36e-medical-36-w-15-v-2-4-a-gsm36e15-p1j-1.html);
[Amazon GSM36E15-P1J](https://www.amazon.de/Mean-Well-2-4A-Stromversorgungsadapter-GSM36E15-P1J/dp/B0CXJ52JXC);
[LCSC-Erfahrungen EU (EEVblog)](https://eevblog.com/forum/beginners/does-anyone-from-the-eu-have-any-experience-with-ordering-from-lcsc/msg4935856).
