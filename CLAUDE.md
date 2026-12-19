# CLAUDE.md: Uni3d (NPUU Campus Brain 3D)

Bu fayl omborda ishlaydigan har bir Claude (va odam) uchun umumiy qoidalar.
Jamoa o'zbek tilida yozishadi: issue, PR, commit xabarlari va README'lar o'zbekcha (lotin yozuvi).
Kod ichidagi nomlar mavjud uslubda qoladi (C++ da o'zbekcha nomlar: `Xonalar`, `QavatSoni` va hokazo).

## Loyiha nima

Nizomiy nomidagi O'zbekiston milliy pedagogika universiteti (NPUU) bosh binosining 3D modeli
va uni Campus Brain dashboard'ida ko'rsatish: qavatlar, xonalar, xonaning bandligi va joriy darsi.

## Papkalar

| Papka | Nima bor |
|---|---|
| `unreal/CampusBrain/` | Unreal Engine 5.4+ loyihasi (C++). Yuqori sifatli alohida dastur. `Content/Data/xonalar.json` xonalar ro'yxati, `Tools/blender_unreal_export.py` Blender eksporti |
| `unity/CampusBrain3D/` | Birinchi Unity versiyasi. Yangi ish bu yerda qilinmaydi |
| `dashboard/` | Campus Brain dashboard (oddiy HTML/JS, build yo'q) va `server.py` (API). PR #14 bilan qo'shiladi |

Har papkaning o'z README'si bor: ishni boshlashdan oldin o'qing.

## Kim nima qiladi (issue label'lari)

| Label | Mas'ul | Issue'lar |
|---|---|---|
| `blender` | bahodir01 | #3 eksport, #4 xonalarni tekshirish, #5 3–5-qavatlar, #6 fasad, tom, materiallar |
| `unreal` | xarick | #7 kompilyatsiya, #8 modelni import, #9 ichkarida yurish, #10 Pixel Streaming |
| `umumiy`, `dashboard` | baron221 | #1 ombor va LFS, #2 Unreal loyihasi, #11 xonalar API'si, #12 dashboard'da 3D |

Faqat o'zingizga biriktirilgan issue ustida ishlang. Boshqa papkaga tegish kerak bo'lsa, PR tavsifida yozing.

## Ish tartibi (majburiy)

1. Har issue uchun alohida tarmoq: `<label>/<issue>-<qisqa-nom>`, masalan `blender/3-eksport`.
2. `main` ga to'g'ridan-to'g'ri push qilmang. Har doim `main` ga Pull Request oching.
3. PR tavsifida issue'ni yozing: `Closes #3`. Tavsif: "Before:" va "After:" xatboshilari, keyin qisqa "How".
4. Bitta PR = bitta issue. Kichik va tushunarli commit'lar.
5. PR'ni birlashtirish (merge) loyiha egasining (baron221) ishi. Claude o'zi merge yoki approve qilmaydi.
6. `git push --force` va boshqalarning tarmog'ida tarixni qayta yozish mumkin emas.
7. Ishni boshlashdan oldin `main` ni yangilang (`git pull`), konflikt bo'lsa `main` ni o'z tarmog'ingizga merge qiling.

## Katta fayllar: Git LFS

- Bir marta: `git lfs install`, keyin klon qiling.
- `.blend`, `.fbx`, `.glb`, `.obj`, `.uasset`, `.umap`, teksturalar (`.psd`, `.tga`, `.exr`, `.hdr`), `.mp4`, `.wav` avtomatik LFS'ga tushadi (`.gitattributes`).
- Push'dan oldin tekshiring: `git lfs ls-files` da katta fayllaringiz ko'rinishi kerak.
- Yangi turdagi katta fayl: `git lfs track "*.kengaytma"` va `.gitattributes` ni shu PR'da commit qiling.
- Omborga qo'shilmaydi: Unreal `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`; Unity `Library/`, `Temp/`; `*.blend1` zaxiralari.

## Maxfiy narsalar

Parol, token, API kalit, `.env` fayllar, shaxsiy ma'lumot (talaba ismi, telefon, baho) omborga yozilmaydi.
JSON fayllarda faqat umumlashgan raqamlar. Namuna ma'lumot bo'lsa, `"namuna": true` yoki izohda shuni yozing.

## Ishga tushirish va tekshirish

- **Dashboard va API:** `cd dashboard && python3 server.py`, keyin http://localhost:8000.
  API: `curl http://localhost:8000/api/v1/xonalar`. Faqat Python 3.9+ standart kutubxonasi; yangi paket qo'shmang.
  JS o'zgarganda kamida `node --check dashboard/js/<fayl>.js` va brauzer konsolida xato yo'qligini tekshiring.
- **Unreal:** `unreal/CampusBrain/CampusBrain.uproject` ni UE 5.4+ da oching (Windows: Visual Studio 2022, C++ game development).
  C++ o'zgarganda PR'dan oldin **Development Editor** bilan build qilib, Play bosib tekshiring. Build qilinmagan bo'lsa, PR'da ochiq yozing.
- **Blender eksporti:** `blender univ-app.blend --background --python unreal/CampusBrain/Tools/blender_unreal_export.py -- --out unreal_export`.
  Natijadagi `xonalar.json` dagi xona raqamlari dashboard'dagi `dashboard/data/xonalar.json` bilan bir xil bo'lishi kerak.

## Ma'lumot bir manbadan

Xonalar ro'yxati (raqam, nom, qavat) Blender modelidan chiqadi. Xonaning holati (bandlik, joriy dars)
dashboard API'sidan keladi: `GET /api/v1/xonalar`. Unreal ham, dashboard ham shu API'ni o'qiydi.
Xona raqamini o'zgartirsangiz, ikkala joyda ham yangilang.

## Keyingi qadam (kelishilgan)

Haqiqiy binoni brauzerda ko'rsatish yo'li: `univ-app` dagi qavatlarning GLB fayllarini dashboard'ning
"3D bino" yorlig'ida **Babylon.js** bilan to'g'ridan-to'g'ri ochish (qavat tanlash, xonaga bosish).
Server ham, GPU ham kerak emas. GLB fayllar `models/` papkasiga LFS orqali qo'shiladi (#3).
Unreal versiyasi yuqori sifatli alohida dastur bo'lib qoladi; uni brauzerga chiqarish (Pixel Streaming, #10)
GPU server talab qiladi, shuning uchun u keyingi bosqich.
