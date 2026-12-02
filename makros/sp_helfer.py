# -*- coding: utf-8 -*-
"""Hilfsfunktionen für die Teile-Makros der Spritzenpumpe (FreeCAD 1.1).

Diese Datei in den FreeCAD-Makroordner legen (Pfad steht unter Makro > Makros ...).
Ein Teile-Makro lädt sie so:

    import sys, importlib
    import FreeCAD as App
    sys.path.insert(0, App.getUserMacroDir(True))
    import sp_helfer as H
    importlib.reload(H)

Grundregeln:
  - Alle Maße kommen aus der Tabelle "Param". In Ausdrücken steht § für "Param.".
  - Teile werden im gemeinsamen Koordinatensystem an ihrer Einbauposition gebaut.
  - Hilfsobjekte heißen kleingeschrieben mit Präfix (z. B. d04_...), das fertige Teil
    heißt D04_Name (Druckteil) bzw. K_Name (Kaufteil).
  - Jedes Makro darf mehrfach laufen: vorhandene Objekte werden aktualisiert.
"""
import re
import FreeCAD as App

DOC_NAME = "Spritzenpumpe"
ROT_X = App.Rotation(App.Vector(0, 1, 0), 90)    # Zylinderachse Z -> X
ROT_Y = App.Rotation(App.Vector(1, 0, 0), -90)   # Zylinderachse Z -> Y
PLA = (0.95, 0.55, 0.2)
STAHL = (0.7, 0.72, 0.75)
DUNKEL = (0.2, 0.22, 0.25)
ALU = (0.78, 0.8, 0.82)

doc = None
sh = None


# --------------------------------------------------------------------------- Start
def dokument():
    """Das Projektdokument: das aktive, wenn es die Tabelle Param hat, sonst das einzige offene
    Dokument mit Param. Der Dateiname ist egal (Hauptdatei ist Spritzenpumpe_Aufbau.FCStd)."""
    aktiv = App.ActiveDocument
    if aktiv is not None and aktiv.getObject("Param") is not None:
        return aktiv
    mit_param = [d for d in App.listDocuments().values() if d.getObject("Param") is not None]
    if len(mit_param) == 1:
        return mit_param[0]
    if not mit_param:
        raise RuntimeError("Kein Dokument mit der Tabelle 'Param' offen. Erst Spritzenpumpe_Aufbau.FCStd "
                           "öffnen oder Aufbau_Alles ausführen.")
    raise RuntimeError("Mehrere Dokumente mit 'Param' offen (%s). Das gewünschte Dokument aktivieren."
                       % ", ".join(d.Label for d in mit_param))


def start():
    """Dokument und Tabelle holen. Die Tabelle muss schon existieren (Basis-Makro)."""
    global doc, sh, DOC_NAME
    doc = dokument()
    DOC_NAME = doc.Name
    App.setActiveDocument(doc.Name)
    sh = doc.getObject("Param")
    if sh is None:
        raise RuntimeError("Tabelle 'Param' fehlt. Erst das Basis-Makro ausführen.")
    return doc, sh


def fertig(meldung=""):
    doc.recompute()
    if App.GuiUp:
        import FreeCADGui as Gui
        Gui.SendMsgToActiveView("ViewFit")
        # Makroänderungen lassen sich nicht zuverlässig rückgängig machen: FreeCAD kann dabei Zellen der
        # Tabelle nicht wiederherstellen ("Transactions.cpp ... Bad dynamic_cast", Param danach ungültig).
        # Deshalb die Rückgängig-Liste leeren. Zurück zu einem früheren Stand: Datei ohne Speichern
        # schließen und neu öffnen, oder den Rückweg des Makros nutzen (z. B. ZURUECK = True).
        try:
            if doc.UndoCount:
                doc.clearUndos()
                App.Console.PrintMessage("  (Rückgängig-Liste geleert: Makroänderungen nicht mit Strg+Z "
                                         "zurücknehmen, sondern die gespeicherte Datei neu öffnen)\n")
        except Exception:
            pass
    if meldung:
        App.Console.PrintMessage(meldung + "\n")


# --------------------------------------------------------------------------- Tabelle
def _inhalt(zelle):
    try:
        return sh.getContents(zelle)
    except Exception:
        return ""


def _zelle(alias):
    try:
        return sh.getCellFromAlias(alias)
    except Exception:
        return None


def _zeile(zelle):
    return int("".join(c for c in zelle if c.isdigit()))


def wert(alias):
    """Aktuellen Zahlenwert eines Parameters lesen (nach doc.recompute())."""
    try:
        return float(sh.get(alias))
    except Exception:
        return float("nan")


def _zeile_leer(r):
    return not any(_inhalt("%s%d" % (sp, r)) for sp in "ABCDE")


def _letzte_zeile():
    """Letzte belegte Zeile der Tabelle (ohne feste Obergrenze).

    Bis Stand 2026-09 suchte param_ergaenzen nur bis Zeile 999. Ab dort wurden neue Abschnitte
    immer wieder in dieselben Zeilen ab 1001 geschrieben und haben sich gegenseitig
    überschrieben (Text, Wert und Alias)."""
    letzte = 1
    try:
        zellen = sh.getUsedCells()
    except Exception:
        zellen = None
    if zellen:
        for z in zellen:
            if _inhalt(z):
                letzte = max(letzte, _zeile(z))
        return letzte
    r, leer = 1, 0
    while leer < 300:
        if _zeile_leer(r):
            leer += 1
        else:
            letzte, leer = r, 0
        r += 1
    return letzte


def param_ergaenzen(abschnitt, liste, ueberschreiben=None):
    """Parameter additiv anlegen.

    liste: [(Alias, Wert oder "=Formel", Einheit, Beschreibung, Quelle), ...]
           Vorhandene Aliase bleiben unverändert, damit eigene Werte erhalten bleiben.
    ueberschreiben: {Alias: neuer Wert} für bewusste Änderungen an vorhandenen Werten.
    Formeln werden erst eingetragen, wenn alle Aliase existieren.
    """
    ueberschreiben = ueberschreiben or {}
    frei = _letzte_zeile() + 2
    kopf = False
    formeln = []
    for alias, w, einheit, text, quelle in liste:
        if _zelle(alias):
            continue
        while not _zeile_leer(frei) or not _zeile_leer(frei + 1):
            frei += 1                      # nie eine belegte Zeile überschreiben
        if not kopf:
            sh.set("A%d" % frei, abschnitt)
            try:
                sh.setStyle("A%d" % frei, "bold")
            except Exception:
                pass
            frei += 1
            kopf = True
        z = frei
        frei += 1
        sh.set("A%d" % z, text)
        sh.set("C%d" % z, einheit)
        sh.set("D%d" % z, quelle)
        sh.set("E%d" % z, alias)
        sh.set("B%d" % z, "0" if w.startswith("=") else w)
        if w.startswith("="):
            formeln.append((z, w))
        try:
            sh.setAlias("B%d" % z, alias)
        except Exception as e:
            App.Console.PrintWarning("Alias %s nicht gesetzt: %s\n" % (alias, e))
    for alias, w in ueberschreiben.items():
        zelle = _zelle(alias)
        if not zelle:
            App.Console.PrintWarning("Alias %s zum Überschreiben nicht gefunden\n" % alias)
            continue
        z = _zeile(zelle)
        sh.set("B%d" % z, "0" if w.startswith("=") else w)
        if w.startswith("="):
            formeln.append((z, w))
    for z, w in formeln:
        sh.set("B%d" % z, w)
    doc.recompute()


# --------------------------------------------------------------------------- Objekte
def gruppe(label):
    """Gruppe über ihr Label finden (Namen dürfen nicht mit Ziffern beginnen).
    Doppelte Gruppen wie '02_Druckteile001' werden zusammengeführt."""
    haupt, doppelt = None, []
    for o in doc.Objects:
        if o.isDerivedFrom("App::DocumentObjectGroup") and re.fullmatch(re.escape(label) + r"(\d{3})?", o.Label):
            if haupt is None and o.Label == label:
                haupt = o
            else:
                doppelt.append(o)
    if haupt is None and doppelt:
        haupt = doppelt.pop(0)
    if haupt is None:
        haupt = doc.addObject("App::DocumentObjectGroup", "Gruppe")
    haupt.Label = label
    for d in doppelt:
        for kind in list(d.Group):
            d.removeObject(kind)
            if kind not in haupt.Group:
                haupt.addObject(kind)
        doc.removeObject(d.Name)
    return haupt


def teil(typ, name):
    o = doc.getObject(name)
    if o is None:
        o = doc.addObject(typ, name)
    return o


def ausdruck(o, eigenschaft, text):
    o.setExpression(eigenschaft, str(text).replace("§", "Param."))


def _lage(o, x, y, z, rot):
    o.Placement = App.Placement(App.Vector(0, 0, 0), rot)
    ausdruck(o, "Placement.Base.x", x)
    ausdruck(o, "Placement.Base.y", y)
    ausdruck(o, "Placement.Base.z", z)


def quader(name, lx, ly, lz, x, y, z):
    """Quader mit Ecke (x, y, z) und Kantenlängen lx, ly, lz."""
    b = teil("Part::Box", name)
    _lage(b, x, y, z, App.Rotation())
    ausdruck(b, "Length", lx)
    ausdruck(b, "Width", ly)
    ausdruck(b, "Height", lz)
    return b


def _zylinder(name, r, l, x, y, z, rot):
    c = teil("Part::Cylinder", name)
    _lage(c, x, y, z, rot)
    ausdruck(c, "Radius", r)
    ausdruck(c, "Height", l)
    return c


def zyl_x(name, r, l, x, y, z):
    """Zylinder entlang +X, beginnt bei x, Achse bei (y, z)."""
    return _zylinder(name, r, l, x, y, z, ROT_X)


def zyl_y(name, r, l, x, y, z):
    """Zylinder entlang +Y, beginnt bei y, Achse bei (x, z)."""
    return _zylinder(name, r, l, x, y, z, ROT_Y)


def zyl_z(name, r, l, x, y, z):
    """Zylinder entlang +Z, beginnt bei z, Achse bei (x, y)."""
    return _zylinder(name, r, l, x, y, z, App.Rotation())


def kegel_x(name, r1, r2, h, x, y, z):
    """Kegelstumpf entlang +X: Radius r1 bei x, r2 bei x + h (für Fasen)."""
    k = teil("Part::Cone", name)
    _lage(k, x, y, z, ROT_X)
    ausdruck(k, "Radius1", r1)
    ausdruck(k, "Radius2", r2)
    ausdruck(k, "Height", h)
    return k


def sechskant_z(name, sw, h, x, y, z):
    """Sechskant entlang +Z (Muttertasche), sw = Schlüsselweite inkl. Spiel."""
    m = teil("Part::Prism", name)
    m.Polygon = 6
    _lage(m, x, y, z, App.Rotation())
    ausdruck(m, "Circumradius", "(%s) / sqrt(3)" % sw)
    ausdruck(m, "Height", h)
    return m


def m3_loch_z(name, x, y, z_unten, laenge, liegend=False):
    """Durchgangsloch M3 senkrecht; liegend=True gibt die Zugabe für liegende Löcher."""
    d = "§M3_D + §Loch_liegend" if liegend else "§M3_D"
    return zyl_z(name, "(%s) / 2" % d, laenge, x, y, z_unten)


def einsatz_z(name, x, y, z_oben):
    """Bohrung für M3-Gewindeeinsatz von oben, endet bei z_oben."""
    return zyl_z(name, "§Einsatz_D / 2", "§Einsatz_T + 1", x, y, "%s - §Einsatz_T" % z_oben)


def _sichtbar(o, wert):
    """Sichtbarkeit setzen, mit und ohne GUI: Die App-Eigenschaft Visibility wird mit der Datei gespeichert und beim
    Öffnen in FreeCAD übernommen (so sieht ein Testlauf mit FreeCADCmd aus wie ein Lauf in der GUI, 15.10.2026)."""
    try:
        o.Visibility = wert
    except Exception:
        pass
    if App.GuiUp:
        try:
            o.ViewObject.Visibility = wert
        except Exception:
            pass


def _verstecken(objekte):
    for o in objekte:
        _sichtbar(o, False)


def _faerben(o, farbe, transparenz=0):
    _sichtbar(o, True)
    if App.GuiUp:
        try:
            o.ViewObject.ShapeColor = farbe
        except Exception:
            pass
        try:
            o.ViewObject.Transparency = transparenz
        except Exception:
            pass


def _vereinen(name, teile):
    """Mehrere Körper vereinen. Ein einzelner Körper wird direkt verwendet,
    weil Part::MultiFuse mindestens zwei Körper braucht."""
    if len(teile) == 1:
        return teile[0]
    f = teil("Part::MultiFuse", name)
    f.Shapes = teile
    return f


def bauteil(name, plus, minus=(), gruppe_label="02_Druckteile", farbe=PLA):
    """Druckteil als Körper 'name' = Vereinigung(plus) minus Vereinigung(minus)."""
    klein = name.lower()
    basis = _vereinen(klein + "_basis", list(plus))
    hilfe = list(plus) + ([basis] if basis not in plus else [])
    if minus:
        werkzeug = _vereinen(klein + "_werkzeuge", list(minus))
        ergebnis = teil("Part::Cut", name)
        ergebnis.Base = basis
        ergebnis.Tool = werkzeug
        hilfe += list(minus) + ([werkzeug] if werkzeug not in minus else [])
    else:
        ergebnis = basis
    ergebnis.Label = name
    g = gruppe(gruppe_label)
    if ergebnis not in g.Group:
        g.addObject(ergebnis)
    _verstecken([o for o in hilfe if o is not ergebnis])
    _faerben(ergebnis, farbe)
    return ergebnis


def kaufteil(name, teile, farbe=STAHL, transparenz=0):
    """Platzhalter für ein Kaufteil aus einem oder mehreren Körpern."""
    if len(teile) == 1:
        f = teile[0]
    else:
        f = teil("Part::MultiFuse", name)
        f.Shapes = list(teile)
        _verstecken(teile)
    f.Label = name
    g = gruppe("01_Kaufteile")
    if f not in g.Group:
        g.addObject(f)
    _faerben(f, farbe, transparenz)
    return f


# --------------------------------------------------------------------------- Geneigtes Bedienfeld
# Das Bedienfeld (D14) liegt um BV_Winkel gegen die Senkrechte nach hinten geneigt. Teile dafür
# werden "senkrecht" gebaut wie eine Frontblende (Y = Tiefe hinter der Front, Z = BV_Knick_Z + Weg
# entlang der Schräge) und danach als Ganzes um die Knicklinie (Y 0, Z BV_Knick_Z) gekippt.
def kippen(o):
    """Boolesches Ergebnis (Part::Cut, Part::MultiFuse, Part::Common) in die geneigte Lage drehen.
    Nur für Objekte ohne eigene Lage verwenden, nicht für Grundkörper (Box, Zylinder)."""
    if o.TypeId not in ("Part::Cut", "Part::MultiFuse", "Part::Fuse", "Part::Common", "Part::MultiCommon"):
        raise RuntimeError("kippen(%s): nur für boolesche Ergebnisse, nicht für %s" % (o.Name, o.TypeId))
    o.Placement = App.Placement(App.Vector(0, 0, 0), App.Rotation(App.Vector(1, 0, 0), -25))
    ausdruck(o, "Placement.Rotation.Angle", "-§BV_Winkel")
    ausdruck(o, "Placement.Base.x", "0")
    ausdruck(o, "Placement.Base.y", "-§BV_Knick_Z * sin(§BV_Winkel)")
    ausdruck(o, "Placement.Base.z", "§BV_Knick_Z * (1 - cos(§BV_Winkel))")
    return o


def gekippt(name, teile):
    """Mehrere (mindestens zwei) senkrecht gebaute Körper vereinen und die Vereinigung kippen."""
    teile = list(teile)
    if len(teile) < 2:
        raise RuntimeError("gekippt(%s): mindestens zwei Körper, einzelne Quader mit quader_schraeg" % name)
    f = teil("Part::MultiFuse", name)
    f.Shapes = teile
    _verstecken(teile)
    return kippen(f)


def quader_schraeg(name, lx, lv, lw, x, v0, w0):
    """Quader in der geneigten Bedienfeld-Lage: Kante lx entlang X ab x, lv senkrecht zur Front
    (Tiefe, ab v0 hinter der Front), lw entlang der Schräge (ab w0 über dem Knick)."""
    b = teil("Part::Box", name)
    b.Placement = App.Placement(App.Vector(0, 0, 0), App.Rotation(App.Vector(1, 0, 0), -25))
    ausdruck(b, "Placement.Rotation.Angle", "-§BV_Winkel")
    ausdruck(b, "Placement.Base.x", x)
    ausdruck(b, "Placement.Base.y", "(%s) * cos(§BV_Winkel) + (%s) * sin(§BV_Winkel)" % (v0, w0))
    ausdruck(b, "Placement.Base.z", "§BV_Knick_Z - (%s) * sin(§BV_Winkel) + (%s) * cos(§BV_Winkel)" % (v0, w0))
    ausdruck(b, "Length", lx)
    ausdruck(b, "Width", lv)
    ausdruck(b, "Height", lw)
    return b


def schraeg_zu_welt(v, w):
    """Punkt (Tiefe v hinter der Front, Weg w entlang der Schräge ab Knick) -> (Y, Z) in Weltkoordinaten."""
    import math
    a = math.radians(wert("BV_Winkel"))
    return (v * math.cos(a) + w * math.sin(a), wert("BV_Knick_Z") - v * math.sin(a) + w * math.cos(a))
