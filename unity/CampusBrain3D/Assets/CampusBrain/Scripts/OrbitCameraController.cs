// Kamera: aylantirish (orbit), yaqinlashtirish (zoom), surish (pan) va binoga silliq uchib borish.
// Sichqoncha: chap tugma bilan sudrash — aylantirish; o'ng/o'rta tugma yoki Shift+chap — surish;
// g'ildirak — zoom. Klaviatura: WASD/strelkalar — surish, Q/E — burish, R — boshlang'ich ko'rinish,
// Space — avtomatik aylanish (video devor rejimi).
using System;
using UnityEngine;

namespace CampusBrain
{
    [RequireComponent(typeof(Camera))]
    public class OrbitCameraController : MonoBehaviour
    {
        [Header("Boshlang'ich holat")]
        public Vector3 pivot = Vector3.zero;
        public float yaw = 35f;
        public float pitch = 42f;
        public float distance = 260f;

        [Header("Chegaralar")]
        public float minDistance = 15f;
        public float maxDistance = 700f;
        public float minPitch = 12f;
        public float maxPitch = 85f;

        [Header("Sezgirlik")]
        public float orbitSezgirlik = 0.25f;     // gradus / piksel
        public float panSezgirlik = 0.0016f;     // masofaga nisbatan
        public float zoomQadam = 0.12f;          // bir tiqillashda 12%
        public float klaviaturaPan = 0.6f;       // masofaga nisbatan, soniyada
        public float klaviaturaBurish = 70f;     // gradus / soniya
        public float silliqlik = 0.25f;          // SmoothDamp vaqti
        public float clickChegarasiPx = 6f;      // shundan kam siljisa — bosish hisoblanadi

        [Header("Video devor rejimi")]
        public bool avtoAylanish = false;
        public float avtoTezlik = 4f;            // gradus / soniya
        [Tooltip("Shuncha soniya hech kim tegmasa, avtomatik aylanish yoqiladi. 0 — o'chiq.")]
        public float bekorSoniyadanKeyin = 90f;

        // Binoga tegilganda (sudramasdan bosilganda) chaqiriladi: ekran koordinatasi.
        public event Action<Vector2> Bosildi;

        Vector3 tPivot, vPivot;
        float tYaw, tPitch, tDistance, vYaw, vPitch, vDist;
        Vector3 homePivot; float homeYaw, homePitch, homeDistance;
        Bounds? chegara;

        Vector2 bosishBoshi, oldingiMouse;
        int sudrashTugmasi = -1;
        bool sudraldi;
        float oxirgiHarakat;

        void Awake()
        {
            tPivot = pivot; tYaw = yaw; tPitch = pitch; tDistance = distance;
            SaveHome();
            oxirgiHarakat = Time.unscaledTime;
            var cam = GetComponent<Camera>();
            cam.nearClipPlane = 0.5f;
            cam.farClipPlane = 5000f;
        }

        void SaveHome()
        {
            homePivot = tPivot; homeYaw = tYaw; homePitch = tPitch; homeDistance = tDistance;
        }

        // Kampus o'lchamiga qarab boshlang'ich ko'rinishni o'rnatadi.
        public void SetHome(Bounds b)
        {
            chegara = b;
            float r = Mathf.Max(b.extents.x, b.extents.z);
            maxDistance = Mathf.Max(maxDistance, r * 5f);
            tPivot = new Vector3(b.center.x, 0f, b.center.z);
            tDistance = Mathf.Clamp(r * 2.4f, minDistance, maxDistance);
            tPitch = 42f;
            tYaw = 35f;
            SaveHome();
        }

        public void ResetView()
        {
            tPivot = homePivot; tYaw = homeYaw; tPitch = homePitch; tDistance = homeDistance;
        }

        // Binoga silliq uchib borish.
        public void FlyTo(Bounds b)
        {
            tPivot = new Vector3(b.center.x, b.min.y + b.size.y * 0.35f, b.center.z);
            float r = b.extents.magnitude;
            tDistance = Mathf.Clamp(r * 3.0f, minDistance, maxDistance);
            tPitch = Mathf.Clamp(Mathf.Max(tPitch, 30f), minPitch, maxPitch);
            Tegildi();
        }

        void Tegildi()
        {
            oxirgiHarakat = Time.unscaledTime;
        }

        void Update()
        {
            float dt = Time.unscaledDeltaTime;
            Vector2 m = InputBridge.MousePosition;
            bool uiUstida = InputBridge.PointerOverUI();

            // --- Sichqoncha bosildi ---
            for (int b = 0; b < 3; b++)
            {
                if (InputBridge.MouseDown(b) && sudrashTugmasi < 0 && !uiUstida)
                {
                    sudrashTugmasi = b;
                    bosishBoshi = m;
                    oldingiMouse = m;
                    sudraldi = false;
                }
            }

            // --- Sudrash ---
            if (sudrashTugmasi >= 0 && InputBridge.MouseHeld(sudrashTugmasi))
            {
                Vector2 d = m - oldingiMouse;
                oldingiMouse = m;
                if (!sudraldi && (m - bosishBoshi).magnitude > clickChegarasiPx) sudraldi = true;

                if (sudraldi && d.sqrMagnitude > 0f)
                {
                    bool pan = sudrashTugmasi != 0 || InputBridge.Held(Tugma.Shift);
                    if (pan)
                    {
                        Quaternion yr = Quaternion.Euler(0f, tYaw, 0f);
                        Vector3 o = yr * Vector3.right;
                        Vector3 f = yr * Vector3.forward;
                        tPivot -= (o * d.x + f * d.y) * tDistance * panSezgirlik;
                    }
                    else
                    {
                        tYaw += d.x * orbitSezgirlik;
                        tPitch -= d.y * orbitSezgirlik;
                    }
                    avtoAylanish = false;
                    Tegildi();
                }
            }

            // --- Qo'yib yuborildi ---
            if (sudrashTugmasi >= 0 && InputBridge.MouseUp(sudrashTugmasi))
            {
                if (sudrashTugmasi == 0 && !sudraldi && Bosildi != null) Bosildi(m);
                sudrashTugmasi = -1;
            }

            // --- Zoom ---
            float s = InputBridge.Scroll;
            if (Mathf.Abs(s) > 0.01f && !uiUstida)
            {
                tDistance *= Mathf.Pow(1f - zoomQadam, s);
                Tegildi();
            }

            // --- Klaviatura ---
            Vector2 k = Vector2.zero;
            if (InputBridge.Held(Tugma.W) || InputBridge.Held(Tugma.Up)) k.y += 1f;
            if (InputBridge.Held(Tugma.S) || InputBridge.Held(Tugma.Down)) k.y -= 1f;
            if (InputBridge.Held(Tugma.D) || InputBridge.Held(Tugma.Right)) k.x += 1f;
            if (InputBridge.Held(Tugma.A) || InputBridge.Held(Tugma.Left)) k.x -= 1f;
            if (k.sqrMagnitude > 0f)
            {
                Quaternion yr = Quaternion.Euler(0f, tYaw, 0f);
                tPivot += (yr * new Vector3(k.x, 0f, k.y)) * tDistance * klaviaturaPan * dt;
                Tegildi();
            }
            if (InputBridge.Held(Tugma.Q)) { tYaw += klaviaturaBurish * dt; Tegildi(); }
            if (InputBridge.Held(Tugma.E)) { tYaw -= klaviaturaBurish * dt; Tegildi(); }
            if (InputBridge.Pressed(Tugma.R)) { ResetView(); Tegildi(); }
            if (InputBridge.Pressed(Tugma.Space)) { avtoAylanish = !avtoAylanish; oxirgiHarakat = Time.unscaledTime; }

            // --- Video devor: avtomatik aylanish ---
            if (!avtoAylanish && bekorSoniyadanKeyin > 0f && Time.unscaledTime - oxirgiHarakat > bekorSoniyadanKeyin)
                avtoAylanish = true;
            if (avtoAylanish) tYaw += avtoTezlik * dt;

            // --- Chegaralash ---
            tPitch = Mathf.Clamp(tPitch, minPitch, maxPitch);
            tDistance = Mathf.Clamp(tDistance, minDistance, maxDistance);
            if (chegara.HasValue)
            {
                Bounds c = chegara.Value;
                float pad = Mathf.Max(c.extents.x, c.extents.z) * 0.5f;
                tPivot.x = Mathf.Clamp(tPivot.x, c.min.x - pad, c.max.x + pad);
                tPivot.z = Mathf.Clamp(tPivot.z, c.min.z - pad, c.max.z + pad);
                tPivot.y = Mathf.Clamp(tPivot.y, 0f, c.max.y);
            }

            // --- Silliq harakat ---
            pivot = Vector3.SmoothDamp(pivot, tPivot, ref vPivot, silliqlik, Mathf.Infinity, dt);
            yaw = Mathf.SmoothDampAngle(yaw, tYaw, ref vYaw, silliqlik, Mathf.Infinity, dt);
            pitch = Mathf.SmoothDamp(pitch, tPitch, ref vPitch, silliqlik, Mathf.Infinity, dt);
            distance = Mathf.SmoothDamp(distance, tDistance, ref vDist, silliqlik, Mathf.Infinity, dt);

            Quaternion rot = Quaternion.Euler(pitch, yaw, 0f);
            transform.SetPositionAndRotation(pivot - rot * Vector3.forward * distance, rot);
        }
    }
}
