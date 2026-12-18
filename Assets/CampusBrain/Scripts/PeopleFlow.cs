// "Odamlar oqimi" namoyishi (sinov): kichik figuralar binolar orasida yo'laklar bo'ylab yuradi.
// Yo'laklar avtomatik quriladi: binolarni kesib o'tmaydigan bitta asosiy ko'cha va har bir
// binodan unga tushadigan yo'lak. NavMesh shart emas, shuning uchun WebGL'da ham yengil ishlaydi.
// Keyin haqiqiy ma'lumot (turniket, Wi-Fi, kamera hisoblagichlari) kelganda, figuralar soni va
// yo'nalishini shu ma'lumotdan olish mumkin (README'ga qarang).
using System.Collections.Generic;
using UnityEngine;

namespace CampusBrain
{
    public class PeopleFlow : MonoBehaviour
    {
        [Header("Figuralar")]
        [Range(0, 400)] public int soni = 90;
        public float yurishTezligi = 1.4f;       // m/s
        [Tooltip("Namoyish uchun tezlashtirish")]
        public float tezlashtirish = 5f;
        public Vector2 ichkaridaSoniya = new Vector2(2f, 10f);
        public float yolakEni = 3f;
        public bool yolaklarniChizish = true;

        [Header("Ranglar")]
        public Color odamRangi = new Color(0.35f, 0.85f, 0.80f);
        public Color yolakRangi = new Color(0.20f, 0.29f, 0.30f);

        class Kirish
        {
            public BuildingView bino;
            public readonly List<Vector3> yol = new List<Vector3>();   // eshikdan asosiy ko'chagacha
            public float vazn;        // qanchalik ko'p odam boradi (bandlikka qarab)
        }

        class Agent
        {
            public Transform t;
            public readonly List<Vector3> yol = new List<Vector3>();
            public int i;
            public float tezlik;
            public float kutish;
            public int qayerda;       // hozirgi bino indeksi
            public Vector3 siljish;   // bir-birining ustiga tushmasligi uchun
        }

        readonly List<Kirish> kirishlar = new List<Kirish>();
        readonly List<Agent> agentlar = new List<Agent>();
        Transform ildiz;
        float kochaZ;
        float kochaJoyi;   // ko'cha chizig'idan eng yaqin binogacha masofa

        public void Rebuild(CampusGenerator g)
        {

            if (ildiz != null) Destroy(ildiz.gameObject);
            ildiz = new GameObject("OdamlarOqimi").transform;
            ildiz.SetParent(transform, false);
            kirishlar.Clear();
            agentlar.Clear();

            var binolar = new List<BuildingView>(g.Binolar);
            if (binolar.Count < 2) return;

            // Har bir bino uchun yerdagi to'rtburchak (dunyo koordinatalarida).
            var rects = new List<Rect>();
            foreach (var b in binolar)
            {
                Bounds w = b.WorldBounds();
                rects.Add(Rect.MinMaxRect(w.min.x, w.min.z, w.max.x, w.max.z));
            }

            kochaZ = KochaTop(rects, g.KampusChegarasi);

            for (int i = 0; i < binolar.Count; i++)
            {
                Rect r = rects[i];
                bool janubda = r.center.y < kochaZ;            // bino ko'chadan janubdami
                float eshikZ = janubda ? r.yMax : r.yMin;      // ko'chaga qaragan tomoni
                float tashqari = eshikZ + (janubda ? 0.5f : -0.5f);
                var k = new Kirish();
                k.bino = binolar[i];
                k.vazn = 0.2f + Mathf.Max(0, binolar[i].Data.band) / 100f;

                float x = YolakX(r, eshikZ, rects, i);
                if (!float.IsNaN(x))
                {
                    k.yol.Add(new Vector3(x, 0f, tashqari));
                    k.yol.Add(new Vector3(x, 0f, kochaZ));
                }
                else
                {
                    // Oldida boshqa bino turibdi: avval yon tomonga chiqib, keyin ko'chaga boradi.
                    float yz = tashqari + (janubda ? 1f : -1f) * yolakEni;
                    float yx = YonYolakX(r, eshikZ, yz, rects, i);
                    k.yol.Add(new Vector3(r.center.x, 0f, tashqari));
                    k.yol.Add(new Vector3(r.center.x, 0f, yz));
                    k.yol.Add(new Vector3(yx, 0f, yz));
                    k.yol.Add(new Vector3(yx, 0f, kochaZ));
                }
                kirishlar.Add(k);
            }

            if (yolaklarniChizish) Chiz();

            for (int n = 0; n < soni; n++) AgentYarat(n);
        }

        // Hech bir binoni kesib o'tmaydigan, markazga eng yaqin gorizontal chiziq.
        // Yetarli bo'sh joy bo'lmasa, binolardan eng uzoq chiziq olinadi.
        float KochaTop(List<Rect> rects, Bounds c)
        {
            float yaxshi = float.NaN, yaxshiMasofa = float.MaxValue;
            float zaxira = c.center.z, zaxiraJoy = -1f;
            float kerak = yolakEni * 0.5f;
            for (float z = c.min.z; z <= c.max.z; z += 0.25f)
            {
                float joy = float.MaxValue;
                foreach (var r in rects)
                {
                    float d = z < r.yMin ? r.yMin - z : z > r.yMax ? z - r.yMax : 0f;
                    joy = Mathf.Min(joy, d);
                }
                float m = Mathf.Abs(z - c.center.z);
                if (joy >= kerak && m < yaxshiMasofa) { yaxshi = z; yaxshiMasofa = m; kochaJoyi = joy; }
                if (joy > zaxiraJoy) { zaxira = z; zaxiraJoy = joy; }
            }
            if (float.IsNaN(yaxshi)) { kochaJoyi = zaxiraJoy; return zaxira; }
            return yaxshi;
        }

        // Bino eshigidan ko'chagacha boshqa binoni kesmaydigan yo'lak X'i.
        float YolakX(Rect r, float eshikZ, List<Rect> rects, int oz)
        {
            float z0 = Mathf.Min(eshikZ, kochaZ), z1 = Mathf.Max(eshikZ, kochaZ);
            float chet = yolakEni * 0.5f + 0.5f;
            float yarim = r.width * 0.5f - chet;
            for (float d = 0f; d <= yarim; d += 0.5f)
            {
                for (int s = 0; s < 2; s++)
                {
                    float x = r.center.x + (s == 0 ? d : -d);
                    bool bosh = true;
                    for (int j = 0; j < rects.Count && bosh; j++)
                    {
                        if (j == oz) continue;
                        Rect q = rects[j];
                        if (x > q.xMin - chet && x < q.xMax + chet && z1 > q.yMin && z0 < q.yMax) bosh = false;
                    }
                    if (bosh) return x;
                }
            }
            return float.NaN;   // bino kengligida bo'sh yo'lak yo'q
        }

        // Bino yonidan o'tadigan yo'lak: eshik chizig'i bo'ylab chetga chiqib, keyin ko'chaga.
        float YonYolakX(Rect r, float eshikZ, float yz, List<Rect> rects, int oz)
        {
            float z0 = Mathf.Min(yz, kochaZ), z1 = Mathf.Max(yz, kochaZ);
            float chet = yolakEni * 0.5f + 0.5f;
            for (float d = 0f; d <= 120f; d += 0.5f)
            {
                for (int s = 0; s < 2; s++)
                {
                    float x = s == 0 ? r.xMax + chet + d : r.xMin - chet - d;
                    float xa = Mathf.Min(x, r.center.x), xb = Mathf.Max(x, r.center.x);
                    bool bosh = true;
                    for (int j = 0; j < rects.Count && bosh; j++)
                    {
                        if (j == oz) continue;
                        Rect q = rects[j];
                        if (x > q.xMin - chet && x < q.xMax + chet && z1 > q.yMin && z0 < q.yMax) bosh = false;      // tik qism
                        if (yz > q.yMin - chet && yz < q.yMax + chet && xb > q.xMin && xa < q.xMax) bosh = false;   // yon qism
                    }
                    if (bosh) return x;
                }
            }
            return r.center.x;
        }

        void Chiz()
        {
            float minX = float.MaxValue, maxX = float.MinValue;
            foreach (var k in kirishlar)
            {
                Vector3 oxiri = k.yol[k.yol.Count - 1];
                minX = Mathf.Min(minX, oxiri.x);
                maxX = Mathf.Max(maxX, oxiri.x);
                for (int i = 0; i + 1 < k.yol.Count; i++) Segment(k.yol[i], k.yol[i + 1], yolakEni);
            }
            Segment(new Vector3(minX - yolakEni, 0f, kochaZ), new Vector3(maxX + yolakEni, 0f, kochaZ), Mathf.Clamp(kochaJoyi * 2f - 0.4f, 1.5f, yolakEni * 2f));
        }

        void Segment(Vector3 a, Vector3 b, float en)
        {
            Vector3 d = b - a;
            float l = d.magnitude;
            if (l < 0.01f) return;
            var go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = "Yolak";
            Destroy(go.GetComponent<Collider>());
            go.transform.SetParent(ildiz, false);
            go.transform.position = (a + b) * 0.5f + Vector3.up * 0.03f;
            go.transform.rotation = Quaternion.LookRotation(d.normalized, Vector3.up);
            go.transform.localScale = new Vector3(en, 0.05f, l + en);
            Rangla(go.GetComponent<Renderer>(), yolakRangi);
        }

        void AgentYarat(int n)
        {
            var go = GameObject.CreatePrimitive(PrimitiveType.Capsule);
            go.name = "Odam" + n;
            Destroy(go.GetComponent<Collider>());   // bosishga xalaqit bermasin
            go.transform.SetParent(ildiz, false);
            go.transform.localScale = new Vector3(0.8f, 0.9f, 0.8f);   // ~1.8 m
            float t = Random.Range(-0.15f, 0.15f);
            Rangla(go.GetComponent<Renderer>(), new Color(
                Mathf.Clamp01(odamRangi.r + t), Mathf.Clamp01(odamRangi.g + t * 0.5f), Mathf.Clamp01(odamRangi.b - t)));

            var a = new Agent();
            a.t = go.transform;
            a.tezlik = yurishTezligi * Random.Range(0.8f, 1.2f);
            a.siljish = new Vector3(Random.Range(-1f, 1f), 0f, Random.Range(-1f, 1f)) * (yolakEni * 0.35f);
            a.qayerda = Tanla(-1);
            YangiSafar(a);
            // Boshida hamma bir joyda turmasin: yo'lning tasodifiy nuqtasidan boshlaymiz.
            a.i = Random.Range(0, a.yol.Count - 1);
            a.t.position = Vector3.Lerp(a.yol[a.i], a.yol[a.i + 1], Random.value) + a.siljish + Vector3.up * 0.9f;
            agentlar.Add(a);
        }

        int Tanla(int istisno)
        {
            float jami = 0f;
            for (int i = 0; i < kirishlar.Count; i++) if (i != istisno) jami += kirishlar[i].vazn;
            float r = Random.value * jami;
            for (int i = 0; i < kirishlar.Count; i++)
            {
                if (i == istisno) continue;
                r -= kirishlar[i].vazn;
                if (r <= 0f) return i;
            }
            return istisno == 0 ? 1 : 0;
        }

        void YangiSafar(Agent a)
        {
            int dan = a.qayerda, ga = Tanla(dan);
            Kirish A = kirishlar[dan], B = kirishlar[ga];
            a.yol.Clear();
            a.yol.AddRange(A.yol);                                         // binodan ko'chaga
            for (int i = B.yol.Count - 1; i >= 0; i--) a.yol.Add(B.yol[i]); // ko'chadan binoga
            a.i = 0;
            a.qayerda = ga;
            a.t.position = A.yol[0] + a.siljish + Vector3.up * 0.9f;
            a.t.gameObject.SetActive(true);
        }

        void Update()
        {
            if (agentlar.Count == 0) return;
            float dt = Time.deltaTime * tezlashtirish;
            foreach (var a in agentlar)
            {
                if (a.kutish > 0f)
                {
                    a.kutish -= dt;
                    if (a.kutish <= 0f) YangiSafar(a);
                    continue;
                }

                Vector3 nishon = a.yol[a.i + 1] + a.siljish + Vector3.up * 0.9f;
                Vector3 p = Vector3.MoveTowards(a.t.position, nishon, a.tezlik * dt);
                Vector3 yon = nishon - a.t.position;
                yon.y = 0f;
                if (yon.sqrMagnitude > 0.0001f) a.t.rotation = Quaternion.LookRotation(yon.normalized, Vector3.up);
                a.t.position = p;

                if ((p - nishon).sqrMagnitude < 0.01f)
                {
                    a.i++;
                    if (a.i >= a.yol.Count - 1)
                    {
                        // Binoga kirdi: biroz ichkarida turadi.
                        a.t.gameObject.SetActive(false);
                        a.kutish = Random.Range(ichkaridaSoniya.x, ichkaridaSoniya.y);
                    }
                }
            }
        }

        static void Rangla(Renderer r, Color c)
        {
            var b = new MaterialPropertyBlock();
            b.SetColor("_BaseColor", c);
            b.SetColor("_Color", c);
            r.SetPropertyBlock(b);
        }
    }
}
