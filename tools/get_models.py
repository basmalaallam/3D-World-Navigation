# Helper script (not part of the C++ program).
# Downloads free CC0 models from Poly Haven (glTF, 1k textures) and converts each one
# into a simple OBJ + MTL file with a diffuse map and a specular map, so the C++
# program only needs a small OBJ loader.
#
# Usage:  python tools/get_models.py        (run from the project folder, needs Pillow)

import json, os, struct, sys, urllib.request
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(ROOT, "tools", "download_cache")
OUT = os.path.join(ROOT, "assets", "models")

# Poly Haven model ids used by the two scenes
POLYHAVEN = [
    # Scene 1: Main Hall
    "marble_bust_01", "horse_statue_01", "gothic_statue", "vintage_grandfather_clock_01",
    "antique_ceramic_vase_01", "Chandelier_01", "Rockingchair_01", "fancy_picture_frame_01",
    "painted_wooden_bench", "lion_head",
    # Scene 2: Underground Archive
    "wooden_bookshelf_worn", "GothicCabinet_01", "vintage_microscope", "vintage_suitcase",
    "wooden_crate_01", "vintage_oil_lamp", "metal_office_desk", "hanging_industrial_lamp",
    "wine_barrel_01", "steel_frame_shelves_01",
]

# The player model (CC-BY 4.0, Cesium) from the Khronos glTF sample models
CESIUM_BASE = "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/CesiumMan/glTF/"


def download(url, path):
    if os.path.exists(path) and os.path.getsize(path) > 0:
        return
    os.makedirs(os.path.dirname(path), exist_ok=True)
    print("  downloading", url)
    req = urllib.request.Request(url, headers={"User-Agent": "dmet502-student-project"})
    with urllib.request.urlopen(req, timeout=120) as r, open(path, "wb") as f:
        f.write(r.read())


def fetch_polyhaven(asset_id):
    folder = os.path.join(CACHE, asset_id)
    req = urllib.request.Request("https://api.polyhaven.com/files/" + asset_id,
                                 headers={"User-Agent": "dmet502-student-project"})
    info = json.load(urllib.request.urlopen(req, timeout=60))
    g = info["gltf"]["1k"]["gltf"]
    gltf_path = os.path.join(folder, asset_id + ".gltf")
    download(g["url"], gltf_path)
    for rel, item in g["include"].items():
        if "_nor_" in rel:      # normal maps are not used
            continue
        download(item["url"], os.path.join(folder, rel))
    return gltf_path


def fetch_cesium():
    folder = os.path.join(CACHE, "CesiumMan")
    for name in ["CesiumMan.gltf", "CesiumMan_data.bin", "CesiumMan_img0.jpg"]:
        try:
            download(CESIUM_BASE + name, os.path.join(folder, name))
        except Exception as e:
            print("  (skip", name, e, ")")
    return os.path.join(folder, "CesiumMan.gltf")


# ---------------- small glTF reader ----------------

def mat_mul(a, b):  # 4x4 column-major lists
    r = [0.0] * 16
    for c in range(4):
        for rr in range(4):
            r[c * 4 + rr] = sum(a[k * 4 + rr] * b[c * 4 + k] for k in range(4))
    return r


def trs_matrix(node):
    if "matrix" in node:
        return list(node["matrix"])
    t = node.get("translation", [0, 0, 0])
    q = node.get("rotation", [0, 0, 0, 1])
    s = node.get("scale", [1, 1, 1])
    x, y, z, w = q
    rot = [1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 0,
           2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 0,
           2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y), 0,
           0, 0, 0, 1]
    m = [rot[0] * s[0], rot[1] * s[0], rot[2] * s[0], 0,
         rot[4] * s[1], rot[5] * s[1], rot[6] * s[1], 0,
         rot[8] * s[2], rot[9] * s[2], rot[10] * s[2], 0,
         t[0], t[1], t[2], 1]
    return m


def read_accessor(gltf, buffers, index):
    acc = gltf["accessors"][index]
    view = gltf["bufferViews"][acc["bufferView"]]
    data = buffers[view["buffer"]]
    comps = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[acc["type"]]
    fmt, size = {5126: ("f", 4), 5125: ("I", 4), 5123: ("H", 2), 5121: ("B", 1)}[acc["componentType"]]
    stride = view.get("byteStride", comps * size)
    start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
    out = []
    for i in range(acc["count"]):
        vals = struct.unpack_from("<" + fmt * comps, data, start + i * stride)
        if acc.get("normalized") and fmt != "f":
            vals = tuple(v / (255.0 if fmt == "B" else 65535.0) for v in vals)
        out.append(vals)
    return out


def convert(gltf_path, name):
    folder = os.path.dirname(gltf_path)
    gltf = json.load(open(gltf_path, encoding="utf-8"))
    buffers = [open(os.path.join(folder, b["uri"]), "rb").read() for b in gltf["buffers"]]

    # collect triangles grouped by material
    groups = {}  # material index -> list of (pos, nor, uv) triangles

    def visit(node_index, parent):
        node = gltf["nodes"][node_index]
        world = mat_mul(parent, trs_matrix(node))
        if "mesh" in node:
            for prim in gltf["meshes"][node["mesh"]]["primitives"]:
                if prim.get("mode", 4) != 4:
                    continue
                pos = read_accessor(gltf, buffers, prim["attributes"]["POSITION"])
                nor = read_accessor(gltf, buffers, prim["attributes"]["NORMAL"])
                uv = read_accessor(gltf, buffers, prim["attributes"]["TEXCOORD_0"])
                idx = [i[0] for i in read_accessor(gltf, buffers, prim["indices"])] if "indices" in prim else list(range(len(pos)))
                wp = []
                wn = []
                for p in pos:
                    wp.append(tuple(world[r] * p[0] + world[4 + r] * p[1] + world[8 + r] * p[2] + world[12 + r] for r in range(3)))
                for n in nor:  # fine for rotation + uniform scale
                    v = [world[r] * n[0] + world[4 + r] * n[1] + world[8 + r] * n[2] for r in range(3)]
                    l = (v[0] ** 2 + v[1] ** 2 + v[2] ** 2) ** 0.5 or 1.0
                    wn.append((v[0] / l, v[1] / l, v[2] / l))
                g = groups.setdefault(prim.get("material", -1), {"p": [], "n": [], "t": [], "f": []})
                base = len(g["p"])
                g["p"] += wp
                g["n"] += wn
                g["t"] += [(t[0], 1.0 - t[1]) for t in uv]
                for k in range(0, len(idx) - 2, 3):
                    g["f"].append((base + idx[k], base + idx[k + 1], base + idx[k + 2]))
        for c in node.get("children", []):
            visit(c, world)

    identity = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]
    scene = gltf["scenes"][gltf.get("scene", 0)]
    for n in scene["nodes"]:
        visit(n, identity)

    # bounding box: put the model on the floor (min y = 0) and centre it in x/z
    allp = [p for g in groups.values() for p in g["p"]]
    mn = [min(p[i] for p in allp) for i in range(3)]
    mx = [max(p[i] for p in allp) for i in range(3)]
    off = [-(mn[0] + mx[0]) / 2, -mn[1], -(mn[2] + mx[2]) / 2]

    out_dir = os.path.join(OUT, name)
    os.makedirs(out_dir, exist_ok=True)
    mtl_lines = []
    obj_lines = ["# %s - converted from glTF by tools/get_models.py" % name, "mtllib %s.mtl" % name]
    vbase = 1
    for mi, g in groups.items():
        mat = gltf["materials"][mi] if mi >= 0 else {}
        mname = "mat%d" % (mi if mi >= 0 else 0)
        pbr = mat.get("pbrMetallicRoughness", {})
        diff_file = name + "_%s_diff.jpg" % mname
        spec_file = name + "_%s_spec.jpg" % mname
        # diffuse map
        if "baseColorTexture" in pbr:
            img_uri = gltf["images"][gltf["textures"][pbr["baseColorTexture"]["index"]]["source"]]["uri"]
            img = Image.open(os.path.join(folder, img_uri)).convert("RGB")
        else:
            print("  WARNING: material without texture in", name)
            c = pbr.get("baseColorFactor", [0.7, 0.7, 0.7, 1])
            img = Image.new("RGB", (4, 4), tuple(int(255 * v) for v in c[:3]))
        img.thumbnail((1024, 1024))
        img.save(os.path.join(out_dir, diff_file), quality=90)
        # specular map = inverted roughness (shiny where the surface is smooth)
        if "metallicRoughnessTexture" in pbr:
            uri = gltf["images"][gltf["textures"][pbr["metallicRoughnessTexture"]["index"]]["source"]]["uri"]
            rimg = Image.open(os.path.join(folder, uri))
            if "rough" in uri.lower():
                rough = rimg.convert("L")
            else:  # packed AO/Roughness/Metal map: roughness is the green channel
                rough = rimg.convert("RGB").split()[1]
            spec = rough.point(lambda v: int((255 - v) * 0.8))
        else:
            spec = Image.new("L", (4, 4), 60)
        spec.thumbnail((512, 512))
        spec.convert("RGB").save(os.path.join(out_dir, spec_file), quality=90)
        mtl_lines += ["newmtl " + mname, "map_Kd " + diff_file, "map_Ks " + spec_file, ""]

        obj_lines.append("usemtl " + mname)
        for p in g["p"]:
            obj_lines.append("v %.5f %.5f %.5f" % (p[0] + off[0], p[1] + off[1], p[2] + off[2]))
        for t in g["t"]:
            obj_lines.append("vt %.5f %.5f" % t)
        for n in g["n"]:
            obj_lines.append("vn %.4f %.4f %.4f" % n)
        for f in g["f"]:
            a, b, c = (i + vbase for i in f)
            obj_lines.append("f %d/%d/%d %d/%d/%d %d/%d/%d" % (a, a, a, b, b, b, c, c, c))
        vbase += len(g["p"])
    open(os.path.join(out_dir, name + ".obj"), "w").write("\n".join(obj_lines) + "\n")
    open(os.path.join(out_dir, name + ".mtl"), "w").write("\n".join(mtl_lines))
    tris = sum(len(g["f"]) for g in groups.values())
    print("  %-28s size %.2f x %.2f x %.2f m, %d triangles, %d materials" %
          (name, mx[0] - mn[0], mx[1] - mn[1], mx[2] - mn[2], tris, len(groups)))


# Floor / wall / ceiling textures (CC0, Poly Haven)
SURFACES = ["herringbone_parquet", "decrepit_wallpaper", "ceiling_interior",
            "damaged_concrete_floor", "old_stone_wall", "concrete_wall_008"]


def fetch_surface(tex_id):
    req = urllib.request.Request("https://api.polyhaven.com/files/" + tex_id,
                                 headers={"User-Agent": "dmet502-student-project"})
    info = json.load(urllib.request.urlopen(req, timeout=60))
    out_dir = os.path.join(ROOT, "assets", "textures")
    diff = os.path.join(CACHE, "tex", tex_id + "_diff.jpg")
    rough = os.path.join(CACHE, "tex", tex_id + "_rough.jpg")
    download(info["Diffuse"]["1k"]["jpg"]["url"], diff)
    download(info["Rough"]["1k"]["jpg"]["url"], rough)
    Image.open(diff).convert("RGB").save(os.path.join(out_dir, tex_id + "_diff.jpg"), quality=90)
    spec = Image.open(rough).convert("L").point(lambda v: int((255 - v) * 0.8))
    spec.thumbnail((512, 512))
    spec.convert("RGB").save(os.path.join(out_dir, tex_id + "_spec.jpg"), quality=90)
    print("  texture", tex_id)


if __name__ == "__main__":
    only = sys.argv[1:]
    if only == ["textures"]:
        for t in SURFACES:
            fetch_surface(t)
        sys.exit(0)
    for aid in POLYHAVEN:
        if only and aid not in only:
            continue
        print(aid)
        convert(fetch_polyhaven(aid), aid.lower())
    if not only or "player" in only:
        print("CesiumMan (player)")
        convert(fetch_cesium(), "player")
