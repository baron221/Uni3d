// Klaviatura va sichqonchani o'qish.
// Unity 6 yangi loyihalarida ko'pincha faqat yangi Input System yoqilgan bo'ladi,
// 2022 LTS'da esa eski Input Manager. Bu klass ikkalasida ham ishlaydi.
using UnityEngine;

namespace CampusBrain
{
    public enum Tugma
    {
        W, A, S, D, Up, Down, Left, Right, Q, E, F, R, Space, Escape, Shift, Alpha1, Alpha2, Alpha3
    }

    public static class InputBridge
    {
#if ENABLE_LEGACY_INPUT_MANAGER
        public static Vector2 MousePosition { get { return Input.mousePosition; } }
        public static bool MouseDown(int b) { return Input.GetMouseButtonDown(b); }
        public static bool MouseHeld(int b) { return Input.GetMouseButton(b); }
        public static bool MouseUp(int b) { return Input.GetMouseButtonUp(b); }
        public static float Scroll { get { return Input.mouseScrollDelta.y; } }
        public static bool Held(Tugma t) { return Input.GetKey(Map(t)); }
        public static bool Pressed(Tugma t) { return Input.GetKeyDown(Map(t)); }

        static KeyCode Map(Tugma t)
        {
            switch (t)
            {
                case Tugma.W: return KeyCode.W;
                case Tugma.A: return KeyCode.A;
                case Tugma.S: return KeyCode.S;
                case Tugma.D: return KeyCode.D;
                case Tugma.Up: return KeyCode.UpArrow;
                case Tugma.Down: return KeyCode.DownArrow;
                case Tugma.Left: return KeyCode.LeftArrow;
                case Tugma.Right: return KeyCode.RightArrow;
                case Tugma.Q: return KeyCode.Q;
                case Tugma.E: return KeyCode.E;
                case Tugma.F: return KeyCode.F;
                case Tugma.R: return KeyCode.R;
                case Tugma.Space: return KeyCode.Space;
                case Tugma.Escape: return KeyCode.Escape;
                case Tugma.Shift: return KeyCode.LeftShift;
                case Tugma.Alpha1: return KeyCode.Alpha1;
                case Tugma.Alpha2: return KeyCode.Alpha2;
                case Tugma.Alpha3: return KeyCode.Alpha3;
            }
            return KeyCode.None;
        }
#elif ENABLE_INPUT_SYSTEM
        static UnityEngine.InputSystem.Mouse M { get { return UnityEngine.InputSystem.Mouse.current; } }
        static UnityEngine.InputSystem.Keyboard K { get { return UnityEngine.InputSystem.Keyboard.current; } }

        public static Vector2 MousePosition { get { return M != null ? M.position.ReadValue() : Vector2.zero; } }
        public static bool MouseDown(int b) { var c = Btn(b); return c != null && c.wasPressedThisFrame; }
        public static bool MouseHeld(int b) { var c = Btn(b); return c != null && c.isPressed; }
        public static bool MouseUp(int b) { var c = Btn(b); return c != null && c.wasReleasedThisFrame; }
        // Yangi tizimda bir "tiqillash" taxminan 120 ga teng, eski tizimdagi 1 ga keltiramiz.
        public static float Scroll { get { return M != null ? M.scroll.ReadValue().y / 120f : 0f; } }
        public static bool Held(Tugma t) { var k = Key(t); return k != null && k.isPressed; }
        public static bool Pressed(Tugma t) { var k = Key(t); return k != null && k.wasPressedThisFrame; }

        static UnityEngine.InputSystem.Controls.ButtonControl Btn(int b)
        {
            if (M == null) return null;
            return b == 0 ? M.leftButton : b == 1 ? M.rightButton : M.middleButton;
        }

        static UnityEngine.InputSystem.Controls.KeyControl Key(Tugma t)
        {
            var k = K;
            if (k == null) return null;
            switch (t)
            {
                case Tugma.W: return k.wKey;
                case Tugma.A: return k.aKey;
                case Tugma.S: return k.sKey;
                case Tugma.D: return k.dKey;
                case Tugma.Up: return k.upArrowKey;
                case Tugma.Down: return k.downArrowKey;
                case Tugma.Left: return k.leftArrowKey;
                case Tugma.Right: return k.rightArrowKey;
                case Tugma.Q: return k.qKey;
                case Tugma.E: return k.eKey;
                case Tugma.F: return k.fKey;
                case Tugma.R: return k.rKey;
                case Tugma.Space: return k.spaceKey;
                case Tugma.Escape: return k.escapeKey;
                case Tugma.Shift: return k.leftShiftKey;
                case Tugma.Alpha1: return k.digit1Key;
                case Tugma.Alpha2: return k.digit2Key;
                case Tugma.Alpha3: return k.digit3Key;
            }
            return null;
        }
#else
        public static Vector2 MousePosition { get { return Vector2.zero; } }
        public static bool MouseDown(int b) { return false; }
        public static bool MouseHeld(int b) { return false; }
        public static bool MouseUp(int b) { return false; }
        public static float Scroll { get { return 0f; } }
        public static bool Held(Tugma t) { return false; }
        public static bool Pressed(Tugma t) { return false; }
#endif

        // Sichqoncha UI (panel, tugma) ustidami?
        public static bool PointerOverUI()
        {
            var es = UnityEngine.EventSystems.EventSystem.current;
            return es != null && es.IsPointerOverGameObject();
        }
    }
}
