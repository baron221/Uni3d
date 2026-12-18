// Kampusni ma'lumotdan quradi.
// Haqiqiy 3D model hali yo'q bo'lsa, har bir bino JSON'dagi joy va o'lcham bo'yicha
// oddiy kub bilan quriladi (qavatlar soni — balandlik). Keyin haqiqiy model qo'yilsa,
// "haqiqiyModelIldizi" ichidagi bino id'si bilan nomlangan obyekt (masalan "b1") kub o'rniga ishlatiladi.
using System;
using System.Collections.Generic;
using UnityEngine;

namespace CampusBrain
{
    public static class CampusFont
    {
        static Font f;
        public static Font Get()
        {
            if (f != null) return f;
#if UNITY_2022_2_OR_NEWER
            f = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
#else
            f = Resources.GetBuiltinResource<Font>("Arial.ttf");
#endif
            return f;
        }
    }

    // Blender'dagi obyekt nomi -> ma'lumotdagi bino id'si (masalan "Kutubxona" -> "b7").
    [Serializable]
    public class NomMoslik
    {
        public string modelNomi;
        public string binoId;
    }

    public class CampusGenerator : MonoBehaviour
    {
        [Header("Masshtab")]
        [Tooltip("Xaritadagi 1 birlik necha metr. MVP xaritasida ~0.25 m mos keladi.")]
        public float metrBirlikka = 0.25f;
        public float qavatBalandligi = 3.6f;
        public float yerChetiMetr = 60f;

        [Header("Haqiqiy model (ixtiyoriy)")]
        [Tooltip("Sahnaga qo'yilgan Blender/FBX modelning ildiz obyekti. Ichidagi bino obyektlari kub o'rniga ishlatiladi.")]
        public Transform haqiqiyModelIldizi;
        [Tooltip("Model obyekti nomi bino id'si bilan bir xil bo'lmasa (b1, b2...), shu ro'yxatda moslang.")]
        public NomMoslik[] nomMosliklari = new NomMoslik[0];
        [Tooltip("Haqiqiy model bo'lsa ham yer tekisligi yaratilsinmi")]
        public bool yerYaratish = true;

        [Header("Ranglar")]
        public Color yerRangi = new Color(0.10f, 0.18f, 0.19f);

        public Bounds KampusChegarasi { get; private set; }
        public Meta Meta { get; private set; }
        public bool Qurilgan { get; private set; }
        public IEnumerable<BuildingView> Binolar { get { return binolar.Values; } }

        public event Action Qurildi;      // birinchi marta qurilganda va binolar ro'yxati o'zgarganda
        public event Action Yangilandi;   // har bir ma'lumot yangilanishida

        readonly Dictionary<string, BuildingView> binolar = new Dictionary<string, BuildingView>();
        Vector2 markaz;          // xarita koordinatalaridagi markaz (birinchi yuklashda belgilanadi)
        bool markazBor;
        Transform ildiz;
        GameObject yer;
        bool bandlikRejimi, kameraQatlami = true, arizaQatlami = true;

        public BuildingView Top(string id)
        {
            BuildingView v;
            return id != null && binolar.TryGetValue(id, out v) ? v : null;
        }

        // Xarita (x, y) -> dunyo (X, 0, Z). Xaritada y pastga o'sadi, Unity'da Z shimolga.
        public Vector3 XaritadanDunyoga(float x, float y)
        {
            return new Vector3((x - markaz.x) * metrBirlikka, 0f, -(y - markaz.y) * metrBirlikka);
        }

        public void Apply(BinolarJavobi d)
        {
            if (d == null || d.binolar == null) return;
            Meta = d.meta;

            if (!markazBor)
            {
                float minX = float.MaxValue, minY = float.MaxValue, maxX = float.MinValue, maxY = float.MinValue;
                foreach (var b in d.binolar)
                {
                    minX = Mathf.Min(minX, b.x); minY = Mathf.Min(minY, b.y);
                    maxX = Mathf.Max(maxX, b.x + b.w); maxY = Mathf.Max(maxY, b.y + b.h);
                }
                markaz = new Vector2((minX + maxX) * 0.5f, (minY + maxY) * 0.5f);
                markazBor = true;
            }

            if (ildiz == null)
            {
                ildiz = new GameObject("Kampus").transform;
                ildiz.SetParent(transform, false);
            }

            bool royxatOzgardi = false;
            var bor = new HashSet<string>();
            foreach (var b in d.binolar)
            {
                if (string.IsNullOrEmpty(b.id)) continue;
                bor.Add(b.id);
                BuildingView v;
                if (binolar.TryGetValue(b.id, out v))
                {
                    // Joyi yoki qavatlari o'zgargan bo'lsa, kubni qayta o'lchaymiz.
                    if (!v.HaqiqiyModel) KubniJoylashtir(v.transform, v.transform.Find("Korpus"), b);
                    v.SetData(b);
                }
                else
                {
                    v = BinoYarat(b);
                    binolar[b.id] = v;
                    royxatOzgardi = true;
                }
            }

            // Ma'lumotda qolmagan binolarni olib tashlaymiz.
            var ochir = new List<string>();
            foreach (var k in binolar.Keys) if (!bor.Contains(k)) ochir.Add(k);
            foreach (var k in ochir)
            {
                if (binolar[k] != null) Destroy(binolar[k].gameObject);
                binolar.Remove(k);
                royxatOzgardi = true;
            }

            ChegaraniHisobla();
            if (yerYaratish) YerniYangila();

            if (royxatOzgardi || !Qurilgan)
            {
                Qurilgan = true;
                if (Qurildi != null) Qurildi();
            }
            if (Yangilandi != null) Yangilandi();
        }

        BuildingView BinoYarat(Bino b)
        {
            Transform model = HaqiqiyModelTop(b.id);
            var ota = new GameObject(b.id).transform;
            ota.SetParent(ildiz, false);
            bool haqiqiy = model != null;

            if (haqiqiy)
            {
                // Haqiqiy model joyida qoladi, faqat ota obyekt ostiga o'tkaziladi.
                ota.position = model.position;
                model.SetParent(ota, true);
            }
            else
            {
                var kub = GameObject.CreatePrimitive(PrimitiveType.Cube);
                kub.name = "Korpus";
                Destroy(kub.GetComponent<Collider>());   // collider'ni BuildingView o'zi qo'yadi
                kub.transform.SetParent(ota, false);
                KubniJoylashtir(ota, kub.transform, b);
            }

            var v = ota.gameObject.AddComponent<BuildingView>();
            v.Init(b, haqiqiy, CampusFont.Get());
            v.SetBandlikRejimi(bandlikRejimi);
            v.SetQatlamlar(kameraQatlami, arizaQatlami);
            return v;
        }

        void KubniJoylashtir(Transform ota, Transform kub, Bino b)
        {
            if (kub == null) return;
            float h = Mathf.Max(1, b.qavat) * qavatBalandligi;
            ota.position = XaritadanDunyoga(b.x + b.w * 0.5f, b.y + b.h * 0.5f);
            kub.localPosition = new Vector3(0f, h * 0.5f, 0f);
            kub.localScale = new Vector3(Mathf.Max(1f, b.w * metrBirlikka), h, Mathf.Max(1f, b.h * metrBirlikka));
        }

        Transform HaqiqiyModelTop(string id)
        {
            if (haqiqiyModelIldizi == null) return null;
            // 1) Moslik ro'yxatidagi nom, 2) id'ning o'zi ("b1", "b1_...", "b1 ...").
            if (nomMosliklari != null)
                foreach (var m in nomMosliklari)
                    if (m != null && m.binoId == id && !string.IsNullOrEmpty(m.modelNomi))
                    {
                        Transform t = Izla(haqiqiyModelIldizi, m.modelNomi, false);
                        if (t != null) return t;
                    }
            return Izla(haqiqiyModelIldizi, id, true);
        }

        // Ierarxiya bo'ylab (eng yuqoridagi mos obyekt) nom bo'yicha qidiradi, katta-kichik harf farqsiz.
        static Transform Izla(Transform ota, string nom, bool prefiks)
        {
            foreach (Transform t in ota)
            {
                string n = t.name;
                bool mos = string.Equals(n, nom, StringComparison.OrdinalIgnoreCase) ||
                           (prefiks && (n.StartsWith(nom + "_", StringComparison.OrdinalIgnoreCase) ||
                                        n.StartsWith(nom + " ", StringComparison.OrdinalIgnoreCase) ||
                                        n.StartsWith(nom + ".", StringComparison.OrdinalIgnoreCase)));
                if (mos) return t;
            }
            foreach (Transform t in ota)
            {
                Transform r = Izla(t, nom, prefiks);
                if (r != null) return r;
            }
            return null;
        }

        void ChegaraniHisobla()
        {
            bool bor = false;
            Bounds c = new Bounds(Vector3.zero, Vector3.zero);
            foreach (var v in binolar.Values)
            {
                if (v == null) continue;
                Bounds b = v.WorldBounds();
                if (!bor) { c = b; bor = true; } else c.Encapsulate(b);
            }
            KampusChegarasi = c;
        }

        void YerniYangila()
        {
            if (yer == null)
            {
                yer = GameObject.CreatePrimitive(PrimitiveType.Plane);
                yer.name = "Yer";
                yer.transform.SetParent(transform, false);
                var mpb = new MaterialPropertyBlock();
                mpb.SetColor("_BaseColor", yerRangi);
                mpb.SetColor("_Color", yerRangi);
                yer.GetComponent<Renderer>().SetPropertyBlock(mpb);
            }
            Bounds c = KampusChegarasi;
            // Unity'dagi Plane 10x10 birlik.
            yer.transform.position = new Vector3(c.center.x, 0f, c.center.z);
            yer.transform.localScale = new Vector3((c.size.x + yerChetiMetr * 2f) / 10f, 1f, (c.size.z + yerChetiMetr * 2f) / 10f);
        }

        // Qatlamlar: 1 — kameralar, 2 — arizalar, 3 — bandlik (web MVP'dagi qatlamlar bilan bir xil).
        public bool BandlikRejimi
        {
            get { return bandlikRejimi; }
            set { bandlikRejimi = value; foreach (var v in binolar.Values) if (v != null) v.SetBandlikRejimi(value); }
        }

        public bool KameraQatlami
        {
            get { return kameraQatlami; }
            set { kameraQatlami = value; QatlamlarniQollash(); }
        }

        public bool ArizaQatlami
        {
            get { return arizaQatlami; }
            set { arizaQatlami = value; QatlamlarniQollash(); }
        }

        void QatlamlarniQollash()
        {
            foreach (var v in binolar.Values) if (v != null) v.SetQatlamlar(kameraQatlami, arizaQatlami);
        }
    }
}
