#!/usr/bin/env python3
"""Campus Brain: dashboard sahifasi va oddiy API (faqat Python standart kutubxonasi).

Ishga tushirish:  python3 server.py            (http://localhost:8000)
                  python3 server.py --port 9000

API:
  GET /api/v1/xonalar      xonalar: raqam, nom, qavat, bugungi bandlik, joriy va keyingi dars
  GET /api/v1/<modul>      boshqa modullar: data/<modul>.json o'zgarishsiz (binolar, talabalar, ...)

Hozircha ma'lumot data/*.json fayllardan olinadi. Real manba (dars jadvali, HEMIS) ulanganda
faqat shu fayldagi o'qish funksiyalari almashtiriladi, javob tuzilishi o'zgarmaydi.
"""
import argparse
import json
import re
from datetime import datetime, timedelta, timezone
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ILDIZ = Path(__file__).resolve().parent
DATA = ILDIZ / "data"

try:
    from zoneinfo import ZoneInfo
    TOSHKENT = ZoneInfo("Asia/Tashkent")
except Exception:  # Windows'da tzdata bo'lmasa
    TOSHKENT = timezone(timedelta(hours=5))


def oqi(nom):
    with open(DATA / f"{nom}.json", encoding="utf-8") as f:
        return json.load(f)


def daqiqa(hhmm):
    s, m = hhmm.split(":")
    return int(s) * 60 + int(m)


def dars(d):
    return None if d is None else {k: d[k] for k in ("para", "boshlanish", "tugash", "fan", "guruh") if k in d}


def xonalar_holati(manba, hozir):
    """Har xona uchun: bugungi bandlik (%), hozir dars bormi, joriy va keyingi dars."""
    kun = hozir.isoweekday()  # 1 = dushanba
    m = hozir.hour * 60 + hozir.minute
    # Shu kuni nechta para bor (shanba qisqaroq): jadvaldagi eng katta para raqami
    kun_paralari = max((d.get("para", 0) for x in manba["xonalar"] for d in x.get("jadval", []) if d.get("kun") == kun), default=0)
    natija = []
    for x in manba["xonalar"]:
        jadval = x.get("jadval", [])
        bugun = sorted((d for d in jadval if d.get("kun") == kun), key=lambda d: daqiqa(d["boshlanish"]))
        joriy = next((d for d in bugun if daqiqa(d["boshlanish"]) <= m < daqiqa(d["tugash"])), None)
        keyingi = next((d for d in bugun if daqiqa(d["boshlanish"]) > m), None)
        if not jadval:
            band = -1  # dars xonasi emas: bandlik noma'lum
        elif kun_paralari == 0:
            band = 0  # bugun dars yo'q (yakshanba)
        else:
            band = round(len(bugun) / kun_paralari * 100)
        natija.append({
            "raqam": x["raqam"],
            "nomi": x.get("nomi", ""),
            "qavat": x.get("qavat", 1),
            "sigim": x.get("sigim"),
            "band": band,
            "hozir_band": joriy is not None,
            "joriy_dars": dars(joriy),
            "keyingi_dars": dars(keyingi),
        })
    return natija


def xonalar_javobi(hozir=None):
    hozir = hozir or datetime.now(TOSHKENT)
    manba = oqi("xonalar")
    return {
        "meta": {"manba": manba.get("meta", {}).get("manba", ""), "yangilangan": hozir.isoformat(timespec="seconds")},
        "namuna": manba.get("namuna", False),
        "vaqt": hozir.isoformat(timespec="seconds"),
        "xonalar": xonalar_holati(manba, hozir),
    }


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *a, **kw):
        super().__init__(*a, directory=str(ILDIZ), **kw)

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def json(self, kod, obj):
        b = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.send_response(kod)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Content-Length", str(len(b)))
        self.end_headers()
        self.wfile.write(b)

    def do_GET(self):
        yol = self.path.split("?", 1)[0].rstrip("/")
        if not yol.startswith("/api/v1/"):
            return super().do_GET()
        nom = yol[len("/api/v1/"):]
        if not re.fullmatch(r"[a-z_]+", nom):
            return self.json(404, {"xato": "bunday modul yo'q"})
        try:
            if nom == "xonalar":
                return self.json(200, xonalar_javobi())
            if not (DATA / f"{nom}.json").is_file():
                return self.json(404, {"xato": "bunday modul yo'q"})
            return self.json(200, oqi(nom))
        except (OSError, ValueError, KeyError) as e:
            return self.json(500, {"xato": str(e)})


def main():
    p = argparse.ArgumentParser(description="Campus Brain dashboard va API")
    p.add_argument("--host", default="0.0.0.0")
    p.add_argument("--port", type=int, default=8000)
    a = p.parse_args()
    print(f"Campus Brain: http://localhost:{a.port}  (API: /api/v1/xonalar)")
    ThreadingHTTPServer((a.host, a.port), Handler).serve_forever()


if __name__ == "__main__":
    main()
