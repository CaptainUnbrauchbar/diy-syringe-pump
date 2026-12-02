# Spritzwasser am Fenster über der Flanschgabel D07 – Befunde und Ideen

Stand 19.10.2026, auf später verschoben. Ziel: spritzwasserresistent, nicht wasserdicht. Grundlage ist der Testlauf
`Spritzenpumpe_Neuaufbau_Testlauf.FCStd` (Gehäuse Flachpult, Platine v2 Layout ALT). Bild der Tropfwege:
`skizzen/Fenster_D07_Tropfwege.png`.

## 1. Befund

**Fenster:** Der Deckel D12_B hat über der Gabel ein Fenster X 156,15–166,5 / Y 2,5–54,5 (10,35 × 52 mm, etwa 540 mm²),
von oben bis unten offen. Ringsum bleibt 1 mm Luft zur Gabel (`GH_FF_Luft`). Diese Luft muss bleiben: Die Gabel hängt
an der Wägezelle, jede Berührung leitet Kraft an der Zelle vorbei.

**Wohin ein Tropfen fällt** (senkrechte Strahlen im Raster 0,25 mm von oben ins Fenster, erster getroffener Körper):

| Weg | Fläche | landet auf |
|---|---|---|
| Gabeloberseite | 388 mm² | D07, läuft dort ab (siehe unten) |
| Gabelschlitz über der Hebelgasse | 45 mm² | direkt auf dem Flanschschalter; die Schaltertasche ist nach unten offen |
| Spalt links (X 156,15–157,15) | 15 mm² auf die Platine, 2 mm² auf den Akku | Platine v2 und Pico (Y 35–50) |
| Spalt rechts (zur Stirnwand) | 12 mm² Akkuwanne, 30 mm² Sockel | Akkuwanne, dann Grundplatte direkt neben der Platinenkante (X 165,5) |
| Spalt vorn / hinten | je etwa 8 mm² | Magnetpolster des Deckels bzw. D04 |

**Unter der Gabel** liegt zum größten Teil der Akku (144 mm² der Gabelfläche), und zwar nur **1 mm** tiefer
(Gabelunterseite Z 45, Akku oben Z 44). Was an der Gabel herabläuft, geht über diese Kapillarbrücke direkt auf den
Akku. Daneben liegen Akkuwanne, Platine (rechte Zunge mit H3 und Pico-Ende) und D04.

**Die Mulde ist ein Zulauf:** Der Muldenboden ist von X 3 bis 156 waagerecht (Z 61,75) und endet am Fenster. Links ist
die Mulde offen (Leitungsclip D24/D25 darunter). Die Spritze liegt nirgends auf (0,9 mm Luft zum Deckel, sie hängt an
Gabel und Kopf). Ein anderer Muldenboden ändert die Lage der Spritze also nicht.

**Feste Grenze:** Die Gabel darf den Deckel nicht berühren, und der Deckel muss nach oben abheben (Hälften einzeln
abnehmbar). Ein Teil an der Gabel, das über den Fensterrand greift, sperrt das Abheben, außer es ist selbst abnehmbar.
Wasser, das einmal auf der Gabel ist, lässt sich deshalb nicht berührungsfrei an den Deckel übergeben. Es gibt zwei
Wege: **oben abhalten**, oder **unten auffangen**, mit einem Teil, das zum Unterteil gehört (das bleibt stehen, wenn
der Deckel abgenommen wird).

## 2. Ideen

| # | Idee | Was es bringt | Haken |
|---|---|---|---|
| A1 | **Mulde mit Gefälle nach links**, etwa 1–1,5 mm auf 150 mm (D29 hat 2,95 mm Platz unter der Mulde, Motorstecker 12,7 mm) | Der größte Zulauf entfällt; das Wasser läuft an der offenen linken Stirnseite ab, wo die Spritzenspitze ohnehin tropft | Deckel A und B ändern (`D11_D12_Flachpult`); hilft nicht gegen Wasser direkt in den Schlitz; Gerät muss etwa waagerecht stehen |
| A2 | **Stehrand** 1–1,5 mm um das Fenster auf der Deckeloberseite (vorn, hinten, rechts) | Wasser von der großen flachen Deckelfläche läuft nicht in den Spalt; Deckel hebt frei ab | Geht nicht quer durch die Mulde (Spritze 0,9 mm über dem Boden) |
| A3 | **Regenhut**: abnehmbare Kappe auf der Gabel (Magnete 6 × 2 oder Rast), die über den Stehrand greift | Echtes Labyrinth, berührungsfrei | Vor dem Abheben des Deckels abziehen; im Muldenbereich kein Platz; Schlitz bleibt offen |
| A4 | **Fenster auf den Flansch verkleinern**: Gabelwände enden unter dem Deckel (1 mm Luft), der Deckel lässt nur etwa 5 mm Schlitz für den Flansch frei, der Einlauftrichter wandert in den Deckel (berührt den Flansch nur beim Einlegen) | Öffnung etwa 260 statt 540 mm²; die Seitenspalte über der Platine verschwinden, alles landet im Gabelschlitz | Gabel und Deckel neu; der Flansch wird niedriger gefasst (bis etwa Z 66,5 statt 72,5); im Muldenbereich fällt die linke Wand weg, und die trägt beim Fördern die Kraft |
| B5 | **Gabel als Rinne**: Schaltertasche gegen den Schlitz abdichten (abgedichteter Schalter oder dünne TPU-Haut, die der Flansch mit eindrückt), Schlitzboden mit Gefälle nach vorn, Tropfnase vorn unten. Vorn unter der Gabel (Y 3,5–11) sind bis zur Platine 34 mm frei: dort ein Trichter am Unterteil (berührt D07 nicht) mit Ablauf nach außen, in der Teilungsfuge rechts (Z 30) oder durch Sockel und Bodenschale nach unten | Alles, was hineinkommt, geht an einer Stelle hinaus | Größter Aufwand; der Ablauf muss an der rechten Platinenzunge (H3) und am vorderen Magnetturm vorbei |
| C6 | **Abgedichteter Flanschschalter** (IP67), z. B. Omron D2HW, laut Händlerangabe etwa 13,3 × 5,3 × 7,0 mm mit Litzen, Befestigung je nach Variante (Zapfen, M3) | Der Schalter direkt unter dem Schlitz ist geschützt | Passt nicht 1:1 in die Tasche (heute 12,85 × 5,8 × 6,05, Lochbild 6,5); Tasche und Hebelweg anpassen, Datenblatt prüfen |
| C7 | **Schutzlack** auf Platine und Pico im Bereich unter dem Fenster, **Ablaufloch** unten in Sockel und Bodenschale an der rechten Ecke (dort läuft Wasser an der Stirnwand herab) | Billig, unsichtbar | Behandelt nur die Folgen |

Nicht empfohlen: Dichtlippe, Membran oder Bürste zwischen Gabel und Deckel. Sie leitet Kraft an der Wägezelle vorbei
(Federsteifigkeit parallel zur Zelle), und TPU kriecht (Drift, Hysterese). Das widerspricht der Regel „Die Wägezelle
berührt nur D04 und D07“.

## 3. Vorschlag

A1 + A2 als Grundlage, dazu C6 und C7: wenig Aufwand, keine Berührung, der Deckel hebt weiter frei ab. Reicht das
nicht, ist A4 + B5 die große Lösung: Wasser kommt nur noch an einer Stelle hinein (Flanschschlitz) und an einer
hinaus.

## 4. Offene Fragen an den Nutzer

1. Woher kommt das Wasser? Tropft es von Spritze oder Leitung, wird beim Befüllen etwas verschüttet, wird mit der
   Sprühflasche geputzt, leckt der Kolben am Flansch? Daran hängt, ob die Mulde (A1) oder der Schlitz (B5) wichtiger
   ist.
2. Ist ein kleiner Ablauf nach außen in Ordnung (Kerbe in der Teilungsfuge rechts oder Loch unten im Boden)?
3. Darf beim Abnehmen des Deckels ein Handgriff dazukommen (Kappe abziehen, A3)?

## Quellen (Schalter)

- Omron D2HW Datenblatt: https://omronfs.omron.com/en_US/ecb/products/pdf/en-d2hw.pdf
- Omron D2HW Datenblatt B105-E1: https://components.omron.com/us-en/system/files/datasheet_pdf/B105-E1.pdf
- RS, D2HW-BL212ML (Gehäusemaße): https://us.rs-online.com/product/omron-electronic-components/d2hw-bl212ml/70175488/
