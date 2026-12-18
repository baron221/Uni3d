// Binoni tanlash: bosilganda bino ajratiladi, o'ngda ma'lumot paneli chiqadi va kamera unga uchadi.
// Bo'sh joyga bosish yoki Esc tanlovni bekor qiladi. F — tanlangan binoga qayta uchish.
using UnityEngine;

namespace CampusBrain
{
    public class BuildingSelector : MonoBehaviour
    {
        public bool bosgandaUchish = true;
        public float nurUzunligi = 5000f;

        OrbitCameraController kamera;
        CampusGenerator gen;
        CampusUI ui;
        CampusDataLoader loader;
        BuildingView tanlangan;
        string tanlanganId;

        public BuildingView Tanlangan { get { return tanlangan; } }

        public void Init(OrbitCameraController k, CampusGenerator g, CampusUI u, CampusDataLoader l)
        {
            kamera = k; gen = g; ui = u; loader = l;
            kamera.Bosildi += Bosildi;
            gen.Yangilandi += MalumotYangilandi;
            ui.Yopildi += () => Tanla(null, false);
        }

        void OnDestroy()
        {
            if (kamera != null) kamera.Bosildi -= Bosildi;
            if (gen != null) gen.Yangilandi -= MalumotYangilandi;
        }

        void Bosildi(Vector2 ekran)
        {
            if (InputBridge.PointerOverUI()) return;
            Camera cam = kamera.GetComponent<Camera>();
            Ray nur = cam.ScreenPointToRay(new Vector3(ekran.x, ekran.y, 0f));
            RaycastHit hit;
            BuildingView v = null;
            if (Physics.Raycast(nur, out hit, nurUzunligi)) v = hit.collider.GetComponentInParent<BuildingView>();
            Tanla(v, bosgandaUchish);
        }

        public void Tanla(BuildingView v, bool uch)
        {
            if (tanlangan != null) tanlangan.SetTanlangan(false);
            tanlangan = v;
            tanlanganId = v != null && v.Data != null ? v.Data.id : null;
            if (v == null) { ui.Yashir(); return; }
            v.SetTanlangan(true);
            ui.Korsat(v.Data, gen.Meta, loader != null && loader.Eski);
            if (uch) kamera.FlyTo(v.WorldBounds());
        }

        // Ma'lumot yangilanganda panel ham yangilanadi (bino o'chirilgan bo'lsa yopiladi).
        void MalumotYangilandi()
        {
            if (tanlanganId == null) return;
            BuildingView v = gen.Top(tanlanganId);
            if (v == null) { Tanla(null, false); return; }
            tanlangan = v;
            v.SetTanlangan(true);
            ui.Korsat(v.Data, gen.Meta, loader != null && loader.Eski);
        }

        void Update()
        {
            if (InputBridge.Pressed(Tugma.Escape)) Tanla(null, false);
            if (InputBridge.Pressed(Tugma.F) && tanlangan != null) kamera.FlyTo(tanlangan.WorldBounds());
        }
    }
}
