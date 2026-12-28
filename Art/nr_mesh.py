"""Small mesh toolkit over Blender: metres, Z up, building fronts face -Y."""
import math
import os
import bpy
from nr_textures import TILE

HERE = os.path.dirname(os.path.abspath(__file__))
# name: (texture set or None, colour, roughness, metallic, glow strength)
MATS = {
    "Brick": ("Brick", (1, 1, 1), 1, 0, 0), "BrickDark": ("Brick", (0.42, 0.45, 0.55), 1, 0, 0),
    "BrickTan": ("Brick", (1.15, 1.35, 1.25), 1, 0, 0),
    "Stone": ("Stone", (1, 1, 1), 1, 0, 0), "Plaster": ("Plaster", (1, 1, 1), 1, 0, 0),
    "Asphalt": ("Asphalt", (1, 1, 1), 1, 0, 0), "Sidewalk": ("Sidewalk", (1, 1, 1), 1, 0, 0),
    "Wood": ("Wood", (1, 1, 1), 1, 0, 0), "Metal": ("Metal", (1, 1, 1), 1, 0.6, 0),
    "Iron": (None, (0.018, 0.02, 0.023), 0.42, 0.7, 0), "Chrome": (None, (0.62, 0.64, 0.66), 0.14, 1, 0),
    "Brass": (None, (0.55, 0.33, 0.10), 0.28, 1, 0), "Rubber": (None, (0.012, 0.012, 0.013), 0.7, 0, 0),
    "PaintBlack": (None, (0.008, 0.009, 0.012), 0.12, 0.2, 0), "PaintMaroon": (None, (0.085, 0.008, 0.01), 0.14, 0.2, 0),
    "PaintGreen": (None, (0.012, 0.05, 0.04), 0.3, 0.1, 0), "PaintRed": (None, (0.32, 0.012, 0.012), 0.3, 0.1, 0),
    "Enamel": (None, (0.02, 0.022, 0.03), 0.22, 0.1, 0), "Paper": (None, (0.5, 0.46, 0.36), 0.8, 0, 0),
    "GlassDark": (None, (0.012, 0.016, 0.022), 0.06, 0.3, 0), "GlassLit": (None, (1, 0.52, 0.19), 0.3, 0, 2.6),
    "GlassDim": (None, (0.75, 0.30, 0.10), 0.3, 0, 0.7), "GlassCool": (None, (0.45, 0.65, 0.8), 0.3, 0, 0.8),
    "LampGlow": (None, (1, 0.62, 0.28), 0.3, 0, 22), "HeadGlow": (None, (1, 0.80, 0.52), 0.2, 0, 30),
    "TailGlow": (None, (1, 0.02, 0.01), 0.2, 0, 6), "NeonRed": (None, (1, 0.03, 0.035), 0.3, 0, 16),
    "NeonAmber": (None, (1, 0.40, 0.06), 0.3, 0, 13), "NeonTeal": (None, (0.05, 0.75, 0.72), 0.3, 0, 9),
    "Cloth": (None, (0.045, 0.037, 0.028), 0.9, 0, 0), "ClothDark": (None, (0.014, 0.015, 0.019), 0.9, 0, 0),
    "Skin": (None, (0.42, 0.24, 0.16), 0.55, 0, 0),
}


def material(name):
    m = bpy.data.materials.get("M_" + name)
    if m:
        return m
    tex, col, rough, metal, glow = MATS[name]
    m = bpy.data.materials.new("M_" + name)
    m.use_nodes = True
    nt, L = m.node_tree, m.node_tree.links
    p = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
    p.inputs["Metallic"].default_value = metal
    p.inputs["Roughness"].default_value = rough
    p.inputs["Base Color"].default_value = (*[min(c, 1) for c in col], 1)
    if glow:
        p.inputs["Emission Color"].default_value = (*col, 1)
        p.inputs["Emission Strength"].default_value = glow
    if tex:
        def img(s, data):
            n = nt.nodes.new("ShaderNodeTexImage")
            n.image = bpy.data.images.load(f"{HERE}/textures/T_{tex}_{s}.png", check_existing=True)
            if data:
                n.image.colorspace_settings.name = "Non-Color"
            return n
        mul = nt.nodes.new("ShaderNodeVectorMath")
        mul.operation = "MULTIPLY"
        mul.inputs[1].default_value = col
        L.new(img("C", False).outputs[0], mul.inputs[0])
        L.new(mul.outputs[0], p.inputs["Base Color"])
        L.new(img("R", True).outputs[0], p.inputs["Roughness"])
        nm = nt.nodes.new("ShaderNodeNormalMap")
        L.new(img("N", True).outputs[0], nm.inputs["Color"])
        L.new(nm.outputs[0], p.inputs["Normal"])
    return m


class Mesh:
    def __init__(self, name):
        self.name, self.v, self.f, self.m, self.s, self.mats = name, [], [], [], [], []

    def face(self, pts, mat, smooth=False):
        i = len(self.v)
        self.v += [tuple(p) for p in pts]
        self._f(range(i, i + len(pts)), mat, smooth)

    def _f(self, idx, mat, smooth):
        if mat not in self.mats:
            self.mats.append(mat)
        self.f.append(tuple(idx)); self.m.append(self.mats.index(mat)); self.s.append(smooth)

    def box(self, x0, x1, y0, y1, z0, z1, mat, skip=""):
        P = lambda *q: [((x0, x1)[a], (y0, y1)[b], (z0, z1)[c]) for a, b, c in q]
        for k, q in {"f": ((0, 0, 0), (1, 0, 0), (1, 0, 1), (0, 0, 1)), "b": ((1, 1, 0), (0, 1, 0), (0, 1, 1), (1, 1, 1)),
                     "l": ((0, 1, 0), (0, 0, 0), (0, 0, 1), (0, 1, 1)), "r": ((1, 0, 0), (1, 1, 0), (1, 1, 1), (1, 0, 1)),
                     "t": ((0, 0, 1), (1, 0, 1), (1, 1, 1), (0, 1, 1)), "d": ((0, 1, 0), (1, 1, 0), (1, 0, 0), (0, 0, 0))}.items():
            if k not in skip:
                self.face(P(*q), mat)

    def loft(self, rings, mat, caps=True, smooth=True):
        """Skin closed rings of equal length, given counter-clockwise when seen from the end."""
        n, i = len(rings[0]), len(self.v)
        for r in rings:
            self.v += [tuple(p) for p in r]
        for a in range(len(rings) - 1):
            for b in range(n):
                c = (b + 1) % n
                self._f((i + a * n + b, i + a * n + c, i + a * n + n + c, i + a * n + n + b), mat, smooth)
        if caps:
            self.face(rings[0][::-1], mat)
            self.face(rings[-1], mat)

    def lathe(self, prof, mat, at=(0, 0, 0), n=20, caps=True):
        self.loft([[(at[0] + r * math.cos(2 * math.pi * k / n), at[1] + r * math.sin(2 * math.pi * k / n), at[2] + z)
                    for k in range(n)] for r, z in prof], mat, caps)

    def tube(self, pts, r, mat, n=8):
        from mathutils import Vector as V
        pts = [V(p) for p in pts]
        rings = []
        for i, p in enumerate(pts):
            a = (p - pts[i - 1]).normalized() if i else None
            b = (pts[i + 1] - p).normalized() if i < len(pts) - 1 else None
            t = ((a or b) + (b or a))
            t = t.normalized() if t.length > 1e-4 else (a or b)
            up = V((0, 0, 1)) if abs(t.z) < 0.9 else V((0, 1, 0))
            s = t.cross(up).normalized(); u = s.cross(t)
            k = 1 / max(0.6, t.dot(b or a))
            rings.append([p + (s * math.cos(q) - u * math.sin(q)) * r * k for q in (2 * math.pi * j / n for j in range(n))])
        self.loft([r[::-1] for r in rings], mat)

    def bar(self, a, b, w, mat):
        self.tube([a, b], w * 0.7071, mat, 4)
        for k in range(1, 7):
            self.s[-k] = False

    def finish(self, bevel=0.0, coll=None):
        me = bpy.data.meshes.new(self.name)
        me.from_pydata(self.v, [], self.f)
        for m in self.mats:
            me.materials.append(material(m))
        me.polygons.foreach_set("material_index", self.m)
        me.polygons.foreach_set("use_smooth", self.s)
        uv = me.uv_layers.new(name="UVMap").data
        for p in me.polygons:  # box projection at real scale, so every texture has one size everywhere
            t = TILE.get(MATS[self.mats[p.material_index]][0], 1.0)
            ax = max(range(3), key=lambda k: abs(p.normal[k]))
            for li in p.loop_indices:
                c = me.vertices[me.loops[li].vertex_index].co
                a, b = ((c.y, c.z), (c.x, c.z), (c.x, c.y))[ax]
                uv[li].uv = (a / t, b / t)
        me.validate()
        o = bpy.data.objects.new(self.name, me)
        (coll or bpy.context.scene.collection).objects.link(o)
        if bevel:
            w = o.modifiers.new("weld", "WELD"); w.merge_threshold = 0.0005
            b = o.modifiers.new("bevel", "BEVEL"); b.width = bevel; b.segments = 2; b.limit_method = "ANGLE"; b.angle_limit = 0.9
            o.modifiers.new("wn", "WEIGHTED_NORMAL")
        return o


def ring(cx, hw, z0, z1, p=3.0, n=24, y=0.0):
    """Rounded-box cross-section in the YZ plane at x = cx."""
    out = []
    for k in range(n):
        a = 2 * math.pi * k / n
        c, s = math.cos(a), math.sin(a)
        out.append((cx, y + hw * math.copysign(abs(c) ** (2 / p), c), (z0 + z1) / 2 + (z1 - z0) / 2 * math.copysign(abs(s) ** (2 / p), s)))
    return out
