// Sahnani ishga tushiruvchi asosiy komponent.
// Bo'sh GameObject'ga faqat shu skriptni qo'shib Play bossangiz bas: kamera, yorug'lik, UI,
// ma'lumot yuklovchi, binolar va odamlar oqimi o'zi yaratiladi va bir-biriga ulanadi.
// Sozlamalarni o'zgartirish uchun kerakli komponentlarni (CampusDataLoader, CampusGenerator,
// PeopleFlow, CampusUI) shu obyektga oldindan qo'shib, Inspector'da tahrirlang.
using UnityEngine;
using UnityEngine.EventSystems;

namespace CampusBrain
{
    [DisallowMultipleComponent]
    public class CampusBootstrap : MonoBehaviour
    {
        [Header("Sahna")]
        public Color osmonRangi = new Color(0.04f, 0.09f, 0.10f);
        [Tooltip("Sahnada yorug'lik bo'lmasa, quyosh (Directional Light) yaratiladi")]
        public bool yoruglikYaratish = true;
        public bool odamlarOqimi = true;

        CampusDataLoader loader;
        CampusGenerator gen;
        PeopleFlow oqim;
        CampusUI ui;
        BuildingSelector selector;
        OrbitCameraController kamera;

        void Awake()
        {
            loader = Ensure<CampusDataLoader>();
            gen = Ensure<CampusGenerator>();
            ui = Ensure<CampusUI>();
            selector = Ensure<BuildingSelector>();
            oqim = odamlarOqimi ? Ensure<PeopleFlow>() : GetComponent<PeopleFlow>();

            KameraniTayyorla();
            if (yoruglikYaratish) YoruglikniTayyorla();
            EventSystemniTayyorla();

            selector.Init(kamera, gen, ui, loader);

            loader.Yangilandi += d =>
            {
                gen.Apply(d);
                ui.SetHolat(d.meta, false, loader.manba == CampusDataLoader.ManbaTuri.RestApi);
            };
            loader.HolatOzgardi += eski =>
            {
                ui.SetHolat(gen.Meta, eski, loader.manba == CampusDataLoader.ManbaTuri.RestApi);
                if (selector.Tanlangan != null) ui.Korsat(selector.Tanlangan.Data, gen.Meta, eski);
            };
            gen.Qurildi += () =>
            {
                kamera.SetHome(gen.KampusChegarasi);
                if (oqim != null && oqim.enabled) oqim.Rebuild(gen);
            };
        }

        void Start()
        {
            YordamniYangila();
        }

        void Update()
        {
            // Qatlamlar: web MVP'dagi kabi.
            bool o = false;
            if (InputBridge.Pressed(Tugma.Alpha1)) { gen.KameraQatlami = !gen.KameraQatlami; o = true; }
            if (InputBridge.Pressed(Tugma.Alpha2)) { gen.ArizaQatlami = !gen.ArizaQatlami; o = true; }
            if (InputBridge.Pressed(Tugma.Alpha3)) { gen.BandlikRejimi = !gen.BandlikRejimi; o = true; }
            if (InputBridge.Pressed(Tugma.Space)) o = true;

            // Kamera o'zi avto rejimga o'tishi mumkin, shuni ham kuzatamiz.
            if (o || kamera.avtoAylanish != oxirgiAvto) YordamniYangila();

            if (loader.OxirgiXato != null && loader.Oxirgi == null && !xatoKorsatildi)
            {
                ui.SetXato(loader.OxirgiXato);
                xatoKorsatildi = true;
            }
        }

        bool oxirgiAvto, xatoKorsatildi;

        void YordamniYangila()
        {
            oxirgiAvto = kamera.avtoAylanish;
            ui.SetYordam(gen.KameraQatlami, gen.ArizaQatlami, gen.BandlikRejimi, kamera.avtoAylanish);
        }

        T Ensure<T>() where T : Component
        {
            T c = GetComponent<T>();
            return c != null ? c : gameObject.AddComponent<T>();
        }

        void KameraniTayyorla()
        {
            Camera cam = Camera.main;
            if (cam == null)
            {
                var go = new GameObject("Main Camera");
                go.tag = "MainCamera";
                cam = go.AddComponent<Camera>();
            }
            cam.clearFlags = CameraClearFlags.SolidColor;
            cam.backgroundColor = osmonRangi;
            kamera = cam.GetComponent<OrbitCameraController>();
            if (kamera == null) kamera = cam.gameObject.AddComponent<OrbitCameraController>();
        }

        void YoruglikniTayyorla()
        {
            Light quyosh = RenderSettings.sun;
            if (quyosh == null)
            {
                var mavjud = GameObject.Find("Directional Light");
                if (mavjud != null) quyosh = mavjud.GetComponent<Light>();
            }
            if (quyosh == null)
            {
                var go = new GameObject("Quyosh");
                quyosh = go.AddComponent<Light>();
                quyosh.type = LightType.Directional;
                quyosh.intensity = 1.1f;
                quyosh.shadows = LightShadows.Soft;
                go.transform.rotation = Quaternion.Euler(50f, -30f, 0f);
                RenderSettings.sun = quyosh;
            }
            RenderSettings.ambientMode = UnityEngine.Rendering.AmbientMode.Flat;
            RenderSettings.ambientLight = new Color(0.35f, 0.42f, 0.45f);
        }

        void EventSystemniTayyorla()
        {
            if (EventSystem.current != null || GameObject.Find("EventSystem") != null) return;
            var go = new GameObject("EventSystem", typeof(EventSystem));
#if ENABLE_LEGACY_INPUT_MANAGER
            go.AddComponent<StandaloneInputModule>();
#elif ENABLE_INPUT_SYSTEM
            go.AddComponent<UnityEngine.InputSystem.UI.InputSystemUIInputModule>();
#endif
        }
    }
}
