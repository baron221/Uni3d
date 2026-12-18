// Sahnadagi bitta bino: ma'lumoti, rangi, yozuvi va belgilari (ariza, kamera).
// Vaqtinchalik kub uchun ham, keyin qo'yiladigan haqiqiy 3D model uchun ham ishlaydi.
// Bu komponent masshtablanmagan ota obyektda turadi, bino shakli esa uning bolalarida.
using UnityEngine;

namespace CampusBrain
{
    public class BuildingView : MonoBehaviour
    {
        public static readonly Color AsosiyRang = new Color(0.80f, 0.85f, 0.89f);
        public static readonly Color TanlanganRang = new Color(0.93f, 0.35f, 0.60f);   // pushti urg'u (MVP bilan bir xil)
        public static readonly Color ArizaRang = new Color(0.98f, 0.70f, 0.22f);
        public static readonly Color KameraXatoRang = new Color(0.92f, 0.30f, 0.28f);

        public Bino Data { get; private set; }
        public bool HaqiqiyModel { get; private set; }

        Renderer[] renderers;
        MaterialPropertyBlock mpb;
        TextMesh yozuv;
        GameObject arizaBelgi;
        TextMesh arizaSon;
        GameObject kameraBelgi;
        BoxCollider avtoCollider;
        bool tanlangan, bandlikRejimi;
        bool kameraQatlami = true, arizaQatlami = true;

        static readonly int BaseColorId = Shader.PropertyToID("_BaseColor"); // URP
        static readonly int ColorId = Shader.PropertyToID("_Color");         // Built-in

        public void Init(Bino d, bool haqiqiyModel, Font font)
        {
            HaqiqiyModel = haqiqiyModel;
            renderers = GetComponentsInChildren<Renderer>();
            mpb = new MaterialPropertyBlock();

            // Bosish uchun collider kerak.
            if (GetComponentInChildren<Collider>() == null)
            {
                avtoCollider = gameObject.AddComponent<BoxCollider>();
            }

            yozuv = YozuvYarat("Yozuv", font, 40, Color.white);
            arizaBelgi = GameObject.CreatePrimitive(PrimitiveType.Sphere);
            arizaBelgi.name = "ArizaBelgi";
            Destroy(arizaBelgi.GetComponent<Collider>());
            arizaBelgi.transform.SetParent(transform, false);
            Rangla(arizaBelgi.GetComponent<Renderer>(), ArizaRang);
            arizaSon = YozuvYarat("ArizaSon", font, 36, ArizaRang);

            kameraBelgi = GameObject.CreatePrimitive(PrimitiveType.Cube);
            kameraBelgi.name = "KameraBelgi";
            Destroy(kameraBelgi.GetComponent<Collider>());
            kameraBelgi.transform.SetParent(transform, false);
            Rangla(kameraBelgi.GetComponent<Renderer>(), KameraXatoRang);

            SetData(d);
        }

        TextMesh YozuvYarat(string nom, Font font, int fontSize, Color rang)
        {
            var go = new GameObject(nom);
            go.transform.SetParent(transform, false);
            var tm = go.AddComponent<TextMesh>();
            tm.font = font;
            tm.fontSize = fontSize;
            tm.characterSize = 0.25f;
            tm.anchor = TextAnchor.LowerCenter;
            tm.alignment = TextAlignment.Center;
            tm.color = rang;
            if (font != null) go.GetComponent<MeshRenderer>().sharedMaterial = font.material;
            return tm;
        }

        // Bino bilan birga aylanmaydigan, dunyo o'lchamidagi chegaralar.
        public Bounds WorldBounds()
        {
            Bounds b = new Bounds(transform.position, Vector3.zero);
            bool bor = false;
            foreach (var r in renderers)
            {
                if (r == null) continue;
                if (!bor) { b = r.bounds; bor = true; } else b.Encapsulate(r.bounds);
            }
            return b;
        }

        Bounds LocalBounds()
        {
            Bounds w = WorldBounds();
            Vector3 c = transform.InverseTransformPoint(w.center);
            Vector3 s = transform.lossyScale;
            Vector3 size = new Vector3(
                s.x != 0 ? w.size.x / Mathf.Abs(s.x) : 0f,
                s.y != 0 ? w.size.y / Mathf.Abs(s.y) : 0f,
                s.z != 0 ? w.size.z / Mathf.Abs(s.z) : 0f);
            return new Bounds(c, size);
        }

        public void SetData(Bino d)
        {
            Data = d;
            gameObject.name = d.id + " " + (d.nomi != null ? d.nomi.uz : "");
            yozuv.text = d.qisqa != null ? d.qisqa.Get("uz") : (d.nomi != null ? d.nomi.Get("uz") : d.id);
            if (avtoCollider != null)
            {
                Bounds lb = LocalBounds();
                avtoCollider.center = lb.center;
                avtoCollider.size = lb.size;
            }
            JoylashtirBelgilar();
            Yangila();
        }

        void JoylashtirBelgilar()
        {
            Bounds b = WorldBounds();
            float tom = b.max.y;
            Vector3 c = b.center;
            float o = Mathf.Clamp(Mathf.Min(b.size.x, b.size.z) * 0.18f, 2.5f, 6f);

            yozuv.transform.position = new Vector3(c.x, tom + 2f, c.z);
            yozuv.characterSize = o * 0.09f;

            arizaBelgi.transform.position = new Vector3(b.min.x + o, tom + o * 0.8f, b.min.z + o);
            arizaBelgi.transform.localScale = Vector3.one;
            SetWorldScale(arizaBelgi.transform, Vector3.one * o);
            arizaSon.transform.position = arizaBelgi.transform.position + Vector3.up * o * 0.6f;
            arizaSon.characterSize = o * 0.08f;

            kameraBelgi.transform.position = new Vector3(b.max.x - o, tom + o * 0.6f, b.min.z + o);
            SetWorldScale(kameraBelgi.transform, new Vector3(o * 1.2f, o * 0.6f, o * 0.6f));
        }

        static void SetWorldScale(Transform t, Vector3 dunyo)
        {
            Vector3 p = t.parent != null ? t.parent.lossyScale : Vector3.one;
            t.localScale = new Vector3(
                p.x != 0 ? dunyo.x / p.x : dunyo.x,
                p.y != 0 ? dunyo.y / p.y : dunyo.y,
                p.z != 0 ? dunyo.z / p.z : dunyo.z);
        }

        public void SetTanlangan(bool v) { tanlangan = v; Yangila(); }
        public void SetBandlikRejimi(bool v) { bandlikRejimi = v; Yangila(); }
        public void SetQatlamlar(bool kamera, bool ariza) { kameraQatlami = kamera; arizaQatlami = ariza; Yangila(); }

        public static Color BandlikRangi(int band)
        {
            if (band >= 85) return new Color(0.92f, 0.33f, 0.30f);   // qizil: juda band
            if (band >= 70) return new Color(0.98f, 0.72f, 0.25f);   // sariq
            return new Color(0.25f, 0.75f, 0.55f);                   // yashil
        }

        void Yangila()
        {
            if (Data == null) return;

            // Haqiqiy modelning o'z teksturasi saqlanishi uchun u faqat tanlanganda yoki
            // bandlik rejimida bo'yaladi. Vaqtinchalik kub esa doim bo'yaladi.
            bool boya = !HaqiqiyModel || tanlangan || bandlikRejimi;
            Color c = tanlangan ? TanlanganRang : bandlikRejimi ? BandlikRangi(Data.band) : AsosiyRang;
            foreach (var r in renderers)
            {
                if (r == null) continue;
                if (boya)
                {
                    r.GetPropertyBlock(mpb);
                    mpb.SetColor(BaseColorId, c);
                    mpb.SetColor(ColorId, c);
                    r.SetPropertyBlock(mpb);
                }
                else r.SetPropertyBlock(new MaterialPropertyBlock());
            }

            arizaBelgi.SetActive(arizaQatlami && Data.ariza > 0);
            arizaSon.gameObject.SetActive(arizaBelgi.activeSelf);
            arizaSon.text = Data.ariza.ToString();
            kameraBelgi.SetActive(kameraQatlami && Data.kam_on < Data.kam);
        }

        static void Rangla(Renderer r, Color c)
        {
            var b = new MaterialPropertyBlock();
            b.SetColor(BaseColorId, c);
            b.SetColor(ColorId, c);
            r.SetPropertyBlock(b);
        }

        // Yozuvlar doim kameraga qarab turadi.
        void LateUpdate()
        {
            var cam = Camera.main;
            if (cam == null) return;
            Quaternion q = cam.transform.rotation;
            yozuv.transform.rotation = q;
            arizaSon.transform.rotation = q;
        }
    }
}
