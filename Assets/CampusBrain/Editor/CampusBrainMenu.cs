// Unity menyusiga "Campus Brain" bo'limini qo'shadi:
//  - Sahnani yaratish: yangi sahna, CampusBrain obyekti va barcha komponentlar, Build Settings'ga qo'shish.
//  - WebGL sozlamalari: oddiy hosting va lokal sinov uchun qulay sozlamalar.
// Bu fayl faqat muharrirda ishlaydi va o'yin build'iga kirmaydi (Editor papkasida turgani uchun).
using System.Collections.Generic;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;

namespace CampusBrain.EditorTools
{
    public static class CampusBrainMenu
    {
        const string SahnaYoli = "Assets/CampusBrain/Scenes/Kampus3D.unity";

        [MenuItem("Campus Brain/Sahnani yaratish")]
        public static void SahnaYarat()
        {
            if (!EditorSceneManager.SaveCurrentModifiedScenesIfUserWantsTo()) return;

            var scene = EditorSceneManager.NewScene(NewSceneSetup.DefaultGameObjects, NewSceneMode.Single);

            var go = new GameObject("CampusBrain");
            go.AddComponent<CampusDataLoader>();
            go.AddComponent<CampusGenerator>();
            go.AddComponent<PeopleFlow>();
            go.AddComponent<CampusUI>();
            go.AddComponent<BuildingSelector>();
            go.AddComponent<CampusBootstrap>();

            var cam = Camera.main;
            if (cam != null && cam.GetComponent<OrbitCameraController>() == null)
                cam.gameObject.AddComponent<OrbitCameraController>();

            if (!AssetDatabase.IsValidFolder("Assets/CampusBrain/Scenes"))
                AssetDatabase.CreateFolder("Assets/CampusBrain", "Scenes");
            EditorSceneManager.SaveScene(scene, SahnaYoli);

            var royxat = new List<EditorBuildSettingsScene>(EditorBuildSettings.scenes);
            bool bor = false;
            foreach (var s in royxat) if (s.path == SahnaYoli) { bor = true; s.enabled = true; }
            if (!bor) royxat.Insert(0, new EditorBuildSettingsScene(SahnaYoli, true));
            EditorBuildSettings.scenes = royxat.ToArray();

            Selection.activeGameObject = go;
            Debug.Log("[CampusBrain] Sahna tayyor: " + SahnaYoli + ". Play tugmasini bosing.");
        }

        [MenuItem("Campus Brain/WebGL sozlamalari")]
        public static void WebGLSozla()
        {
            // Siqishni Gzip qilamiz va "fallback"ni yoqamiz: server maxsus sozlanmagan bo'lsa ham ochiladi.
            PlayerSettings.WebGL.compressionFormat = WebGLCompressionFormat.Gzip;
            PlayerSettings.WebGL.decompressionFallback = true;
            PlayerSettings.runInBackground = true;
            Debug.Log("[CampusBrain] WebGL sozlamalari o'rnatildi: Gzip + Decompression Fallback, Run In Background.");
        }
    }
}
