// Ma'lumot yuklovchi: StreamingAssets'dagi JSON yoki REST API.
// Belgilangan oraliqda qayta yuklaydi. Manba ishlamasa, oxirgi ma'lumot qoladi
// va "eski" deb belgilanadi (web MVP'dagi data.js bilan bir xil mantiq).
using System;
using System.Collections;
using UnityEngine;
using UnityEngine.Networking;

namespace CampusBrain
{
    public class CampusDataLoader : MonoBehaviour
    {
        public enum ManbaTuri { StreamingAssetsJson, RestApi }

        [Header("Manba")]
        public ManbaTuri manba = ManbaTuri.StreamingAssetsJson;
        [Tooltip("StreamingAssets ichidagi fayl yo'li")]
        public string jsonFayl = "data/binolar.json";
        [Tooltip("API bazaviy manzili. Oxiriga 'binolar' qo'shiladi: .../api/v1/binolar")]
        public string apiManzil = "http://localhost:8000/api/v1/";
        public string apiModul = "binolar";
        [Tooltip("Ixtiyoriy: 'Bearer ...' kabi sarlavha. Bo'sh qolsa yuborilmaydi.")]
        public string authorization = "";

        [Header("Yangilash")]
        [Min(10f)] public float yangilashSoniya = 300f;   // 5 daqiqa, MVP bilan bir xil
        [Min(2)] public int timeoutSoniya = 10;

        public BinolarJavobi Oxirgi { get; private set; }
        public bool Eski { get; private set; }
        public string OxirgiXato { get; private set; }
        public DateTime OxirgiMuvaffaqiyat { get; private set; }

        public event Action<BinolarJavobi> Yangilandi;   // yangi ma'lumot keldi
        public event Action<bool> HolatOzgardi;           // true = eski ma'lumot ko'rsatilmoqda

        Coroutine sikl;

        void OnEnable() { sikl = StartCoroutine(Sikl()); }

        void OnDisable()
        {
            if (sikl != null) StopCoroutine(sikl);
            sikl = null;
        }

        public void HozirYangila() { StartCoroutine(BirMarta()); }

        IEnumerator Sikl()
        {
            while (true)
            {
                yield return BirMarta();
                yield return new WaitForSecondsRealtime(yangilashSoniya);
            }
        }

        public string Manzil()
        {
            if (manba == ManbaTuri.RestApi)
            {
                string b = apiManzil.EndsWith("/") ? apiManzil : apiManzil + "/";
                return b + apiModul;
            }
            string p = Application.streamingAssetsPath + "/" + jsonFayl;
            // WebGL va Android'da yo'l allaqachon URL bo'ladi, boshqa joyda file:// kerak.
            return p.Contains("://") ? p : "file://" + p;
        }

        IEnumerator BirMarta()
        {
            string url = Manzil();
            using (UnityWebRequest req = UnityWebRequest.Get(url))
            {
                req.timeout = timeoutSoniya;
                if (manba == ManbaTuri.RestApi && !string.IsNullOrEmpty(authorization))
                    req.SetRequestHeader("Authorization", authorization);
                yield return req.SendWebRequest();

                if (req.result != UnityWebRequest.Result.Success)
                {
                    Xato(url + ": " + req.error);
                    yield break;
                }

                BinolarJavobi d = null;
                try { d = JsonUtility.FromJson<BinolarJavobi>(req.downloadHandler.text); }
                catch (Exception e) { Xato("JSON o'qilmadi: " + e.Message); yield break; }

                if (d == null || d.binolar == null || d.binolar.Length == 0)
                {
                    Xato("JSON'da 'binolar' ro'yxati yo'q yoki bo'sh");
                    yield break;
                }

                Oxirgi = d;
                OxirgiXato = null;
                OxirgiMuvaffaqiyat = DateTime.Now;
                bool oldin = Eski;
                Eski = false;
                if (Yangilandi != null) Yangilandi(d);
                if (oldin && HolatOzgardi != null) HolatOzgardi(false);
            }
        }

        void Xato(string matn)
        {
            OxirgiXato = matn;
            Debug.LogWarning("[CampusBrain] Ma'lumot yuklanmadi: " + matn);
            if (Oxirgi != null && !Eski)
            {
                Eski = true;
                if (HolatOzgardi != null) HolatOzgardi(true);
            }
        }
    }
}
