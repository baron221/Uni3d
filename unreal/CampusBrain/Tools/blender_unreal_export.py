"""Blender -> Unreal export for the NPUU main building (univ-app.blend).

Run on the computer where univ-app.blend is (Blender 4.x):

    blender univ-app.blend --background --python blender_unreal_export.py -- --out ./unreal_export

It writes three files into --out:
    bino.glb           the visible model (import into the Unreal level)
    xonalar.json       room list: number, name, floor, bounds (Blender metres)
    model_report.txt   short report on collections and object names (small, safe to share)

Options (after the "--"):
    --out DIR              output folder (default ./unreal_export)
    --no-glb               write only xonalar.json and model_report.txt
    --room-regex REGEX     how a room number is found in an object name
                           (default: a 4-digit number that starts with 1-5, e.g. 1073, 2154)
    --room-collection NAME use only objects inside this collection (and its children) as rooms
    --floor-height M       floor-to-floor height in metres (default 4.3)

The script only reads the scene and writes new files. It never saves the .blend.
"""
import argparse
import json
import os
import re
import sys
from collections import Counter, defaultdict

try:
    import bpy  # noqa: F401
    from mathutils import Vector
except ImportError:  # allows testing outside Blender
    bpy = None
    Vector = None

ROOM_PROPS = ("room", "room_id", "room_no", "xona", "raqam", "number")
NAME_PROPS = ("name_uz", "nomi", "room_name", "title", "label", "name")
FLOOR_PROPS = ("floor", "level", "qavat", "storey")
AREA_PROPS = ("area", "area_m2", "maydon")
ROOM_COLLECTION_HINTS = ("room", "xona", "volume", "space", "zone")


def parse_args(argv):
    if "--" in argv:
        argv = argv[argv.index("--") + 1:]
    else:
        argv = []
    p = argparse.ArgumentParser(prog="blender_unreal_export.py")
    p.add_argument("--out", default="./unreal_export")
    p.add_argument("--no-glb", action="store_true")
    p.add_argument("--room-regex", default=r"(?<!\d)([1-5]\d{3})(?!\d)")
    p.add_argument("--room-collection", default="")
    p.add_argument("--floor-height", type=float, default=4.3)
    return p.parse_args(argv)


def custom_prop(obj, keys):
    for k in keys:
        try:
            if k in obj.keys():
                v = obj[k]
                if isinstance(v, (str, int, float)):
                    return v
        except Exception:
            pass
    return None


def world_bounds(obj):
    """Axis-aligned bounds in world space (metres)."""
    corners = [obj.matrix_world @ Vector(c) for c in obj.bound_box]
    xs = [c.x for c in corners]
    ys = [c.y for c in corners]
    zs = [c.z for c in corners]
    return [min(xs), min(ys), min(zs)], [max(xs), max(ys), max(zs)]


def merge(a, b):
    if a is None:
        return b
    return ([min(a[0][i], b[0][i]) for i in range(3)], [max(a[1][i], b[1][i]) for i in range(3)])


def collection_paths(scene):
    """object name -> list of collection names it belongs to (with parents)."""
    paths = defaultdict(set)

    def walk(coll, parents):
        chain = parents + [coll.name]
        for o in coll.objects:
            paths[o.name].update(chain)
        for c in coll.children:
            walk(c, chain)

    walk(scene.collection, [])
    return paths


def collect_rooms(objects, coll_of, args, report):
    rx = re.compile(args.room_regex)
    hinted = set()
    if args.room_collection:
        hinted = {o.name for o in objects if args.room_collection in coll_of.get(o.name, ())}
        report.append(f"Rooms limited to collection '{args.room_collection}': {len(hinted)} objects")
    else:
        names = {c for s in coll_of.values() for c in s}
        room_colls = [c for c in names if any(h in c.lower() for h in ROOM_COLLECTION_HINTS)]
        if room_colls:
            hinted = {o.name for o in objects if coll_of.get(o.name, set()) & set(room_colls)}
            report.append("Room collections found by name: " + ", ".join(sorted(room_colls)))
        else:
            report.append("No collection named like room/xona/volume: rooms taken from all object names (check below)")

    rooms = {}
    for o in objects:
        if hinted and o.name not in hinted:
            continue
        num = custom_prop(o, ROOM_PROPS)
        if num is None:
            m = rx.search(o.name)
            if not m:
                continue
            num = m.group(1)
        num = str(num).strip()
        if not num:
            continue
        if o.type not in ("MESH", "EMPTY", "CURVE"):
            continue
        b = world_bounds(o) if o.type != "EMPTY" else None
        r = rooms.setdefault(num, {"raqam": num, "nomi": "", "qavat": 0, "bounds": None, "maydon": None, "obyektlar": []})
        r["obyektlar"].append(o.name)
        if b:
            r["bounds"] = merge(r["bounds"], b)
        nm = custom_prop(o, NAME_PROPS)
        if nm and isinstance(nm, str) and nm != o.name and not r["nomi"]:
            r["nomi"] = nm
        fl = custom_prop(o, FLOOR_PROPS)
        if fl is not None and not r["qavat"]:
            try:
                r["qavat"] = int(fl)
            except (TypeError, ValueError):
                pass
        ar = custom_prop(o, AREA_PROPS)
        if ar is not None and r["maydon"] is None:
            try:
                r["maydon"] = float(ar)
            except (TypeError, ValueError):
                pass
    return rooms


def room_list(rooms, floor_height, base_z):
    out = []
    for num in sorted(rooms, key=lambda s: (len(s), s)):
        r = rooms[num]
        if r["bounds"] is None:
            continue
        mn, mx = r["bounds"]
        qavat = r["qavat"]
        if not qavat:
            qavat = int(num[0]) if num[:1].isdigit() and num[0] != "0" else int((mn[2] - base_z) // floor_height) + 1
        maydon = r["maydon"]
        taxminiy = maydon is None
        if taxminiy:
            maydon = round((mx[0] - mn[0]) * (mx[1] - mn[1]), 1)
        out.append({
            "raqam": num,
            "nomi": r["nomi"],
            "qavat": qavat,
            "min": [round(v, 3) for v in mn],
            "max": [round(v, 3) for v in mx],
            "maydon": round(maydon, 1),
            "maydon_taxminiy": taxminiy,
        })
    return out


def main():
    args = parse_args(sys.argv)
    if bpy is None:
        print("Run this inside Blender.")
        return 1
    os.makedirs(args.out, exist_ok=True)
    scene = bpy.context.scene
    objects = list(scene.objects)
    coll_of = collection_paths(scene)
    report = [
        f"Blender {bpy.app.version_string}",
        f"File: {bpy.data.filepath}",
        f"Unit system: {scene.unit_settings.system}, scale {scene.unit_settings.scale_length}",
        f"Objects: {len(objects)}  " + ", ".join(f"{t} {n}" for t, n in Counter(o.type for o in objects).most_common()),
        "",
    ]

    visible = [o for o in objects if o.type == "MESH" and o.visible_get()]
    scene_b = None
    for o in visible:
        scene_b = merge(scene_b, world_bounds(o))
    base_z = scene_b[0][2] if scene_b else 0.0

    rooms = collect_rooms(objects, coll_of, args, report)
    rlist = room_list(rooms, args.floor_height, base_z)

    data = {
        "manba": os.path.basename(bpy.data.filepath) or "univ-app.blend",
        "birlik": "metr (Blender koordinatasi)",
        "qavat_balandligi": args.floor_height,
        "sahna_min": [round(v, 3) for v in scene_b[0]] if scene_b else None,
        "sahna_max": [round(v, 3) for v in scene_b[1]] if scene_b else None,
        "xonalar": rlist,
    }
    with open(os.path.join(args.out, "xonalar.json"), "w", encoding="utf-8") as f:
        json.dump(data, f, ensure_ascii=False, indent=1)

    # Report: collections with counts and sample names, so the room rule can be adjusted.
    report.append("")
    report.append(f"Visible mesh objects: {len(visible)}")
    if scene_b:
        report.append(f"Scene bounds (m): min {data['sahna_min']}  max {data['sahna_max']}")
    report.append(f"Rooms found: {len(rlist)}  (floors: {dict(Counter(r['qavat'] for r in rlist))})")
    multi = [r for r in rooms.values() if len(r["obyektlar"]) > 1]
    report.append(f"Room numbers built from several objects: {len(multi)}")
    for r in multi[:15]:
        report.append(f"   {r['raqam']}: {', '.join(r['obyektlar'][:6])}")
    report.append("")
    report.append("Collections (object count, first names):")
    per_coll = defaultdict(list)

    def walk(coll, depth):
        names = [o.name for o in coll.objects]
        per_coll[coll.name] = names
        report.append(f"{'  ' * depth}- {coll.name}: {len(names)}  " + ", ".join(names[:12]))
        for c in coll.children:
            walk(c, depth + 1)

    walk(scene.collection, 0)
    keys = Counter(k for o in objects for k in o.keys() if not k.startswith("_"))
    report.append("")
    report.append("Custom property keys: " + (", ".join(f"{k} ({n})" for k, n in keys.most_common(30)) or "none"))
    with open(os.path.join(args.out, "model_report.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(report) + "\n")

    if not args.no_glb:
        bpy.ops.export_scene.gltf(
            filepath=os.path.join(args.out, "bino.glb"),
            export_format="GLB",
            use_visible=True,
            export_apply=True,
            export_extras=True,
            export_cameras=False,
            export_lights=False,
        )
    print(f"Done: {len(rlist)} rooms -> {args.out}")
    return 0


if __name__ == "__main__":
    main()
