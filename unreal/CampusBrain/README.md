# NPUU Campus Brain: 3D qism (Unreal Engine 5)

Campus Brain dashboard'ining 3D qismi, Unreal Engine 5 uchun C++ loyiha. Ikki rejimi bor:

- **Bino rejimi (odatiy):** bosh binoning Blender modeli (`univ-app.blend`). Qavatlarni alohida
  ochish, tomni olib qo'yish, xonaga bosib ma'lumotini ko'rish, xonani raqami bo'yicha qidirish.
  Model hali ulanmagan bo'lsa, `xonalar.json` dagi xonalar oddiy plitalar bilan chiziladi.
- **Kampus rejimi:** 12 binoli kampus sxemasi, bandlik va kameralar, odamlar oqimi.
  Ma'lumotlar veb MVP bilan bir xil `binolar.json` formatida, hozircha **sinov ma'lumotlari**.

Rejim `Config/DefaultGame.ini` da tanlanadi: `Rejim=Bino` yoki `Rejim=Kampus`.

## Nima bor

| Fayl | Vazifasi |
|---|---|
| `Source/CampusBrain/CampusDataLoader` | `Content/Data/binolar.json` yoki REST API'dan o'qiydi, har 5 daqiqada yangilaydi |
| `CampusGenerator` | Binolarni joylashtiradi, yerni yaratadi, haqiqiy (Blender) modelni binolarga ulaydi |
| `CampusBuilding` | Bitta bino: quti yoki model, nom yozuvi, ariza va kamera belgilari, tanlash halqasi |
| `CampusPawn` | Orbit kamera: aylantirish, siljitish, yaqinlashtirish, binoga uchib borish |
| `CampusPlayerController` | Sichqoncha va klaviatura, binoni tanlash, qatlamlar |
| `CampusHUD` | O'zbekcha interfeys: yuqori panel (Toshkent vaqti, sana, ma'lumot holati), bino paneli, yordam qatori |
| `CampusPeopleFlow` | Odamlar oqimi: yo'laklar avtomatik quriladi, figuralar binodan binoga yuradi |
| `CampusGameMode` | Hammasini ulaydi; level'da yo'q narsalarni o'zi yaratadi |
| `Content/Data/binolar.json` | Sinov ma'lumotlari (12 bino) |
| `CampusBinoModel` | Bino rejimi: model qavatlari, xonalar, tanlash belgisi, xona raqamlari |
| `Content/Data/xonalar.json` | Bino rejimi uchun namuna xonalar |
| `Tools/blender_unreal_export.py` | Blender'dan `bino.glb` va `xonalar.json` eksporti |

Hech qanday `.uasset` fayl kerak emas: shakllar va materiallar Unreal'ning o'zidagi
`/Engine/BasicShapes` dan olinadi, interfeys kod bilan chiziladi.

## Talablar

- Unreal Engine **5.4** yoki yangiroq (5.4, 5.5, 5.6).
- Windows: **Visual Studio 2022**, "Game development with C++" to'plami bilan.
  Mac: Xcode.

## Birinchi ochish

1. Papkani kompyuterga ko'chiring.
2. `CampusBrain.uproject` ni ikki marta bosing. "Missing modules... rebuild?" deb so'rasa, **Yes** bosing.
   Kod birinchi marta 2–5 daqiqa kompilyatsiya qilinadi.
   Xato chiqsa: `.uproject` ustida o'ng tugma, **Generate Visual Studio project files**, keyin
   `CampusBrain.sln` ni Visual Studio'da ochib, **Development Editor** bilan Build qiling.
3. Unreal'da: **File > New Level > Basic**, `Content/Maps/Kampus` nomi bilan saqlang
   (bino rejimida ham shu level, model shu yerga import qilinadi).
4. **Edit > Project Settings > Maps & Modes**: Editor Startup Map va Game Default Map = `Kampus`.
   GameMode allaqachon `Config/DefaultEngine.ini` da `CampusGameMode` qilib qo'yilgan.
5. **Play** bosing. Bino rejimida namuna xonalar, kampus rejimida binolar va odamlar o'zi paydo bo'ladi.

## Bino rejimi: Blender modelini ulash

### 1. Blender'da eksport (o'z kompyuteringizda)

`Tools/blender_unreal_export.py` skripti `univ-app.blend` ni o'qiydi va uchta fayl yozadi.
`.blend` faylni o'zgartirmaydi va saqlamaydi.

```
blender univ-app.blend --background --python Tools/blender_unreal_export.py -- --out unreal_export
```

| Fayl | Nima |
|---|---|
| `bino.glb` | Ko'rinadigan model (Unreal'ga import qilinadi) |
| `xonalar.json` | Xonalar: raqam, nom, qavat, chegara, maydon |
| `model_report.txt` | Kolleksiyalar va obyekt nomlari haqida qisqa hisobot |

Xona raqami obyekt nomidagi 4 xonali sondan olinadi (`1073`, `Room_2154`), yoki obyektning
`room` / `xona` / `raqam` xususiyatidan. Nomi `room`, `xona`, `volume` so'zli kolleksiya bo'lsa,
faqat undagi obyektlar xona hisoblanadi. Boshqa qoida kerak bo'lsa:
`--room-collection "Kolleksiya nomi"`, `--room-regex "..."`, `--floor-height 4.3`.
Faqat xonalar ro'yxati kerak bo'lsa: `--no-glb`.

Xonalar to'g'ri topilmasa, `model_report.txt` ni yuboring: unda faqat kolleksiya va obyekt nomlari bor.

### 2. Unreal'ga olib kirish

1. `xonalar.json` ni `Content/Data/` ga ko'chiring (namuna faylning ustiga).
2. Unreal'da **File > Import Into Level**, `bino.glb` ni tanling. Har bir obyekt level'da alohida
   aktyor bo'lib keladi.
3. Bo'sh level'dagi standart `Floor` aktyori model hisoblanmaydi. Level'da boshqa narsalar ham
   bo'lsa, import qilingan aktyorlarning hammasini tanlab, **Details > Actor > Tags** ga
   `BinoModel` qo'shing: shunda faqat ular model hisoblanadi.
4. Play bosing. Output Log'da `Bino: 731 xona, 2 qavat | model: ... qism, o'qlar X, -Y` kabi qator
   chiqadi, yuqori o'ng burchakda ham shu yoziladi.

### Qanday ishlaydi

- Model qismlari balandligiga qarab qavatlarga ajratiladi (qavat balandligi `xonalar.json` dan,
  odatda 4.3 m). Bitta qavat tanlansa, undan yuqoridagilar va tom yashiriladi, xonalar ichi ko'rinadi.
- Nomida `roof`, `tom`, `parapet` bo'lgan qismlar tom hisoblanadi (T tugmasi).
- Blender koordinatasi Unreal'ga o'tganda o'qlar aylanishi mumkin. `CampusBinoModel` model
  chegarasiga qarab to'g'ri variantni o'zi tanlaydi. Xonalar modeldan siljib chiqsa, `CampusBinoModel`
  ni level'ga qo'yib, **Oqlar** va **Surilish** ni qo'lda bering.
- Xonaga bosish model kolliziyasiz ham ishlaydi: bosilgan nuqta ko'rinayotgan qavat sathida hisoblanadi.

### Bino rejimida boshqaruv

| Harakat | Nima qiladi |
|---|---|
| Chap tugma bilan surish, o'ng tugma / Shift, g'ildirak | Aylantirish, siljitish, yaqinlashtirish |
| Xonaga bosish | Tanlash: pushti chegara, o'ngda xona paneli |
| Enter (yoki `/`), raqam, Enter | Xonani raqami bo'yicha topish: qavat ochiladi, kamera xonaga boradi |
| 1 ... 5 | Faqat shu qavat (yana bosilsa hammasi) |
| 0, PgUp / PgDn | Hamma qavat, qavatlarni almashtirish |
| Chapdagi tugmalar | Hammasi / 1-qavat / 2-qavat ... va tom |
| T | Tomni ko'rsatish / yashirish |
| L | Xona raqamlarini polda ko'rsatish (bitta qavat ochilganda) |
| F | Tanlangan xonaga qaytish |
| R, Probel | Boshlang'ich ko'rinish, avtomatik aylanish |
| X, Esc, "Yopish" | Tanlovni bekor qilish |

### Namuna `xonalar.json`

Loyihadagi `Content/Data/xonalar.json` **namuna**: xona raqamlari va nomlari `plan.md` dan olingan,
lekin joylashuvi va o'lchamlari o'ylab topilgan. U faqat boshqaruvni sinash uchun; Blender'dan
eksport qilingan fayl uning o'rniga qo'yiladi. Ekranda "Namuna ma'lumot" yozuvi chiqadi.

Format (koordinatalar Blender'dagi kabi, metrda):

```json
{
  "qavat_balandligi": 4.3,
  "sahna_min": [0, 0, 0], "sahna_max": [80, 38, 8.3],
  "xonalar": [
    { "raqam": "1073", "nomi": "Vestibyul", "qavat": 1, "min": [30, 0, 0], "max": [52, 16, 4],
      "maydon": 352.0, "maydon_taxminiy": true, "band": 40 }
  ]
}
```

`band` (bandlik, %) ixtiyoriy: bo'lsa, xona panelida chiqadi.

# Kampus rejimi

## Kampus rejimida boshqaruv

| Harakat | Nima qiladi |
|---|---|
| Chap tugma bilan surish | Kampus atrofida aylanish |
| O'ng yoki o'rta tugma, Shift + chap tugma | Siljitish |
| G'ildirak | Yaqinlashtirish / uzoqlashtirish |
| Binoga bosish | Tanlash, kamera unga boradi, o'ngda panel chiqadi |
| W A S D / strelkalar | Siljitish (Shift bilan tezroq) |
| Q / E | Aylantirish |
| F | Tanlangan binoga qaytish |
| R | Boshlang'ich ko'rinish |
| Probel | Avtomatik aylanishni yoqish/o'chirish (90 s tegilmasa o'zi aylanadi) |
| 1 / 2 / 3 | Qatlamlar: bandlik ranglari, ishlamayotgan kameralar, ochiq arizalar |
| X yoki Esc, "Yopish" | Tanlovni bekor qilish |

Muharrirda (Play rejimida) Esc o'yinni to'xtatadi, shuning uchun u yerda **X** ishlating.

## Sozlamalar

Sozlamalarni o'zgartirish uchun **Place Actors** oynasidan `CampusDataLoader`, `CampusGenerator`,
`CampusPeopleFlow` ni level'ga qo'ying (qidiruvga "Campus" yozing) va **Details** panelida o'zgartiring.
Level'da bo'lmasa, GameMode ularni standart sozlamalar bilan o'zi yaratadi.

- **CampusDataLoader**: Manba (JSON fayl yoki REST API), JsonFayl, ApiManzil, Avtorizatsiya, YangilashSoniya.
- **CampusBinoModel** (bino rejimi, *Campus|API*): bApidanOqish, ApiManzil, Avtorizatsiya, ApiYangilashSoniya (60 s).
- **CampusGenerator**: SmBirlikka (xaritaning 1 birligi = 25 sm), QavatBalandligi (360 sm),
  haqiqiy model sozlamalari (pastda).
- **CampusPeopleFlow**: odamlar soni, tezligi, tezlashtirish, yo'lak eni.

## Ma'lumot formati

`Content/Data/binolar.json` veb MVP'dagi fayl bilan bir xil:

```json
{
  "meta": { "manba": "Sinov ma'lumotlari", "yangilangan": "2026-12-18T09:00:00+05:00" },
  "binolar": [
    { "id": "b1", "nomi": { "uz": "Bosh bino", "ru": "...", "en": "..." }, "qisqa": { "uz": "Bosh bino" },
      "x": 420, "y": 80, "w": 170, "h": 84,
      "qavat": 5, "aud": 24, "lab": 2, "dars": 38, "ariza": 3, "band": 62, "kam": 16, "kam_on": 16 }
  ]
}
```

`x, y, w, h` bosh reja xaritasidagi o'rin va o'lcham, `band` bandlik foizi, `kam` / `kam_on`
kameralar soni va ishlayotganlari. Paketlashda bu fayl o'yin bilan birga ko'chiriladi
(`Config/DefaultGame.ini`).

### REST API

Manba = REST API bo'lsa, `GET {ApiManzil}binolar` so'raladi (standart: `http://localhost:8000/api/v1/binolar`),
javob yuqoridagi formatda bo'lishi kerak. Xato bo'lsa oxirgi ma'lumot qoladi va yuqorida **ESKI** yozuvi chiqadi.

### Xonalar holati (bino rejimi)

Xonalarning shakli va joyi `Content/Data/xonalar.json` dan (Blender eksporti), holati esa dashboard API'sidan olinadi:
`GET {ApiManzil}xonalar` (standart: `http://localhost:8000/api/v1/xonalar`), har 60 soniyada.
API'ni ishga tushirish: omborning `dashboard/` papkasida `python3 server.py`.

Javobdagi har xona uchun `raqam` bo'yicha moslanadi va xona panelida chiqadi:
`band` (bugungi bandlik, %; -1 = dars xonasi emas), `hozir_band`, `joriy_dars`, `keyingi_dars`
(`fan`, `guruh`, `boshlanish`, `tugash`). API ishlamay qolsa, oxirgi ma'lumot qoladi va panelda
"Ma'lumot: eski, oxirgisi HH:MM" qatori chiqadi. API kerak bo'lmasa `bApidanOqish` ni o'chiring:
unda `xonalar.json` dagi `band` maydoni ishlatiladi.

## Kampus rejimi: Blender modelini ulash

Hozir binolar oddiy qutilar. Haqiqiy model level'da bo'lsa, `CampusGenerator` uni topib binolarga ulaydi:
quti yashiriladi, bosish, panel va belgilar modelga o'tadi.

1. **Blender'da** har bir bino alohida obyekt bo'lsin va nomi bino id'si bilan bir xil bo'lsin:
   `b1`, `b2`, ... `b12` (`b1.001`, `B1` ham ishlaydi).
2. **File > Export > FBX**: Selected Objects, Scale 1.0, Apply Scalings: FBX All, Forward: -Y Forward,
   Up: Z Up, Apply Modifiers, Path Mode: Copy + yonidagi tugma (teksturalarni ichiga joylash).
   Muqobil yo'l: Epic'ning "Send to Unreal" Blender qo'shimchasi.
3. **Unreal'da**: **File > Import Into Level**, FBX ni tanlang. Import oynasida "Combine Meshes"
   o'chiq, "Generate Missing Collision" yoqiq bo'lsin. Har bir obyekt alohida aktyor bo'lib keladi.
4. Nomlar mos kelmasa, ikki yo'l bor:
   - aktyorni tanlab, **Details > Actor > Tags** ga bino id'sini (`b1`) qo'shing. Bu yo'l
     paketlangan o'yinda ham ishlaydi, shuning uchun tavsiya qilinadi;
   - yoki `CampusGenerator` dagi **NomMosliklari** jadvaliga yozing: `Korpus_A` → `b1`.
5. Play bosing. Output Log'da `Kampus: 12 ta bino, haqiqiy model topildi` chiqishi kerak.

Binoga bosish ishlashi uchun modelda collision bo'lishi kerak. Murakkab shakllarda Static Mesh
oynasida **Collision Complexity = Use Complex Collision As Simple** qiling.

Katta `.blend` / `.fbx` fayllarni GitHub'ga qo'yishda 100 MB dan kattasi uchun Git LFS kerak:
`git lfs install`, `git lfs track "*.fbx" "*.blend" "*.uasset" "*.umap"`.

# Umumiy

## Paketlash va dashboard'ga qo'shish

- Windows uchun: **Platforms > Windows > Package Project**.
- Unreal 5 o'yinni brauzerga (WebGL) chiqara olmaydi. Veb dashboard ichida ko'rsatish uchun
  **Pixel Streaming** plagini ishlatiladi: o'yin videokartali kompyuter yoki serverda ishlaydi,
  tasvir brauzerga video bo'lib uzatiladi. Brauzerning o'zida ishlaydigan variant kerak bo'lsa,
  Unity versiyasi (WebGL) shu maqsadga mos.

## Tekshirilmagan narsalar

- Kod haqiqiy Unreal Engine'da kompilyatsiya qilinmagan va ishga tushirilmagan (xonalar holatini
  API'dan o'qish qismi ham). Faqat soxta
  Unreal sarlavhalari bilan sintaksis tekshiruvidan xatosiz o'tdi. Birinchi build'da kichik
  xatolar chiqishi mumkin; chiqsa, xato matnini yuboring.
- Haqiqiy `univ-app.blend` hali ulanmagan: 45 MB fayl Drive orqali menga yuklab olinmadi.
  Eksport skripti faqat soxta Blender sahnasida sinalgan, haqiqiy faylda emas.
- Blender'dan glTF orqali Unreal'ga o'tganda o'qlar qaysi tomonga aylanishi sinalmagan,
  shuning uchun avtomatik tanlash va qo'lda sozlash qo'shilgan.
- Kampus rejimidagi binolar joylashuvi va raqamlar sinov ma'lumotlari; bino rejimidagi
  `xonalar.json` namuna.
