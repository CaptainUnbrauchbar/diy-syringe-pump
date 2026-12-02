"""Sucht Teile in der JLCPCB-Bestückungsbibliothek. Aufruf: python jlc_teile.py "Suchbegriff" ["Suchbegriff" ...]
Gibt je Treffer LCSC-Nummer, Basic/Extended, Bestand, Preis bei 1 Stück, Typ, Gehäuse und Beschreibung aus.
Beispiel vor der Bestellung: python jlc_teile.py LTC2955ITS8-2 BQ7791501PWR"""
import json, sys, urllib.request

URL = "https://jlcpcb.com/api/overseas-pcb-order/v1/shoppingCart/smtGood/selectSmtComponentList"


def search(keyword, size=8, extra=None):
    body = {"keyword": keyword, "currentPage": 1, "pageSize": size}
    if extra:
        body.update(extra)
    req = urllib.request.Request(URL, data=json.dumps(body).encode(), method="POST",
                                 headers={"Content-Type": "application/json", "User-Agent": "Mozilla/5.0"})
    with urllib.request.urlopen(req, timeout=40) as r:
        d = json.load(r)
    info = (d.get("data") or {}).get("componentPageInfo") or {}
    return info.get("total", 0), info.get("list") or []


def row(c):
    lib = c.get("componentLibraryType")
    pref = c.get("preferredComponentFlag")
    kind = "BASIC" if lib == "base" else ("PREF" if pref else "ext")
    price = (c.get("componentPrices") or [{}])[0].get("productPrice")
    return (f"{c.get('componentCode'):>10} {kind:5} stock={c.get('stockCount'):>8} ${price} "
            f"{c.get('componentModelEn')} | {c.get('componentSpecificationEn')} | {(c.get('describe') or '')[:90]}")


if __name__ == "__main__":
    if sys.argv[1] == "--keys":
        _, l = search(sys.argv[2], 1)
        print(json.dumps(l[0], ensure_ascii=False, indent=1)[:4000])
        sys.exit()
    for kw in sys.argv[1:]:
        try:
            total, items = search(kw)
        except Exception as e:  # Netzwerkfehler je Suchbegriff melden
            print(f"## {kw}: ERROR {e}")
            continue
        print(f"## {kw}  (total {total})")
        for c in items:
            print("  " + row(c))
