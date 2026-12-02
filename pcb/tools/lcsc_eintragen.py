"""Trägt das Feld LCSC in alle platzierten Symbole eines KiCad-10-Blatts ein, ausgewählt über (Wert, Footprint).
Aufruf: python lcsc_eintragen.py blatt.kicad_sch [--write]   (ohne --write nur Probelauf)
Wichtig: KiCad vorher schließen, sonst überschreibt KiCad die Felder beim nächsten Speichern.

Von Hand gelötete Teile (HAND_VALUES, HAND) bekommen statt "LCSC" das Feld "LCSC_Hand": JLC liest es nicht und bestückt
sie deshalb nicht, die Nummer bleibt aber für die eigene LCSC-Bestellung im Schaltplan. Ein vorhandenes Feld "LCSC" wird
in "LCSC_Hand" umbenannt. Veraltete Nummern in REPLACE werden ersetzt, ebenso eine Nummer, die nach einer
Wertänderung nicht mehr zu (Wert, Footprint) in LCSC passt."""
import re, sys

LCSC = {  # (value, footprint) -> LCSC code, from Plan_Carrier_v2.md section 8
    ("BQ24133RGY", "Package_DFN_QFN:Texas_RGY_R-PVQFN-N24_EP2.05x3.1mm_ThermalVias"): "C44478",
    ("SMBJ18A", "Diode_SMD:D_SMB"): "C19077573",  # Preferred Extended: keine Extended-Gebühr
    ("SS34", "Diode_SMD:D_SMA"): "C8678",
    ("10uH", "Inductor_SMD:L_Changjiang_FXL0630"): "C167223",
    ("10", "Resistor_SMD:R_0603_1608Metric"): "C22859",
    ("1k", "Resistor_SMD:R_0603_1608Metric"): "C21190",
    ("3.9k", "Resistor_SMD:R_0603_1608Metric"): "C23018",
    ("5.1k", "Resistor_SMD:R_0603_1608Metric"): "C23186",
    ("7.5k", "Resistor_SMD:R_0603_1608Metric"): "C23234",
    ("10k", "Resistor_SMD:R_0603_1608Metric"): "C25804",
    ("18k", "Resistor_SMD:R_0603_1608Metric"): "C25810",
    ("30k", "Resistor_SMD:R_0603_1608Metric"): "C22984",
    ("33k", "Resistor_SMD:R_0603_1608Metric"): "C4216",
    ("47k", "Resistor_SMD:R_0603_1608Metric"): "C25819",
    ("100k", "Resistor_SMD:R_0603_1608Metric"): "C25803",
    ("1M", "Resistor_SMD:R_0603_1608Metric"): "C22935",
    ("4.7nF", "Capacitor_SMD:C_0603_1608Metric"): "C53987",
    ("47nF", "Capacitor_SMD:C_0603_1608Metric"): "C1622",
    ("100nF", "Capacitor_SMD:C_0603_1608Metric"): "C14663",
    ("1uF", "Capacitor_SMD:C_0603_1608Metric"): "C15849",
    ("10uF 50V", "Capacitor_SMD:C_1206_3216Metric"): "C13585",
    ("330", "Resistor_SMD:R_0603_1608Metric"): "C23138",
    ("100", "Resistor_SMD:R_0603_1608Metric"): "C22775",
    ("4.7k", "Resistor_SMD:R_0603_1608Metric"): "C23162",
    ("2M", "Resistor_SMD:R_0603_1608Metric"): "C22976",
    ("470k", "Resistor_SMD:R_0603_1608Metric"): "C23178",
    ("220k", "Resistor_SMD:R_0603_1608Metric"): "C22961",
    ("22k", "Resistor_SMD:R_0603_1608Metric"): "C31850",  # red LED on P17 (Anleitung 9)
    ("AO3400A", "Package_TO_SOT_SMD:SOT-23"): "C20917",
    ("TS-1187A-B-A-B", "Button_Switch_SMD:SW_Push_1P1T_XKB_TS-1187A"): "C318884",  # reset button RUN
    ("INA226", "Package_SO:TSSOP-10_3x3mm_P0.5mm"): "C49851",
    ("BQ7791501PWR", "Package_SO:TSSOP-24_4.4x7.8mm_P0.65mm"): "C2876947",
    ("BQ24133RGY", "Package_DFN_QFN:Texas_RGY_R-PVQFN-N24_EP2.05x3.1mm"): "C44478",
    ("TCA9555PWR", "Package_SO:TSSOP-24_4.4x7.8mm_P0.65mm"): "C465732",
    ("STWD100NYWY3F", "Package_TO_SOT_SMD:SOT-23-5"): "C46043",
    ("AO3401A", "Package_TO_SOT_SMD:SOT-23"): "C15127",
    ("2N7002", "Package_TO_SOT_SMD:SOT-23"): "C8545",
    ("100", "Resistor_SMD:R_1206_3216Metric"): "C17901",
    ("1N4148W", "Diode_SMD:D_SOD-123"): "C81598",
    ("BAT54C", "Package_TO_SOT_SMD:SOT-23"): "C37704",  # Preferred; buzzer diode OR (Anleitung 11)
    ("13k", "Resistor_SMD:R_0603_1608Metric"): "C22797",
    ("220nF", "Capacitor_SMD:C_0603_1608Metric"): "C21120",
    ("22uF", "Capacitor_SMD:C_1206_3216Metric"): "C12891",
    ("TPS54302", "Package_TO_SOT_SMD:SOT-23-6"): "C311983",
    ("330k", "Resistor_SMD:R_0603_1608Metric"): "C23137",  # EN divider TPS54302 (Anleitung 12 F)
    ("68k", "Resistor_SMD:R_0603_1608Metric"): "C23231",
    ("0", "Resistor_SMD:R_0603_1608Metric"): "C21189",  # R_BZ1 bridge (Anleitung 12 G2)
    ("68pF", "Capacitor_SMD:C_0603_1608Metric"): "C28262",  # C_FF1 C0G, Preferred; 75 pF only Extended
}
# SMD-Teile, die von Hand gelötet werden (Entscheidung 13.10.2026: Gruppe 1 und 2, spart 7 × 3 $ Extended-Gebühr).
# value -> LCSC code for the hand order (Einkaufsliste_Handbestueckung.md A2)
HAND_VALUES = {"AO4406A": "C2944312", "AO4407A": "C2841482", "FM24CL64B": "C9829", "20m": "C163047",
               "5m": "C185817", "3A 30V": "C7190311", "1.5A": "C369174"}
REPLACE = {"C168805": "C19077573"}  # SMBJ18A: Preferred-Variante ohne Extended-Gebühr
HAND = {  # footprint -> LCSC code for the hand order (Einkaufsliste_Handbestueckung.md A)
    "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm": "C165537",
    "Capacitor_THT:CP_Radial_D8.0mm_P3.50mm": "C350136",
    "Connector_JST:JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical": "C158012",
    "Connector_JST:JST_XH_B4B-XH-A_1x04_P2.50mm_Vertical": "C144395",
    "Connector_JST:JST_XH_B8B-XH-A_1x08_P2.50mm_Vertical": "C157972",
    "Connector_JST:JST_XH_B10B-XH-A_1x10_P2.50mm_Vertical": "C144400",
    "Connector_AMASS:AMASS_XT30U-M_1x02_P5.0mm_Vertical": "C99101",
    "Fuse:Fuseholder_Blade_Mini_Keystone_3568": "C5249699",  # holder only; fuse C151093 has no symbol
    "Fuse:Fuse_Blade_Mini_directSolder": "C151093",
    "Capacitor_THT:DX_5R5VxxxxU_D19.0mm_P5.00mm": "C118884",  # no longer listed at LCSC, replaced (Anleitung 8)
    "Capacitor_THT:CP_Radial_D12.5mm_P5.00mm": "C1597482",  # 6800uF 6.3V Rubycon YXJ, replaced (Anleitung 11)
    "Capacitor_THT:CP_Radial_D10.0mm_P5.00mm": "C136023",  # 2200uF 10V Rubycon 10PX, alarm storage C_SC1..C_SC3
    "Buzzer_Beeper:Indicator_PUI_AI-1440-TWT-24V-2-R": "C530420",
    "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal": "C474952",
    "Connector_PinSocket_2.54mm:PinSocket_1x04_P2.54mm_Vertical": "C2718488",
    "Connector_PinSocket_2.54mm:PinSocket_1x06_P2.54mm_Vertical": "C40877",
    "Connector_PinSocket_2.54mm:PinSocket_1x08_P2.54mm_Vertical": "C42431840",
    "Module:RaspberryPi_Pico_Common_THT": "C22373906",  # 2 x 1x20 socket per Pico
    "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical": "C32713268",  # jumpers JP_*, cap C100114
    "Resistor_SMD:R_1206_3216Metric_Pad1.30x1.75mm_HandSolder": None,  # code via HAND_VALUES
    "Resistor_SMD:R_2512_6332Metric_Pad1.40x3.35mm_HandSolder": None,
    "Fuse:Fuse_1812_4532Metric_Pad1.30x3.40mm_HandSolder": None,
    "Fuse:Fuse_2920_7451Metric_Pad2.10x5.45mm_HandSolder": None,
}

def insert_prop(start, block, at, name, code):
    """Edit tuple that inserts a hidden property before the first pin (or the instances) of a symbol block."""
    prop = (f'\n\t\t(property "{name}" "{code}"\n\t\t\t(at {at.group(1)} {at.group(2)} 0)\n\t\t\t(hide yes)\n'
            f'\t\t\t(show_name no)\n\t\t\t(do_not_autoplace no)\n\t\t\t(effects\n\t\t\t\t(font\n'
            f'\t\t\t\t\t(size 1.27 1.27)\n\t\t\t\t)\n\t\t\t)\n\t\t)')
    ins = start + block.index('\n\t\t(pin ') if '\n\t\t(pin ' in block else start + block.index('\n\t\t(instances')
    return (ins, ins, prop)


path = sys.argv[1]
text = open(path, encoding="utf-8").read()
edits, done, skipped, unknown = [], [], [], []  # edits: (start, end, replacement) in text
# Platzierte Symbole beginnen mit Tab + "(symbol" und danach "(lib_id"; Bibliothekssymbole mit "(symbol \"Name\"".
for m in re.finditer(r'\n\t\(symbol\n\t\t\(lib_id "([^"]+)"', text):
    start = m.start()
    end = text.find("\n\t)", start + 1)
    block = text[start:end]
    if block.find('(lib_id "power:') != -1:
        continue
    if '(property "Footprint" "TestPoint:' in block:  # bare copper pads, no part to order
        continue
    ref = re.search(r'\(property "Reference" "([^"]*)"', block).group(1)
    val = re.search(r'\(property "Value" "([^"]*)"', block).group(1)
    fp = re.search(r'\(property "Footprint" "([^"]*)"', block).group(1)
    at = re.search(r'\n\t\t\(at ([-\d.]+) ([-\d.]+) ', block)
    hand = val in HAND_VALUES or fp in HAND
    hand_code = HAND_VALUES.get(val) or HAND.get(fp)
    old = re.search(r'\n\t\t\(property "LCSC" "([^"]*)"', block)
    old_hand = re.search(r'\n\t\t\(property "LCSC_Hand" "([^"]*)"', block)
    if hand:
        if old_hand:
            if old:
                unknown.append(f"{ref}: hat LCSC und LCSC_Hand, LCSC von Hand löschen")
            elif hand_code and old_hand.group(1) != hand_code:
                v0 = start + old_hand.start(1)
                edits.append((v0, v0 + len(old_hand.group(1)), hand_code))
                done.append(f"{ref:9} {val:10} LCSC_Hand {old_hand.group(1)} -> {hand_code}")
            else:
                skipped.append(f"{ref}: hat schon LCSC_Hand {old_hand.group(1)}")
        elif old:  # rename LCSC -> LCSC_Hand, keep or correct the code
            code = hand_code or old.group(1)
            n0 = start + old.start() + len('\n\t\t(property "')
            edits.append((n0, start + old.end(), f'LCSC_Hand" "{code}"'))
            done.append(f"{ref:9} {val:10} LCSC {old.group(1)} -> LCSC_Hand {code} (von Hand)")
        elif hand_code:
            edits.append(insert_prop(start, block, at, "LCSC_Hand", hand_code))
            done.append(f"{ref:9} {val:10} -> LCSC_Hand {hand_code} (von Hand)")
        else:
            unknown.append(f"{ref}: {val} | {fp} (von Hand, keine Nummer)")
        continue
    if old:
        # REPLACE first; otherwise the table code for (value, footprint), so a changed value gets the matching code
        new = REPLACE.get(old.group(1)) or LCSC.get((val, fp))
        if new and new != old.group(1):
            v0 = start + old.start(1)
            edits.append((v0, v0 + len(old.group(1)), new))
            done.append(f"{ref:9} {val:10} {old.group(1)} -> {new}")
        elif not old.group(1):  # empty field (cleared after a value change) and no code in the table
            unknown.append(f"{ref}: {val} | {fp} (Feld LCSC leer)")
        else:
            skipped.append(f"{ref}: hat schon LCSC")
        continue
    code = LCSC.get((val, fp))
    if code is None:
        unknown.append(f"{ref}: {val} | {fp}")
        continue
    edits.append(insert_prop(start, block, at, "LCSC", code))
    done.append(f"{ref:9} {val:10} -> {code}")

for line in done: print("neu   ", line)
for line in skipped: print("ohne  ", line)
for line in unknown: print("UNBEKANNT", line)
if "--write" in sys.argv and not unknown:
    for s, e, rep in sorted(edits, reverse=True):
        text = text[:s] + rep + text[e:]
    open(path, "w", encoding="utf-8", newline="").write(text)
    print(f"geschrieben: {len(edits)} Änderungen")
