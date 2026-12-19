# NPUU Campus Brain: 3D kampus (Unity)

Bu papka Campus Brain dashboardining 3D qismi uchun Unity loyiha asosi. Hozircha binolar sinov ma'lumotlari asosida oddiy kublardan quriladi. Keyin haqiqiy 3D model (Blender, dron fotogrammetriyasi) va haqiqiy ma'lumot (API) ulanadi.

Barcha raqamlar **sinov ma'lumotlari**. Binolar joylashuvi ham sxematik namuna.

## Ichida nima bor

```
CampusBrain3D/
  README.md                         shu qo'llanma
  Assets/
    CampusBrain/
      Scripts/
        CampusBootstrap.cs          hammasini ishga tushiradi va ulaydi
        CampusDataLoader.cs         JSON (StreamingAssets) yoki REST API'dan o'qiydi, davriy yangilaydi
        CampusData.cs               ma'lumot modellari (binolar.json tuzilishi)
        CampusGenerator.cs          binolarni quradi (kub yoki haqiqiy model), yer, qatlamlar
        BuildingView.cs             bitta bino: rang, yozuv, ariza va kamera belgilari
        BuildingSelector.cs         binoga bosish: ajratish, ma'lumot paneli, kamera uchishi
        OrbitCameraController.cs    aylantirish, zoom, surish, binoga silliq uchish, avto aylanish
        PeopleFlow.cs               "odamlar oqimi" namoyishi (yo'laklar bo'ylab yurish)
        CampusUI.cs                 yuqori panel (soat, sana, ma'lumot holati), bino paneli, yordam qatori
        InputBridge.cs              eski Input Manager va yangi Input System bilan ishlaydi
      Editor/
        CampusBrainMenu.cs          "Campus Brain" menyusi: sahnani yaratish, WebGL sozlamalari
    StreamingAssets/
      data/binolar.json             sinov ma'lumotlari (web MVP'dagi bilan bir xil fayl)
```

## Talablar

- **Unity 6 (6000.x)** yoki **Unity 2022.3 LTS**. Skriptlar ikkalasiga moslab yozilgan.
- Shablon: **Universal 3D (URP)**. Built-in render pipeline'da ham ishlaydi, faqat ranglar boshqacha ko'rinishi mumkin.
- Qo'shimcha paket shart emas: faqat standart uGUI (barcha shablonlarda bor). TextMeshPro ishlatilmagan.
- Input: Unity 6'da yangi Input System, 2022'da eski Input Manager odatiy. Kod ikkalasini ham taniydi.

## 1. Loyihani yaratish

1. **Unity Hub** → **New project** → **Universal 3D** shablonini tanlang.
2. Nomini `CampusBrain3D` qo'ying va **Create project** ni bosing.
3. Loyiha ochilgach, Unity'ni yoping yoki ochiq qoldiring (farqi yo'q).

## 2. Fayllarni import qilish

1. Shu ombordagi (yoki zip ichidagi) `Assets/CampusBrain` va `Assets/StreamingAssets` papkalarini yangi loyihangizdagi `Assets` papkasiga nusxalang.
   - Windows'da: loyiha papkasi → `Assets` → shu ikki papkani tashlang.
   - Yoki Unity ichida Project oynasiga sudrab tashlang.
2. Unity skriptlarni kompilyatsiya qiladi (pastki o'ng burchakda aylanish belgisi). Console'da qizil xato bo'lmasligi kerak.
3. Yuqori menyuda **Campus Brain** bo'limi paydo bo'ladi.

## 3. Sahnani tayyorlash

**Oson yo'l:** menyuda **Campus Brain → Sahnani yaratish** ni bosing. U:
- yangi `Assets/CampusBrain/Scenes/Kampus3D.unity` sahnasini yaratadi,
- `CampusBrain` obyektiga barcha komponentlarni qo'shadi,
- kameraga `OrbitCameraController` qo'shadi,
- sahnani Build Settings'ga qo'shadi.

Keyin **Play** ni bosing.

**Qo'lda:** istalgan sahnada bo'sh GameObject yarating (`GameObject → Create Empty`), unga `CampusBootstrap` komponentini qo'shing va Play bosing. Qolgan hammasi o'zi yaratiladi.

## 4. Boshqaruv

| Harakat | Nima qiladi |
|---|---|
| Chap tugma bilan sudrash | Kamerani aylantirish |
| O'ng yoki o'rta tugma, Shift+chap | Surish |
| G'ildirak | Yaqinlashtirish / uzoqlashtirish |
| Binoga bosish | Bino ajraladi, o'ngda ma'lumot paneli, kamera unga uchadi |
| F | Tanlangan binoga qayta uchish |
| Esc yoki bo'sh joyga bosish | Tanlovni bekor qilish |
| WASD / strelkalar | Surish |
| Q / E | Burish |
| R | Boshlang'ich ko'rinish |
| Space | Avtomatik aylanish (video devor rejimi) |
| 1 / 2 / 3 | Kameralar, arizalar, bandlik qatlamlari (web MVP'dagi kabi) |

90 soniya hech kim tegmasa, kamera o'zi sekin aylana boshlaydi (`OrbitCameraController → Bekor Soniyadan Keyin`, 0 qilsangiz o'chadi).

## 5. Sozlamalar (Inspector)

`CampusBrain` obyektini tanlab, komponentlarni tahrirlang:

- **CampusDataLoader**: `Manba` (StreamingAssetsJson yoki RestApi), `Json Fayl`, `Api Manzil`, `Yangilash Soniya` (odatiy 300).
- **CampusGenerator**: `Metr Birlikka` (xaritaning 1 birligi = 0.25 m), `Qavat Balandligi` (3.6 m), haqiqiy model sozlamalari (pastga qarang).
- **PeopleFlow**: odamlar soni, tezligi, namoyish tezlashtirishi.
- **CampusUI**: sarlavha, Toshkent vaqti (UTC+5) yoki kompyuter vaqti.

## 6. WebGL build (brauzerda ochish)

1. `File → Build Profiles` (Unity 6) yoki `File → Build Settings` (2022) → **Web / WebGL** ni tanlang → **Switch Platform**. Modul o'rnatilmagan bo'lsa, Unity Hub'dan **WebGL Build Support** ni qo'shing.
2. Menyuda **Campus Brain → WebGL sozlamalari** ni bosing (Gzip siqish + Decompression Fallback, oddiy serverda ham ochiladi).
3. `Kampus3D` sahnasi ro'yxatda belgilanganini tekshiring → **Build** → papka tanlang.
4. Natijani ochish uchun **veb-server kerak** (`index.html`ni ikki marta bosish ishlamaydi). Masalan build papkasida:
   ```
   python -m http.server 8080
   ```
   so'ng brauzerda `http://localhost:8080`.
5. Web MVP ichiga joylash: build papkasini MVP yoniga qo'yib, `<iframe src="unity/index.html">` bilan ko'rsatish mumkin.

WebGL'da `StreamingAssets/data/binolar.json` build bilan birga ko'chadi va brauzer orqali o'qiladi.

## 7. Ma'lumot formati

3D sahna web MVP bilan **bir xil** `binolar.json` tuzilishini o'qiydi, shuning uchun ikkalasi bitta manbaga ulanadi:

```json
{
  "meta": { "manba": "Sinov ma'lumotlari", "yangilangan": "2026-12-18T09:00:00+05:00" },
  "binolar": [
    { "id": "b1", "nomi": {"uz": "Bosh bino", "ru": "...", "en": "..."}, "qisqa": {"uz": "Bosh bino"},
      "x": 420, "y": 80, "w": 170, "h": 84,
      "qavat": 5, "aud": 24, "lab": 2, "dars": 38, "ariza": 3, "band": 62, "kam": 16, "kam_on": 16 }
  ]
}
```

- `x, y, w, h`: 2D xaritadagi joy va o'lcham (MVP xaritasi birliklari). 3D'da faqat kub qurish uchun kerak; haqiqiy model bo'lsa, binoning o'z joyi olinadi.
- `qavat`: kub balandligi. `band`: bandlik %, `ariza`: ochiq arizalar, `kam` / `kam_on`: kameralar va ishlayotganlari.

## 8. Haqiqiy ma'lumotni ulash (API)

1. Oraliq baza API'si (masalan FastAPI) `GET /api/v1/binolar` manzilida **xuddi shu JSON**ni qaytarsin. Web MVP ham shu manzildan o'qiydi (`js/data.js` → `CONFIG.manba = 'api'`).
2. Unity'da `CampusDataLoader → Manba = RestApi`, `Api Manzil = https://sizning-server/api/v1/`.
3. Token kerak bo'lsa: `Authorization` maydoni (`Bearer ...`).
4. WebGL build boshqa domendan API'ga murojaat qilsa, serverda **CORS** ruxsati kerak (`Access-Control-Allow-Origin`).
5. Manba javob bermasa, oxirgi ma'lumot qoladi, yuqori panelda **ESKI** yozuvi chiqadi.

Keyingi qadam sifatida odamlar oqimini haqiqiy hisoblagichlardan (turniket, Wi-Fi ulanishlari, kamera hisoblagichi) olish mumkin: API'ga, masalan, `oqim` moduli qo'shilib, `PeopleFlow` figuralar sonini shundan oladi.

## 9. Haqiqiy 3D modelni ulash (Blender yoki dron)

### Blender'da tayyorlash
- **Har bir bino alohida obyekt** bo'lsin (Join qilinmagan).
- Obyekt nomini bino id'si bilan qo'ying: `b1`, `b2`, ... yoki `b1_BoshBino`. Shunda moslash avtomatik bo'ladi.
  Nomlari boshqacha bo'lsa (masalan `Kutubxona`), Unity'da moslik ro'yxati bilan bog'laysiz (pastga qarang).
- Masshtab: **1 Blender birligi = 1 metr**. Obyektlarga `Ctrl+A → All Transforms` qo'llang.
- Yer, daraxt, yo'llar va boshqa qismlar ham modelda qolaversin, ular tegilmaydi.

### FBX eksport sozlamalari (File → Export → FBX)
- **Limit to:** Selected Objects (yoki hammasi)
- **Object Types:** Mesh (kerak bo'lsa Empty ham)
- **Transform:** Scale `1.00`, **Apply Scalings: FBX All**, Forward: **-Z Forward**, Up: **Y Up**, **Apply Transform** belgilansin
- **Geometry:** Apply Modifiers belgilansin
- Teksturalar uchun: **Path Mode: Copy** va yonidagi tugmani (Embed Textures) yoqing

### Unity'da
1. FBX'ni `Assets/CampusBrain/Model/` papkasiga tashlang.
2. Model sozlamalari (Inspector): **Scale Factor 1**, **Convert Units** yoqiq. **Apply** bosing.
3. Modelni sahnaga sudrab qo'ying (Hierarchy'ga).
4. `CampusBrain → CampusGenerator`:
   - `Haqiqiy Model Ildizi` maydoniga sahnadagi modelni torting.
   - Obyekt nomlari `b1`, `b2`... bo'lmasa: `Nom Mosliklari` ro'yxatiga qatorlar qo'shing, masalan `Model Nomi = Kutubxona`, `Bino Id = b7`.
   - Model o'z yeriga ega bo'lsa, `Yer Yaratish` ni o'chiring.
5. Play bosing. Mos topilgan binolar uchun kub yaratilmaydi: modelning o'z binosi bosiladigan bo'ladi, ustida nomi va belgilari chiqadi, tanlanganda pushti rangga bo'yaladi. Mos topilmagan id'lar uchun kub qoladi, shunda nimasi ulanmaganini darrov ko'rasiz.

Model fayli 100 MB dan katta bo'lsa, GitHub uni oddiy push bilan qabul qilmaydi: **Git LFS** o'rnating (`git lfs install`, `git lfs track "*.fbx" "*.blend"`) yoki modelni soddalashtiring.

GLB/glTF ishlatmoqchi bo'lsangiz, Unity'ga **glTFast** paketini o'rnatish kerak. FBX esa qo'shimcha paketsiz ochiladi, shuning uchun FBX tavsiya qilinadi.

### Dron fotogrammetriyasi
Dron suratlaridan (RealityCapture, Metashape, WebODM) olingan model odatda bitta yaxlit mesh bo'ladi. Uni Blender'da binolar bo'yicha bo'lib (`P → Selection`), yuqoridagi tartibda nomlang va eksport qiling. Mesh juda og'ir bo'lsa, `Decimate` modifikatori bilan soddalashtiring (WebGL uchun butun kampus ~300-500 ming uchburchakdan oshmagani yaxshi).

## Tekshirilmagan narsalar

- Skriptlar Unity muharririda ishga tushirib ko'rilmagan. Ular faqat Unity API'sining soxta nusxasi bilan C# kompilyatorida tekshirildi (eski va yangi Input variantlarida xatosiz). Haqiqiy Unity'da kichik moslash kerak bo'lib qolishi mumkin: Console'dagi xatoni yuborsangiz, tuzatib beraman.
- Ranglar URP Lit va Built-in Standard shaderlari uchun `_BaseColor` / `_Color` orqali beriladi. Boshqa shaderda bo'yalmasligi mumkin.
- Bino yozuvlari Unity'ning eski `TextMesh` komponenti bilan chiqadi. Ko'rinishi oddiy; chiroyliroq kerak bo'lsa TextMeshPro'ga o'tkazish mumkin.
- Odamlar oqimi to'liq sinov namoyishi, haqiqiy harakatni ko'rsatmaydi.
