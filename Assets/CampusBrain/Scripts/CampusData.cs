// Campus Brain 3D — ma'lumot modellari.
// Tuzilish web MVP'dagi data/binolar.json bilan bir xil, shuning uchun
// dashboard va 3D sahna bitta manbadan (JSON yoki API) o'qiydi.
using System;

namespace CampusBrain
{
    [Serializable]
    public class Matn
    {
        public string uz;
        public string ru;
        public string en;

        public string Get(string til)
        {
            string s = til == "ru" ? ru : til == "en" ? en : uz;
            return string.IsNullOrEmpty(s) ? (uz ?? "") : s;
        }
    }

    [Serializable]
    public class Meta
    {
        public string manba;        // masalan: "Sinov ma'lumotlari"
        public string yangilangan;  // ISO vaqt: 2026-12-18T09:00:00+05:00
    }

    // Bitta bino. x, y, w, h — 2D xaritadagi koordinatalar (MVP xaritasi bilan bir xil birlik).
    [Serializable]
    public class Bino
    {
        public string id;
        public Matn nomi;
        public Matn qisqa;
        public float x;
        public float y;
        public float w;
        public float h;
        public int qavat;   // qavatlar soni
        public int aud;     // auditoriyalar
        public int lab;     // laboratoriyalar
        public int dars;    // bugungi darslar
        public int ariza;   // ochiq arizalar (ta'mirlash va h.k.)
        public int band;    // bandlik, %
        public int kam;     // kameralar soni
        public int kam_on;  // ishlayotgan kameralar
    }

    [Serializable]
    public class BinolarJavobi
    {
        public Meta meta;
        public string izoh;
        public Bino[] binolar;
    }
}
