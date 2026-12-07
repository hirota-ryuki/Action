"""LastStand（3エリアの一本道と、奥の砦の中庭）のテスト用モデルを作る。

blender -b --factory-startup -P prepare_last_stand.py -- <Meshy の FBX と zip があるフォルダ>

入力（Meshy から落としたまま）:
    <MESHY_DIR>/<Meshy の名前>.fbx
    <MESHY_DIR>/<Meshy の名前>-PBR-2K.zip  （_BaseColor.jpg・_Normal.png・_Roughness.png・_Metallic.png）
出力（Game/Assets/modelData/stage/laststand/）:
    <部品>/<部品>_r0.fbx・_r90.fbx・_r180.fbx・_r270.fbx  Y 軸まわりに前もって回した4つ（ゲームでは位置だけ決めて置く）
    <部品>/<部品>_albedo.png・_spec.png・_normal.png       4つで同じテクスチャを使う
    <部品>/<部品>_r0_col.fbx など                         当たり判定の箱（描かない。門だけは通り道を空ける）
    ground/LastStandGround.fbx       道路・歩道・空き地・横断歩道・中庭（見た目）
    ground/LastStandCollision.fbx    地面と、外へ出ないための見えない壁（当たり判定だけ）
部品の置き場所はゲームのコード（LastStandStage.cpp）に書く。ここでは1つずつの形に整えるだけ。
回す向き: ゲームで Y 軸まわりに +90° 回すと、正面（回す前は +Z）が +X を向く。
"""
import bpy, bmesh, os, sys, zipfile, tempfile
import numpy as np
from mathutils import Vector

MESHY_DIR = sys.argv[sys.argv.index("--") + 1]
HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "..", "Game", "Assets", "modelData", "stage", "laststand"))

# 部品の名前 → Meshy で書き出したファイルの名前
PARTS = {
    "res_house_burnt": "Burnt-House",
    "res_house_collapsed": "Collapsed-House",
    "res_garage_burnt": "Burnt-Garage",
    "prop_pole": "Fallen-Utility-Pole",
    "shop_signfallen": "Abandoned-Corner-Shop",
    "shop_building3f": "Damaged-Mixed-Use-Building",
    "shop_window": "Damaged-Boutique",
    "prop_barricade": "Jersey-Barrier",
    "prop_trash": "Street-Garbage-Pile",
    "ind_warehouse": "Abandoned-Warehouse",
    "ind_watertower": "Industrial-Water-Tower",
    "ind_factory": "Ruined-Factory",
    "prop_barrel": "Steel-Oil-Drum",
    "prop_container": "Shipping-Container",
    "prop_fence": "Damaged-Chain-Link-Fence",
    "fortress_wall": "Improvised-Fortress-Wall",
    "fortress_tower": "Square-Guard-Tower",
    "fortress_gate": "Open-Fortress-Gate",
    "car_sedan": "Burnt-Out-Sedan",
    "car_pickup": "Abandoned-Rusty-Pickup",
    "car_van": "Abandoned-Delivery-Van",
    "prop_rubble": "Building-Rubble",
    "prop_sandbags": "Curved-Sandbag-Wall",
}

PART_METALLIC_SCALE = 0.6   # ボス戦の広間と同じ（空の映り込みで光りすぎないように）
PART_SMOOTH_MAX = 0.6

# 地面（ゲームの座標、メートル。X が横、Z が奥＝砦の中庭の方）
ROTATIONS = (0, 90, 180, 270)
STREET_Z_START = -4.0
STREET_Z_END = 128.0        # ここから奥が砦の中庭
COURTYARD_Z_END = 160.0
ROAD_HALF_WIDTH = 4.65
SIDEWALK_OUTER = 6.35
GROUND_OUTER = 40.0
CROSSWALK_ZS = (4.0, 43.0, 86.0, 124.0)   # 横断歩道（エリアの境目）
CROSSWALK_DEPTH = 4.0
BOUNDS_X = 24.0             # 見えない壁の位置（左右）
BOUNDS_HEIGHT = 30.0
COURTYARD_HALF_WIDTH = 24.0


def log(*a):
    print("[laststand]", *a, flush=True)


def to_blender(x, y, z):
    """ゲームの (x, y, z) メートル → Blender の座標（Z が上の FBX を enModelUpAxisZ で読むと元に戻る）。"""
    return Vector((x, -z, y))


# ---------------------------------------------------------------------------
# テクスチャ
# ---------------------------------------------------------------------------
def load_px(path, colorspace):
    im = bpy.data.images.load(path)
    im.colorspace_settings.name = colorspace
    a = np.empty(im.size[0] * im.size[1] * 4, dtype=np.float32)
    im.pixels.foreach_get(a)
    w, h = im.size
    bpy.data.images.remove(im)
    return a.reshape(h, w, 4)


def save_png(arr, path, colorspace):
    h, w = arr.shape[:2]
    im = bpy.data.images.new(os.path.basename(path), w, h, alpha=True)
    im.colorspace_settings.name = colorspace
    im.pixels.foreach_set(arr.astype(np.float32).ravel())
    im.filepath_raw = path
    im.file_format = "PNG"
    im.save()
    bpy.data.images.remove(im)


def make_material(name, albedo, spec, normal):
    """エンジンが読む形のマテリアル。色 → Base Color、スペキュラ → Specular IOR Level、法線 → Normal Map。"""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes["Principled BSDF"]

    def tex(path, colorspace):
        n = nt.nodes.new("ShaderNodeTexImage")
        n.image = bpy.data.images.load(path, check_existing=True)
        n.image.colorspace_settings.name = colorspace
        return n

    nt.links.new(tex(albedo, "sRGB").outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(tex(spec, "Non-Color").outputs["Color"], bsdf.inputs["Specular IOR Level"])
    nm = nt.nodes.new("ShaderNodeNormalMap")
    nt.links.new(tex(normal, "Non-Color").outputs["Color"], nm.inputs["Color"])
    nt.links.new(nm.outputs["Normal"], bsdf.inputs["Normal"])
    return mat


def part_textures(name, meshy, out_dir):
    """zip の4枚から、エンジン用の _albedo・_spec（R=金属度、A=つや）・_normal を作る。"""
    tmp = tempfile.mkdtemp(prefix="laststand_")
    with zipfile.ZipFile(os.path.join(MESHY_DIR, meshy + "-PBR-2K.zip")) as z:
        z.extractall(tmp)
    files = os.listdir(tmp)

    def find(suffix):
        hit = [f for f in files if f.lower().endswith(suffix)]
        if not hit:
            raise RuntimeError(f"{meshy}: {suffix} がない")
        return os.path.join(tmp, hit[0])

    alb = load_px(find("_basecolor.jpg"), "sRGB")
    nrm = load_px(find("_normal.png"), "Non-Color")
    met = load_px(find("_metallic.png"), "Non-Color")
    rough = load_px(find("_roughness.png"), "Non-Color")
    spec = np.zeros_like(rough)
    spec[..., 0] = met[..., 0] * PART_METALLIC_SCALE
    spec[..., 3] = np.minimum(1.0 - rough[..., 0], PART_SMOOTH_MAX)
    alb[..., 3] = 1.0
    nrm[..., 3] = 1.0
    paths = {k: os.path.join(out_dir, f"{name}_{k}.png") for k in ("albedo", "spec", "normal")}
    save_png(alb, paths["albedo"], "sRGB")
    save_png(spec, paths["spec"], "Non-Color")
    save_png(nrm, paths["normal"], "Non-Color")
    return make_material(name, paths["albedo"], paths["spec"], paths["normal"])


# ---------------------------------------------------------------------------
# 書き出し
# ---------------------------------------------------------------------------
def export(objs, path):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(
        filepath=path, use_selection=True, object_types={"MESH"},
        apply_unit_scale=False, apply_scale_options="FBX_SCALE_NONE", global_scale=1.0,
        axis_forward="Y", axis_up="Z", bake_space_transform=False, use_mesh_modifiers=True,
        mesh_smooth_type="OFF", add_leaf_bones=False, bake_anim=False,
        path_mode="STRIP", embed_textures=False)
    log("EXPORTED", path)


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


# ---------------------------------------------------------------------------
# 部品
# ---------------------------------------------------------------------------
GATE_PASSAGE_HALF = 2.6     # 門の通り道の半分の幅（m）
GATE_PASSAGE_HEIGHT = 4.3   # 門の通り道の高さ（m）
MIN_COLLISION_THICKNESS = 0.3


def collision_boxes(name, size):
    """回す前の部品の当たり判定の箱（Blender の座標: 幅 x、奥行き y、高さ z。原点は底の真ん中）。"""
    sx, sy, sz = size.x / 2, max(size.y, MIN_COLLISION_THICKNESS) / 2, size.z
    # add_box はゲームの座標 (x, y=高さ, z=-Blender の y) で受け取る
    if name == "fortress_gate":
        return [
            add_box("ColPillarL", -sx, -GATE_PASSAGE_HALF, 0.0, sz, -sy, sy),
            add_box("ColPillarR", GATE_PASSAGE_HALF, sx, 0.0, sz, -sy, sy),
            add_box("ColLintel", -GATE_PASSAGE_HALF, GATE_PASSAGE_HALF, GATE_PASSAGE_HEIGHT, sz, -sy, sy),
        ]
    return [add_box("ColBox", -sx, sx, 0.0, sz, -sy, sy)]


def prepare_part(name, meshy):
    reset_scene()
    bpy.ops.import_scene.fbx(filepath=os.path.join(MESHY_DIR, meshy + ".fbx"))
    meshes = [o for o in bpy.data.objects if o.type == "MESH"]
    for o in list(bpy.data.objects):
        if o.type != "MESH":
            bpy.data.objects.remove(o)
    bpy.ops.object.select_all(action="DESELECT")
    for o in meshes:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    obj.parent = None
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

    # 原点を底の真ん中にそろえる（置き場所の数値を「地面の上の中心」で書けるように）
    pts = [v.co for v in obj.data.vertices]
    mn = Vector([min(p[i] for p in pts) for i in range(3)])
    mx = Vector([max(p[i] for p in pts) for i in range(3)])
    shift = Vector(((mn.x + mx.x) / 2, (mn.y + mx.y) / 2, mn.z))
    for v in obj.data.vertices:
        v.co -= shift
    size = mx - mn

    out_dir = os.path.join(OUT_DIR, name)
    os.makedirs(out_dir, exist_ok=True)
    mat = part_textures(name, meshy, out_dir)
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    for deg in ROTATIONS:
        o = obj.copy()
        o.data = obj.data.copy()
        bpy.context.scene.collection.objects.link(o)
        o.rotation_euler = (0.0, 0.0, np.radians(deg))   # Blender の Z 回り = ゲームの Y 回り（同じ向き）
        bpy.ops.object.select_all(action="DESELECT")
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.transform_apply(location=False, rotation=True, scale=False)
        o.name = f"{name}_r{deg}"
        o.data.name = o.name
        export([o], os.path.join(out_dir, f"{name}_r{deg}.fbx"))
        bpy.data.objects.remove(o)

        # 当たり判定: すき間のない箱（Meshy の形は窓や壊れた所に穴があり、すり抜けるため）
        col = collision_boxes(name, size)
        bpy.ops.object.select_all(action="DESELECT")
        for c in col:
            c.select_set(True)
        bpy.context.view_layer.objects.active = col[0]
        if len(col) > 1:
            bpy.ops.object.join()
        c = bpy.context.view_layer.objects.active
        c.rotation_euler = (0.0, 0.0, np.radians(deg))
        bpy.ops.object.transform_apply(location=False, rotation=True, scale=False)
        c.name = f"{name}_r{deg}_col"
        export([c], os.path.join(out_dir, f"{name}_r{deg}_col.fbx"))
        bpy.data.objects.remove(c)
    log("PART", name, "size(m) x=%.2f y=%.2f z=%.2f" % tuple(size), "tris", sum(len(p.vertices) - 2 for p in obj.data.polygons))


# ---------------------------------------------------------------------------
# 地面
# ---------------------------------------------------------------------------
def noise(h, w, scale, seed):
    """なめらかなノイズ（小さい乱数の画像を拡大して重ねる）。0〜1。"""
    rng = np.random.default_rng(seed)
    out = np.zeros((h, w), np.float32)
    amp = 1.0
    total = 0.0
    for octave in range(4):
        n = max(2, int(scale * (2 ** octave)))
        small = rng.random((n, n)).astype(np.float32)
        ys = np.linspace(0, n, h, endpoint=False)
        xs = np.linspace(0, n, w, endpoint=False)
        y0 = ys.astype(int); x0 = xs.astype(int)
        y1 = (y0 + 1) % n; x1 = (x0 + 1) % n          # 端をつなげる（繰り返して貼るので）
        fy = (ys - y0)[:, None]; fx = (xs - x0)[None, :]
        fy = fy * fy * (3 - 2 * fy); fx = fx * fx * (3 - 2 * fx)
        a = small[y0][:, x0]; b = small[y0][:, x1]
        c = small[y1][:, x0]; d = small[y1][:, x1]
        v = (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy
        out += v * amp
        total += amp
        amp *= 0.5
    return out / total


def ground_texture(kind, size=1024):
    if kind == "courtyard":
        size = 2048
    h = w = size
    seeds = {"road": 1, "sidewalk": 2, "dirt": 3, "crosswalk": 7, "courtyard": 8}
    n = noise(h, w, 8, seeds[kind])
    fine = noise(h, w, 64, seeds[kind] + 10)
    alb = np.ones((h, w, 4), np.float32)
    if kind == "road":
        # 1枚 = 横 10m（道の幅）× 縦 10m。真ん中に破線、端に白線。
        g = 0.07 + 0.05 * n + 0.04 * fine
        alb[..., 0] = g; alb[..., 1] = g; alb[..., 2] = g * 1.05
        u = np.linspace(0, 1, w, endpoint=False)[None, :].repeat(h, 0)
        v = np.linspace(0, 1, h, endpoint=False)[:, None].repeat(w, 1)
        center = (np.abs(u - 0.5) < 0.008) & (v % 1.0 < 0.5)
        edge = (np.abs(u - 0.03) < 0.006) | (np.abs(u - 0.97) < 0.006)
        paint = (center | edge) & (fine > 0.35)          # かすれた線
        for i, c in enumerate((0.55, 0.52, 0.42)):
            alb[..., i] = np.where(paint, c * (0.7 + 0.3 * n), alb[..., i])
        smooth = 0.25
    elif kind == "sidewalk":
        # 1枚 = 1.5m 四方のコンクリートの板。目地を暗く。
        g = 0.28 + 0.08 * n + 0.05 * fine
        alb[..., 0] = g; alb[..., 1] = g * 0.98; alb[..., 2] = g * 0.94
        u = np.linspace(0, 1, w, endpoint=False)[None, :].repeat(h, 0)
        v = np.linspace(0, 1, h, endpoint=False)[:, None].repeat(w, 1)
        joint = (np.minimum(u, 1 - u) < 0.006) | (np.minimum(v, 1 - v) < 0.006)
        for i in range(3):
            alb[..., i] = np.where(joint, alb[..., i] * 0.45, alb[..., i])
        smooth = 0.2
    elif kind == "crosswalk":
        # 1枚 = 道の幅（9.3m）× 4m。白い帯を道に沿って並べる。地は透明にせず、道路と同じ色。
        g = 0.07 + 0.05 * n + 0.04 * fine
        alb[..., 0] = g; alb[..., 1] = g; alb[..., 2] = g * 1.05
        u = np.linspace(0, 1, w, endpoint=False)[None, :].repeat(h, 0)
        v = np.linspace(0, 1, h, endpoint=False)[:, None].repeat(w, 1)
        stripe = ((u * 9.3) % 0.9 < 0.5) & (v > 0.1) & (v < 0.9) & (u > 0.03) & (u < 0.97) & (fine > 0.3)
        for i, c in enumerate((0.6, 0.6, 0.58)):
            alb[..., i] = np.where(stripe, c * (0.75 + 0.25 * n), alb[..., i])
        smooth = 0.25
    elif kind == "courtyard":
        # 中庭全体で1枚（48m × 32m）。コンクリートの板に、真ん中のオレンジの円と十字。
        g = 0.26 + 0.08 * n + 0.05 * fine
        alb[..., 0] = g; alb[..., 1] = g * 0.97; alb[..., 2] = g * 0.92
        u = np.linspace(0, 1, w, endpoint=False)[None, :].repeat(h, 0)
        v = np.linspace(0, 1, h, endpoint=False)[:, None].repeat(w, 1)
        x = (u - 0.5) * 2 * COURTYARD_HALF_WIDTH
        z = (v - 0.5) * (COURTYARD_Z_END - STREET_Z_END)
        r = np.sqrt(x * x + z * z)
        joint = ((x % 3.0) < 0.05) | ((z % 3.0) < 0.05)
        for i in range(3):
            alb[..., i] = np.where(joint, alb[..., i] * 0.55, alb[..., i])
        ring = (np.abs(r - 6.0) < 0.35) | ((r < 4.6) & ((np.abs(x) < 0.25) | (np.abs(z) < 0.25)))
        paint = ring & (fine > 0.3)
        for i, c in enumerate((0.85, 0.5, 0.08)):
            alb[..., i] = np.where(paint, c * (0.75 + 0.25 * n), alb[..., i])
        smooth = 0.2
    else:
        # 空き地: 乾いた土とがれきの粉。1枚 = 6m。
        g = 0.12 + 0.08 * n + 0.06 * fine
        alb[..., 0] = g * 1.15; alb[..., 1] = g * 1.0; alb[..., 2] = g * 0.82
        smooth = 0.1
    # 法線: 細かいノイズの傾きから作る
    height = n * 0.5 + fine
    gy, gx = np.gradient(height)
    strength = 6.0
    nx = -gx * strength; ny = gy * strength; nz = np.ones_like(nx)
    l = np.sqrt(nx * nx + ny * ny + nz * nz)
    nrm = np.stack([nx / l * 0.5 + 0.5, ny / l * 0.5 + 0.5, nz / l * 0.5 + 0.5, np.ones_like(nx)], -1)
    spec = np.zeros((h, w, 4), np.float32)
    spec[..., 3] = smooth
    out_dir = os.path.join(OUT_DIR, "ground")
    os.makedirs(out_dir, exist_ok=True)
    name = "Ground_" + kind
    paths = {k: os.path.join(out_dir, f"{name}_{k}.png") for k in ("albedo", "spec", "normal")}
    save_png(alb, paths["albedo"], "sRGB")
    save_png(spec, paths["spec"], "Non-Color")
    save_png(nrm.astype(np.float32), paths["normal"], "Non-Color")
    return make_material(name, paths["albedo"], paths["spec"], paths["normal"])


def add_box(name, x0, x1, y0, y1, z0, z1, mat=None, tile=(1.0, 1.0), uv_offset_x=0.0):
    """ゲームの座標（m）で箱を作る。上の面の UV は (x, z) を tile で割ったもの（繰り返して貼る）。"""
    bm = bmesh.new()
    corners = {}
    for ix, x in enumerate((x0, x1)):
        for iy, y in enumerate((y0, y1)):
            for iz, z in enumerate((z0, z1)):
                corners[(ix, iy, iz)] = bm.verts.new(to_blender(x, y, z))
    faces = [
        ((0, 1, 0), (1, 1, 0), (1, 1, 1), (0, 1, 1)),  # 上
        ((0, 0, 0), (0, 0, 1), (1, 0, 1), (1, 0, 0)),  # 下
        ((0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)),  # 手前
        ((1, 0, 1), (0, 0, 1), (0, 1, 1), (1, 1, 1)),  # 奥
        ((0, 0, 1), (0, 0, 0), (0, 1, 0), (0, 1, 1)),  # 左
        ((1, 0, 0), (1, 0, 1), (1, 1, 1), (1, 1, 0)),  # 右
    ]
    made = []
    for f in faces:
        try:
            made.append(bm.faces.new([corners[c] for c in f]))
        except ValueError:
            pass
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    uv = bm.loops.layers.uv.new("UVMap")
    for f in bm.faces:
        for loop in f.loops:
            p = loop.vert.co  # Blender の座標: (x, -z, y)
            gx, gz, gy = p.x, -p.y, p.z
            nz = abs(f.normal.z)
            if nz > 0.5:
                loop[uv].uv = (gx / tile[0] + uv_offset_x, gz / tile[1])
            elif abs(f.normal.x) > 0.5:
                loop[uv].uv = (gz / tile[0], gy / tile[1])
            else:
                loop[uv].uv = (gx / tile[0], gy / tile[1])
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    obj = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(obj)
    if mat:
        me.materials.append(mat)
    return obj


def prepare_ground():
    reset_scene()
    road = ground_texture("road")
    side = ground_texture("sidewalk")
    dirt = ground_texture("dirt")
    cross = ground_texture("crosswalk")
    yard = ground_texture("courtyard")
    z0, z1, z2 = STREET_Z_START, STREET_Z_END, COURTYARD_Z_END
    objs = [
        # 道路: 1枚 10m。u は x=-5 で 0、x=+5 で 1 になるようにずらす
        add_box("Road", -ROAD_HALF_WIDTH, ROAD_HALF_WIDTH, -1.0, 0.0, z0, z1, road, (10.0, 10.0), 0.5),
        add_box("SidewalkL", -SIDEWALK_OUTER, -ROAD_HALF_WIDTH, -1.0, 0.0, z0, z1, side, (1.5, 1.5)),
        add_box("SidewalkR", ROAD_HALF_WIDTH, SIDEWALK_OUTER, -1.0, 0.0, z0, z1, side, (1.5, 1.5)),
        add_box("DirtL", -GROUND_OUTER, -SIDEWALK_OUTER, -1.0, 0.0, z0, z1, dirt, (6.0, 6.0)),
        add_box("DirtR", SIDEWALK_OUTER, GROUND_OUTER, -1.0, 0.0, z0, z1, dirt, (6.0, 6.0)),
        # 中庭: 1枚の画像を全体に貼る（u = 0〜1 が x = -24〜24、v = 0〜1 が z = 128〜160）
        add_box("Courtyard", -COURTYARD_HALF_WIDTH, COURTYARD_HALF_WIDTH, -1.0, 0.0, z1, z2, yard,
                (2 * COURTYARD_HALF_WIDTH, z2 - z1), 0.5),
        add_box("CourtyardOutL", -GROUND_OUTER, -COURTYARD_HALF_WIDTH, -1.0, 0.0, z1, z2, dirt, (6.0, 6.0)),
        add_box("CourtyardOutR", COURTYARD_HALF_WIDTH, GROUND_OUTER, -1.0, 0.0, z1, z2, dirt, (6.0, 6.0)),
    ]
    # 中庭の v は z=128 で 0 から始める
    yard_obj = objs[5]
    uv = yard_obj.data.uv_layers[0].data
    for loop in yard_obj.data.loops:
        uv[loop.index].uv.y -= z1 / (z2 - z1)
    # 横断歩道: 道路の上に 5mm だけ浮かせた薄い板
    for i, cz in enumerate(CROSSWALK_ZS):
        o = add_box(f"Crosswalk{i}", -ROAD_HALF_WIDTH, ROAD_HALF_WIDTH, -0.01, 0.005,
                    cz - CROSSWALK_DEPTH / 2, cz + CROSSWALK_DEPTH / 2, cross,
                    (2 * ROAD_HALF_WIDTH, CROSSWALK_DEPTH), 0.5)
        uvd = o.data.uv_layers[0].data
        for loop in o.data.loops:
            uvd[loop.index].uv.y -= (cz - CROSSWALK_DEPTH / 2) / CROSSWALK_DEPTH
        objs.append(o)
    out_dir = os.path.join(OUT_DIR, "ground")
    export(objs, os.path.join(out_dir, "LastStandGround.fbx"))

    # 当たり判定: 地面1枚と、左右・スタートの後ろ・中庭の奥の見えない壁
    reset_scene()
    col = [
        add_box("ColGround", -GROUND_OUTER, GROUND_OUTER, -1.0, 0.0, z0, z2),
        add_box("ColWallL", -BOUNDS_X - 1.0, -BOUNDS_X, 0.0, BOUNDS_HEIGHT, z0, z2),
        add_box("ColWallR", BOUNDS_X, BOUNDS_X + 1.0, 0.0, BOUNDS_HEIGHT, z0, z2),
        add_box("ColWallStart", -BOUNDS_X, BOUNDS_X, 0.0, BOUNDS_HEIGHT, z0 - 1.0, z0),
        add_box("ColWallEnd", -BOUNDS_X, BOUNDS_X, 0.0, BOUNDS_HEIGHT, z2, z2 + 1.0),
    ]
    export(col, os.path.join(out_dir, "LastStandCollision.fbx"))


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    only = os.environ.get("LASTSTAND_ONLY")
    for name, meshy in PARTS.items():
        if only and name not in only.split(","):
            continue
        prepare_part(name, meshy)
    if not only or "ground" in only.split(","):
        prepare_ground()
    log("DONE")


main()
