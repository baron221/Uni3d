// Ekrandagi interfeys: yuqori panel (nom, soat, ma'lumot holati), bino ma'lumot paneli va pastdagi yordam qatori.
// Hammasi koddan quriladi, shuning uchun sahnada oldindan hech narsa yasash shart emas.
// Faqat Unity'ning standart uGUI paketi kerak (barcha shablonlarda bor).
using System;
using System.Globalization;
using UnityEngine;
using UnityEngine.UI;

namespace CampusBrain
{
    public class CampusUI : MonoBehaviour
    {
        [Header("Matnlar")]
        public string sarlavha = "NPUU Campus Brain  |  3D kampus";
        [Tooltip("Soatni Toshkent vaqtida (UTC+5) ko'rsatish. O'chirilsa, kompyuter vaqti olinadi.")]
        public bool toshkentVaqti = true;
        public int utcFarqSoat = 5;

        [Header("Ranglar")]
        public Color panelRangi = new Color(0.05f, 0.11f, 0.12f, 0.88f);
        public Color matnRangi = new Color(0.93f, 0.96f, 0.96f);
        public Color xiraRang = new Color(0.62f, 0.72f, 0.72f);
        public Color urgRang = new Color(0.36f, 0.85f, 0.80f);
        public Color ogohRang = new Color(0.98f, 0.70f, 0.22f);

        public event Action Yopildi;

        static readonly string[] Oylar = { "yanvar", "fevral", "mart", "aprel", "may", "iyun", "iyul", "avgust", "sentabr", "oktabr", "noyabr", "dekabr" };
        static readonly string[] Kunlar = { "yakshanba", "dushanba", "seshanba", "chorshanba", "payshanba", "juma", "shanba" };

        Font font;
        Text soat, sana, holat, yordam;
        GameObject panel;
        Text pSarlavha, pId, pIzoh;
        Text[] qiymatlar;
        static readonly string[] Yorliqlar = { "Qavatlar", "Auditoriyalar", "Laboratoriyalar", "Bugungi darslar", "Ochiq arizalar", "Bandlik", "Kameralar" };
        string oxirgiSoniya;

        void Awake()
        {
            font = CampusFont.Get();
            Qur();
            Yashir();
        }

        void Qur()
        {
            var canvasGo = new GameObject("CampusUI", typeof(RectTransform), typeof(Canvas), typeof(CanvasScaler), typeof(GraphicRaycaster));
            canvasGo.transform.SetParent(transform, false);
            var canvas = canvasGo.GetComponent<Canvas>();
            canvas.renderMode = RenderMode.ScreenSpaceOverlay;
            canvas.sortingOrder = 10;
            var sc = canvasGo.GetComponent<CanvasScaler>();
            sc.uiScaleMode = CanvasScaler.ScaleMode.ScaleWithScreenSize;
            sc.referenceResolution = new Vector2(1920f, 1080f);
            sc.matchWidthOrHeight = 0.5f;
            RectTransform root = canvasGo.GetComponent<RectTransform>();

            // --- Yuqori panel ---
            var top = Blok(root, "YuqoriPanel", new Vector2(0f, 1f), new Vector2(1f, 1f), new Vector2(0.5f, 1f), Vector2.zero, new Vector2(0f, 72f), panelRangi);
            var t1 = Yoz(top, "Sarlavha", sarlavha, 30, FontStyle.Bold, matnRangi, TextAnchor.MiddleLeft);
            Joy(t1.rectTransform, new Vector2(0f, 0f), new Vector2(0.4f, 1f), new Vector2(28f, 0f), new Vector2(0f, 0f));
            soat = Yoz(top, "Soat", "--:--:--", 34, FontStyle.Bold, urgRang, TextAnchor.MiddleCenter);
            Joy(soat.rectTransform, new Vector2(0.35f, 0.38f), new Vector2(0.65f, 1f), Vector2.zero, Vector2.zero);
            sana = Yoz(top, "Sana", "", 18, FontStyle.Normal, xiraRang, TextAnchor.MiddleCenter);
            Joy(sana.rectTransform, new Vector2(0.35f, 0f), new Vector2(0.65f, 0.42f), Vector2.zero, Vector2.zero);
            holat = Yoz(top, "Holat", "Ma'lumot yuklanmoqda...", 20, FontStyle.Normal, xiraRang, TextAnchor.MiddleRight);
            Joy(holat.rectTransform, new Vector2(0.6f, 0f), new Vector2(1f, 1f), Vector2.zero, new Vector2(-28f, 0f));

            // --- Pastdagi yordam qatori ---
            var past = Blok(root, "YordamQatori", new Vector2(0f, 0f), new Vector2(1f, 0f), new Vector2(0.5f, 0f), Vector2.zero, new Vector2(0f, 44f), new Color(panelRangi.r, panelRangi.g, panelRangi.b, 0.7f));
            yordam = Yoz(past, "Yordam", "", 18, FontStyle.Normal, xiraRang, TextAnchor.MiddleLeft);
            Joy(yordam.rectTransform, Vector2.zero, Vector2.one, new Vector2(24f, 0f), new Vector2(-24f, 0f));

            // --- Bino paneli (o'ng tomonda) ---
            float qator = 46f, bosh = 150f;
            float bal = bosh + qator * Yorliqlar.Length + 70f;
            var p = Blok(root, "BinoPaneli", new Vector2(1f, 1f), new Vector2(1f, 1f), new Vector2(1f, 1f), new Vector2(-24f, -96f), new Vector2(440f, bal), panelRangi);
            panel = p.gameObject;

            pSarlavha = Yoz(p, "Nomi", "", 28, FontStyle.Bold, matnRangi, TextAnchor.UpperLeft);
            pSarlavha.horizontalOverflow = HorizontalWrapMode.Wrap;
            Joy(pSarlavha.rectTransform, new Vector2(0f, 1f), new Vector2(1f, 1f), new Vector2(24f, -84f), new Vector2(-120f, -20f));
            pId = Yoz(p, "Id", "", 16, FontStyle.Normal, xiraRang, TextAnchor.UpperLeft);
            Joy(pId.rectTransform, new Vector2(0f, 1f), new Vector2(1f, 1f), new Vector2(24f, -130f), new Vector2(-24f, -96f));

            // Yopish tugmasi
            var btn = Blok(p, "Yopish", new Vector2(1f, 1f), new Vector2(1f, 1f), new Vector2(1f, 1f), new Vector2(-16f, -16f), new Vector2(96f, 40f), new Color(1f, 1f, 1f, 0.12f));
            var bt = Yoz(btn, "Matn", "Yopish", 18, FontStyle.Normal, matnRangi, TextAnchor.MiddleCenter);
            Joy(bt.rectTransform, Vector2.zero, Vector2.one, Vector2.zero, Vector2.zero);
            var b = btn.gameObject.AddComponent<Button>();
            b.targetGraphic = btn.GetComponent<Image>();
            b.onClick.AddListener(() => { Yashir(); if (Yopildi != null) Yopildi(); });

            qiymatlar = new Text[Yorliqlar.Length];
            for (int i = 0; i < Yorliqlar.Length; i++)
            {
                float y = -bosh - i * qator;
                var chiziq = Blok(p, "Chiziq" + i, new Vector2(0f, 1f), new Vector2(1f, 1f), new Vector2(0.5f, 1f), new Vector2(0f, y), new Vector2(-48f, 1f), new Color(1f, 1f, 1f, 0.08f));
                chiziq.anchoredPosition = new Vector2(0f, y);
                var l = Yoz(p, "Yorliq" + i, Yorliqlar[i], 20, FontStyle.Normal, xiraRang, TextAnchor.MiddleLeft);
                Joy(l.rectTransform, new Vector2(0f, 1f), new Vector2(0.6f, 1f), new Vector2(24f, y - qator), new Vector2(0f, y));
                var v = Yoz(p, "Qiymat" + i, "", 24, FontStyle.Bold, matnRangi, TextAnchor.MiddleRight);
                Joy(v.rectTransform, new Vector2(0.4f, 1f), new Vector2(1f, 1f), new Vector2(0f, y - qator), new Vector2(-24f, y));
                qiymatlar[i] = v;
            }

            pIzoh = Yoz(p, "Izoh", "", 16, FontStyle.Italic, xiraRang, TextAnchor.UpperLeft);
            pIzoh.horizontalOverflow = HorizontalWrapMode.Wrap;
            Joy(pIzoh.rectTransform, new Vector2(0f, 0f), new Vector2(1f, 0f), new Vector2(24f, 12f), new Vector2(-24f, 64f));
        }

        // ---------- Tashqi metodlar ----------

        public void Korsat(Bino d, Meta meta, bool eski)
        {
            if (d == null) { Yashir(); return; }
            panel.SetActive(true);
            pSarlavha.text = d.nomi != null ? d.nomi.Get("uz") : d.id;
            pId.text = "ID: " + d.id;
            qiymatlar[0].text = d.qavat.ToString();
            qiymatlar[1].text = d.aud.ToString();
            qiymatlar[2].text = d.lab.ToString();
            qiymatlar[3].text = d.dars.ToString();
            qiymatlar[4].text = d.ariza.ToString();
            qiymatlar[4].color = d.ariza > 0 ? ogohRang : matnRangi;
            qiymatlar[5].text = d.band + "%";
            qiymatlar[5].color = BuildingView.BandlikRangi(d.band);
            qiymatlar[6].text = d.kam_on + " / " + d.kam + " ishlayapti";
            qiymatlar[6].color = d.kam_on < d.kam ? BuildingView.KameraXatoRang : matnRangi;

            string manba = meta != null && !string.IsNullOrEmpty(meta.manba) ? meta.manba : "Sinov ma'lumotlari";
            string vaqt = VaqtQisqa(meta != null ? meta.yangilangan : null);
            pIzoh.text = "Manba: " + manba + (vaqt != "" ? ", " + vaqt + " holatiga" : "") + (eski ? "\nDiqqat: ma'lumot eski, manba javob bermayapti." : "");
            pIzoh.color = eski ? ogohRang : xiraRang;
        }

        public void Yashir()
        {
            if (panel != null) panel.SetActive(false);
        }

        public void SetHolat(Meta meta, bool eski, bool api)
        {
            string manba = meta != null && !string.IsNullOrEmpty(meta.manba) ? meta.manba : "noma'lum manba";
            string vaqt = VaqtQisqa(meta != null ? meta.yangilangan : null);
            holat.text = "Ma'lumot: " + manba + (api ? " (API)" : " (JSON)") + (vaqt != "" ? "  |  " + vaqt : "") + (eski ? "  |  ESKI" : "");
            holat.color = eski ? ogohRang : xiraRang;
        }

        public void SetXato(string matn)
        {
            holat.text = "Ma'lumot yuklanmadi: " + matn;
            holat.color = ogohRang;
        }

        public void SetYordam(bool kamera, bool ariza, bool bandlik, bool avto)
        {
            yordam.text =
                "Chap tugma: aylantirish   O'ng tugma: surish   G'ildirak: yaqinlashtirish   Binoga bosing: ma'lumot   " +
                "F: binoga uchish   R: boshiga   Space: avto aylanish" + (avto ? " (yoqiq)" : "") + "   |   " +
                "1 Kameralar " + (kamera ? "[+]" : "[ ]") + "   2 Arizalar " + (ariza ? "[+]" : "[ ]") + "   3 Bandlik " + (bandlik ? "[+]" : "[ ]") +
                (bandlik ? "   (yashil < 70%, sariq 70-84%, qizil 85%+)" : "");
        }

        void Update()
        {
            DateTime n = toshkentVaqti ? DateTime.UtcNow.AddHours(utcFarqSoat) : DateTime.Now;
            string s = n.ToString("HH:mm:ss", CultureInfo.InvariantCulture);
            if (s == oxirgiSoniya) return;
            oxirgiSoniya = s;
            soat.text = s;
            sana.text = n.Day + "-" + Oylar[n.Month - 1] + ", " + n.Year + "  |  " + Kunlar[(int)n.DayOfWeek];
        }

        static string VaqtQisqa(string iso)
        {
            DateTimeOffset t;
            if (!string.IsNullOrEmpty(iso) && DateTimeOffset.TryParse(iso, CultureInfo.InvariantCulture, DateTimeStyles.None, out t))
                return t.ToString("dd.MM.yyyy HH:mm", CultureInfo.InvariantCulture);
            return "";
        }

        // ---------- Yordamchi metodlar ----------

        RectTransform Blok(RectTransform ota, string nom, Vector2 aMin, Vector2 aMax, Vector2 pivot, Vector2 pos, Vector2 size, Color rang)
        {
            var go = new GameObject(nom, typeof(RectTransform), typeof(Image));
            var rt = go.GetComponent<RectTransform>();
            rt.SetParent(ota, false);
            rt.anchorMin = aMin; rt.anchorMax = aMax; rt.pivot = pivot;
            rt.anchoredPosition = pos; rt.sizeDelta = size;
            go.GetComponent<Image>().color = rang;
            return rt;
        }

        Text Yoz(RectTransform ota, string nom, string matn, int olcham, FontStyle uslub, Color rang, TextAnchor joy)
        {
            var go = new GameObject(nom, typeof(RectTransform), typeof(Text));
            go.GetComponent<RectTransform>().SetParent(ota, false);
            var t = go.GetComponent<Text>();
            t.font = font;
            t.text = matn;
            t.fontSize = olcham;
            t.fontStyle = uslub;
            t.color = rang;
            t.alignment = joy;
            t.horizontalOverflow = HorizontalWrapMode.Overflow;
            t.verticalOverflow = VerticalWrapMode.Overflow;
            t.raycastTarget = false;
            return t;
        }

        static void Joy(RectTransform rt, Vector2 aMin, Vector2 aMax, Vector2 offMin, Vector2 offMax)
        {
            rt.anchorMin = aMin; rt.anchorMax = aMax;
            rt.offsetMin = offMin; rt.offsetMax = offMax;
        }
    }
}
