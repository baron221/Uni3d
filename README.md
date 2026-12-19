# Uni3d: NPUU Campus Brain 3D

NPUU bosh binosining 3D modeli va uni Campus Brain dashboard'ida ko'rsatish.
Asosiy yo'l Unreal Engine 5; Unity versiyasi ham saqlanib qolgan.

## Papkalar

| Papka | Nima bor |
|---|---|
| `unreal/CampusBrain/` | Unreal Engine 5.4+ loyihasi: C++ kod, `Config`, `Content/Data` (binolar, xonalar), `Tools/blender_unreal_export.py`. Batafsil: [unreal/CampusBrain/README.md](unreal/CampusBrain/README.md) |
| `dashboard/` | Campus Brain dashboard (MVP) va API serveri `server.py`: `/api/v1/xonalar` (xonalar holati), "3D bino" yorlig'i. Batafsil: [dashboard/README.md](dashboard/README.md) |
| `unity/CampusBrain3D/` | Birinchi Unity versiyasi (skriptlar va sinov ma'lumotlari). Batafsil: [unity/CampusBrain3D/README.md](unity/CampusBrain3D/README.md) |

Blender modeli (`univ-app.blend`) va undan eksport qilingan fayllar (`.glb`, `.fbx`) shu omborga Git LFS orqali qo'shiladi.

## Ish tartibi

1. Bir marta: `git lfs install`, keyin omborni klon qiling.
2. Har vazifa uchun alohida tarmoq (branch) oching: `git checkout -b blender/3-eksport`.
   Nomi: `<rol>/<issue raqami>-<qisqa nom>` (rollar: `blender`, `unreal`, `dashboard`, `umumiy`).
3. Ishni commit qilib, tarmoqni push qiling va `main` ga Pull Request oching.
   PR tavsifida issue'ni ko'rsating: `Closes #3`.
4. `main` ga to'g'ridan-to'g'ri push qilmang; PR ko'rib chiqilgach birlashtiriladi.

## Katta fayllar (Git LFS)

`.gitattributes` da `.blend`, `.fbx`, `.glb`, `.obj`, `.uasset`, `.umap`, teksturalar va video LFS'ga yo'naltirilgan.
Yangi turdagi katta fayl qo'shilsa: `git lfs track "*.kengaytma"` va `.gitattributes` ni commit qiling.
Fayl LFS'ga tushganini tekshirish: `git lfs ls-files`.

Unreal'ning `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/` papkalari omborga kirmaydi.
