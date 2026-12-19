# NPUU Campus Brain: 1-bosqich (MVP)

Bu ТЗdagi 1-bosqich: "Umumiy" yorlig'idagi 8 ta modul, sxematik 2D kampus xaritasi va KPI kartochkalari.
Hamma raqamlar **sinov ma'lumotlari** (o'ylab topilgan). Binolarning joylashuvi ham namuna.

## Ishga tushirish

Sahifa `data/` papkasidagi JSON fayllarni o'qiydi, shuning uchun uni oddiy veb-server orqali ochish kerak
(faylni ikki marta bosib ochsangiz, brauzer JSONni o'qimaydi).

```bash
cd dashboard
python3 server.py
```

Keyin brauzerda: http://localhost:8000. `server.py` sahifani ham, API'ni ham beradi (faqat Python 3.9+, qo'shimcha kutubxona kerak emas).
Oddiy `python3 -m http.server 8000` ham ishlaydi, lekin unda API bo'lmaydi.

Video devor yoki katta televizorda Chrome'ni kiosk rejimida ochish:

```bash
google-chrome --kiosk http://localhost:8000/#umumiy
```

Ekran 1600×860 dan katta bo'lsa, hammasi bitta ekranga sig'adi (video devor rejimi).
Kichikroq ekranda (noutbuk, planshet, telefon) sahifa pastga aylanadi.

## Papkalar

```
dashboard/
  server.py         sahifa va API serveri
  index.html        sahifa tuzilishi
  css/style.css     ko'rinish (to'q mavzu, video devor rejimi)
  js/app.js         kartochkalar, xarita, yorliqlar, soat
  js/data.js        ma'lumot qatlami va sozlamalar (CONFIG)
  js/xonalar.js     xonalar holati (bandlik, joriy dars)
  js/i18n.js        o'zbek, rus, ingliz matnlari
  data/*.json       sinov ma'lumotlari, har modul uchun bitta fayl
```

## Ma'lumot qayerdan keladi va uni qanday almashtirish mumkin

Dashboard ma'lumotni faqat `js/data.js` orqali oladi. Har bir JSON faylning boshida `meta` bor:
`manba` (masalan "HEMIS") va `yangilangan` vaqti. Kartochka pastida shu ikkisi ko'rinadi.

| Fayl | Modul | ТЗ bo'yicha real manba |
|---|---|---|
| `kampus.json` | Kampus | Xo'jalik bo'limi, bosh reja (qo'lda) |
| `binolar.json` | Xarita, kameralar, binolar bo'yicha arizalar | Bosh reja, NVR/VMS, ariza tizimi |
| `talabalar.json` | Talabalar | HEMIS |
| `hududlar.json` | Talabalarning kelib chiqishi | HEMIS, qabul tizimi |
| `xodimlar.json` | Professor-o'qituvchilar | HEMIS, kadrlar bo'limi |
| `fakultetlar.json` | Fakultetlar va yo'nalishlar | HEMIS |
| `arizalar.json` | Xo'jalik arizalari | Ariza tizimi yoki Telegram bot |
| `ob_havo.json` | Ob-havo | Ochiq ob-havo API |
| `talim.json`, `ilmiy.json`, `hamkorlik.json` | Qolgan 3 yorliq (yengil versiya) | HEMIS, ilmiy bo'lim, xalqaro aloqalar |

Ikki yo'l bor:

1. **Oddiy yo'l (tez sinash uchun).** Ulagich skripti (masalan Python) real manbadan raqamlarni olib,
   xuddi shu tuzilishdagi JSON faylni `data/` papkaga yozadi. Sahifa har 5 daqiqada o'zi yangilanadi.
2. **2-bosqich yo'li.** Oraliq baza va API (masalan FastAPI) quriladi. `js/data.js` da
   `manba: 'api'` qilinadi va `api` manzili yoziladi. API har modul uchun shu JSON tuzilishini qaytaradi
   (`/api/v1/talabalar`, `/api/v1/binolar` va hokazo).

Bir manba ishlamay qolsa, kartochka oxirgi ma'lumotni ko'rsatadi va pastida "yangilanmagan" deb yoziladi.

Shaxsiy ma'lumot (ism, telefon, baho) JSONga yozilmaydi: faqat umumlashgan raqamlar.

## API (`server.py`)

| So'rov | Javob |
|---|---|
| `GET /api/v1/xonalar` | Har xona: `raqam`, `nomi`, `qavat`, `sigim`, `band` (bugungi bandlik %, -1 = dars xonasi emas), `hozir_band`, `joriy_dars`, `keyingi_dars` |
| `GET /api/v1/<modul>` | `data/<modul>.json` o'zgarishsiz (`binolar`, `talabalar`, ...) |

Xonalar holati `data/xonalar.json` dagi dars jadvalidan Toshkent vaqti bo'yicha hisoblanadi.
Jadval hozir **namuna** (o'ylab topilgan); xonalar ro'yxati Unreal'dagi `xonalar.json` bilan bir xil.
Real dars jadvali ulanganda faqat `server.py` dagi `oqi("xonalar")` o'rniga real manbadan o'qish yoziladi.
Unreal'dagi bino modeli shu endpoint'dan o'qiydi (unreal/CampusBrain/README.md, "Xonalar holati").

`js/data.js` da `manba: 'json'` bo'lsa ham "3D bino" yorlig'i ishlaydi: hisob brauzerda (`js/xonalar.js`) xuddi shunday qilinadi.

## "3D bino" yorlig'i

Markazda 3D bino, chapda qavatlar bo'yicha xonalar ro'yxati (hozir dars bormi), o'ngda umumiy holat va tanlangan xona.
Unreal Pixel Streaming tayyor bo'lgach, uning manzili `CONFIG.pixel_streaming` ga yoziladi va oqim sahifa ichida (iframe) chiqadi.
Manzil bo'sh bo'lsa, qavatlarning sxematik rasmi va izoh chiqadi.
Xona tanlanganda sahifa oqimga `{ tur: 'xona', raqam }` xabarini yuboradi; uni Unreal'ga uzatish keyingi bosqich.
Manzil: `#bino3d`.

## Sozlamalar (`js/data.js`, `CONFIG`)

- `yangilash_daqiqa`: ma'lumot necha daqiqada qayta o'qiladi (5).
- `aylanish_soniya`: "Avto aylanish" yoqilganda yorliqlar necha soniyada almashadi (20).
- `chegaralar`: davomat 80% dan past bo'lsa sariq, 70% dan past bo'lsa qizil; ariza 3 kundan ortiq ochiq bo'lsa qizil.
- `pixel_streaming`: "3D bino" yorlig'idagi Pixel Streaming manzili (bo'sh = sxematik rasm).

## Kampus xaritasini real qilish

`binolar.json` dagi har bino uchun `x, y, w, h` 1000×680 o'lchamli sxemadagi to'rtburchak.
Bosh reja olingach, binolar shu koordinatalarga ko'chiriladi yoki xarita SVG/GeoJSON bilan almashtiriladi
(ТЗ: MapLibre GL yoki SVG). Bino nomlari ham hozir namuna.

## Hozir nima ishlaydi

- Yuqori panel: Toshkent vaqti (jonli soat), sana, ob-havo (sinov), til tanlash, avto aylanish.
- Umumiy: Kampus, Fakultetlar, Xodimlar, Talabalar, Hududlar, Xo'jalik arizalari, Kameralar (xaritada), Vaqt va ob-havo.
- Xarita: binoni bosing, ma'lumoti chiqadi. Qatlamlar: kameralar, arizalar, bandlik.
- "Batafsil" tugmasi kesim jadvalini ochadi.
- Ta'lim, Ilmiy ish, Hamkorlik yorliqlari: yengil versiya, sinov ma'lumotlari bilan.
- 3D bino yorlig'i: xonalar holati API'dan, Pixel Streaming uchun joy.
- Yorliq manzilda saqlanadi: `#umumiy`, `#talim`, `#ilmiy`, `#hamkorlik`, `#bino3d`.

## Keyingi qadamlar (ТЗ, 8-bo'lim)

1. Rahbariyatga namoyish qilib, ko'rsatkichlar ro'yxatini tasdiqlatish.
2. Kampus bosh rejasi va binolar ro'yxatini olish, xaritani real qilish.
3. HEMIS'dan API yoki Excel eksport olish yo'lini aniqlash va birinchi ulagichni yozish.
