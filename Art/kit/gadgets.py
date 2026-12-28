"""Hand-held hero props: gadgets, burglar's tools, loot and the nickel. Authored in millimetres, returned in metres.
Every prop is a stack of closed parts; each part gets its own bevel, optional cuts and worn-edge material, then all are merged
into one triangle mesh with area-weighted normals, so flat faces stay flat and rounded edges catch the light."""
import math
import random
import bmesh
import bpy
from mathutils import Matrix, Vector as V
from mathutils.geometry import tessellate_polygon
from nr_mesh import MATS, material

MATS.update({
    "G_NickelBright": (None, (0.66, 0.64, 0.60), 0.13, 1, 0), "G_Nickel": (None, (0.56, 0.54, 0.50), 0.27, 1, 0), "G_NickelShade": (None, (0.09, 0.085, 0.08), 0.5, 1, 0), "G_NickelTone": (None, (0.23, 0.215, 0.195), 0.40, 1, 0),
    "G_Steel": (None, (0.36, 0.37, 0.39), 0.30, 1, 0), "G_SteelDark": (None, (0.085, 0.09, 0.10), 0.40, 1, 0),
    "G_Blued": (None, (0.052, 0.062, 0.088), 0.28, 1, 0), "G_BluedWorn": (None, (0.20, 0.21, 0.235), 0.30, 1, 0),
    "G_Forged": ("Metal", (4.0, 4.6, 5.4), 1, 0.85, 0), "G_Brass": (None, (0.48, 0.29, 0.095), 0.30, 1, 0),
    "G_BrassOld": (None, (0.19, 0.115, 0.045), 0.48, 1, 0), "G_Copper": (None, (0.46, 0.17, 0.075), 0.33, 1, 0),
    "G_Gold": (None, (0.72, 0.40, 0.085), 0.30, 1, 0), "G_GoldDeep": (None, (0.20, 0.085, 0.014), 0.60, 1, 0),
    "G_Red": (None, (0.27, 0.010, 0.010), 0.36, 0, 0), "G_RedDeep": (None, (0.10, 0.006, 0.007), 0.45, 0, 0),
    "G_Amber": (None, (0.50, 0.19, 0.022), 0.45, 0, 0), "G_Slate": (None, (0.030, 0.043, 0.052), 0.48, 0.1, 0),
    "G_Black": (None, (0.007, 0.008, 0.011), 0.30, 0, 0), "G_White": (None, (0.52, 0.49, 0.41), 0.34, 0, 0),
    "G_Bakelite": (None, (0.016, 0.008, 0.006), 0.20, 0, 0), "G_Rubber": (None, (0.014, 0.014, 0.015), 0.58, 0, 0),
    "G_RubberRed": (None, (0.11, 0.018, 0.013), 0.52, 0, 0), "G_Thread": (None, (0.30, 0.22, 0.12), 0.85, 0, 0),
    "G_Braid": (None, (0.055, 0.036, 0.018), 0.88, 0, 0), "G_BraidDark": (None, (0.012, 0.012, 0.015), 0.88, 0, 0),
    "G_Walnut": ("Wood", (1.7, 1.25, 0.95), 1, 0, 0), "G_Beech": ("Wood", (4.2, 5.4, 5.6), 1, 0, 0),
    "G_Leather": ("Plaster", (0.62, 0.27, 0.15), 1, 0, 0), "G_LeatherDark": ("Plaster", (0.13, 0.095, 0.09), 1, 0, 0),
    "G_LeatherEdge": (None, (0.17, 0.085, 0.04), 0.7, 0, 0), "G_LeatherOx": ("Plaster", (0.50, 0.050, 0.045), 1, 0, 0),
    "G_Felt": ("Plaster", (0.10, 0.15, 0.22), 1, 0, 0), "G_Paper": ("Plaster", (3.9, 3.7, 3.4), 1, 0, 0),
    "G_PaperEdge": (None, (0.42, 0.345, 0.215), 0.85, 0, 0), "G_PaperEdgeDark": (None, (0.20, 0.165, 0.11), 0.9, 0, 0),
    "G_Note": ("Plaster", (2.9, 3.3, 3.1), 1, 0, 0), "G_NoteInk": (None, (0.018, 0.060, 0.042), 0.75, 0, 0),
    "G_InkRed": (None, (0.27, 0.014, 0.012), 0.78, 0, 0), "G_Ink": (None, (0.010, 0.010, 0.014), 0.7, 0, 0), "G_Void": (None, (0.002, 0.002, 0.003), 0.8, 0, 0),
    "G_GlassClear": (None, (0.045, 0.062, 0.066), 0.04, 0.35, 0), "G_GlassGas": (None, (0.010, 0.075, 0.055), 0.04, 0.2, 0.12), "G_GlassEdge": (None, (0.13, 0.19, 0.185), 0.06, 0.35, 0),
    "G_GlassLens": (None, (0.42, 0.44, 0.42), 0.05, 0.6, 0), "G_Bulb": (None, (1.0, 0.72, 0.40), 0.2, 0, 1.2),
})
TILES = {"Wood": 0.80, "Metal": 0.16, "Plaster": 0.24}  # texture size in metres: far finer than the street uses
TAU = math.tau

# ---------------------------------------------------------------- placing and plain geometry (all return verts, faces)
def T(x=0, y=0, z=0): return Matrix.Translation((x, y, z))
def RX(d): return Matrix.Rotation(math.radians(d), 4, "X")
def RY(d): return Matrix.Rotation(math.radians(d), 4, "Y")
def RZ(d): return Matrix.Rotation(math.radians(d), 4, "Z")
def SC(x, y, z): return Matrix.Diagonal((x, y, z, 1))
def aim(a, b): return T(*a) @ (V(b) - V(a)).to_track_quat("Z", "Y").to_matrix().to_4x4()


def circ(r, n=24, x=0, y=0, a0=0, a1=360):
    full = abs(a1 - a0) >= 360
    return [(x + r * math.cos(math.radians(a0 + (a1 - a0) * k / (n if full else n - 1))), y + r * math.sin(math.radians(a0 + (a1 - a0) * k / (n if full else n - 1)))) for k in range(n)]


def rect(w, h, r=0, k=4, x=0, y=0):
    p = [(x - w / 2, y - h / 2), (x + w / 2, y - h / 2), (x + w / 2, y + h / 2), (x - w / 2, y + h / 2)]
    return fil(p, r, k) if r else p


def fil(pts, r, k=3, closed=True):
    """Round the corners of a 2D polyline; a point may carry its own radius as a third number."""
    out, n = [], len(pts)
    for i, p in enumerate(pts):
        rr, P = (p[2] if len(p) > 2 else r), V(p[:2])
        if not rr or (not closed and i in (0, n - 1)):
            out.append(tuple(P)); continue
        a, b = V(pts[i - 1][:2]) - P, V(pts[(i + 1) % n][:2]) - P
        if a.length < 1e-6 or b.length < 1e-6:
            continue
        A, B = P + a * min(.49, rr / a.length), P + b * min(.49, rr / b.length)
        m = 1 if rr < .95 else min(k, 1 + math.ceil(rr * .7))  # sub-millimetre roundings are chamfers; smooth normals do the rest
        for j in range(m + 1):
            t = j / m
            out.append(tuple(A * (1 - t) ** 2 + P * 2 * t * (1 - t) + B * t * t))
    return out


def cr(pts, k=6, closed=False):
    """Catmull-Rom curve through the points."""
    P, out, n = [V(p) for p in pts], [], len(pts)
    g = (lambda i: P[i % n]) if closed else (lambda i: P[max(0, min(n - 1, i))])
    for i in range(n if closed else n - 1):
        a, b, c, d = g(i - 1), g(i), g(i + 1), g(i + 2)
        for j in range(k):
            t = j / k
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out if closed else out + [P[-1]]


def loft(rings, caps=True, loop=False):
    n, v, f = len(rings[0]), [tuple(p) for r in rings for p in r], []
    m = len(rings)
    for a in range(m if loop else m - 1):
        for b in range(n):
            c, d = (b + 1) % n, (a + 1) % m
            f.append((a * n + b, a * n + c, d * n + c, d * n + b))
    if caps and not loop:
        f += [tuple(range(n))[::-1], tuple(range((m - 1) * n, m * n))]
    return v, f


def box(w, d, h, x=0, y=0, z=0):
    """Centred in x and y, standing on z."""
    return loft([[(a, b, c) for a, b in rect(w, d, 0, x=x, y=y)] for c in (z, z + h)])


def lathe(prof, n=32, loop=False):
    """Turned part; sides are thinned out for small radii (a negative n is taken as given)."""
    n = -n if n < 0 else min(n, round(6 + 5.8 * math.sqrt(max(q[0] for q in prof))))
    return loft([[(r * math.cos(TAU * k / n), r * math.sin(TAU * k / n), z) for k in range(n)] for r, z in [p[:2] for p in prof]], True, loop)


def flute(prof, n, depth, per=4, wave=None):
    """Lathe with n lengthwise grooves; a profile point's third number scales the groove depth."""
    wave = wave or [0, .8, 1, .8][:per]
    return loft([[((r - depth * s * wave[k % per]) * math.cos(TAU * k / (n * per)), (r - depth * s * wave[k % per]) * math.sin(TAU * k / (n * per)), z) for k in range(n * per)] for r, z, s in prof])


def ext(outline, h, z=0, holes=()):
    if not holes:
        return loft([[(x, y, c) for x, y in outline] for c in (z, z + h)])
    loops, v, f = [outline] + list(holes), [], []
    flat = [p for l in loops for p in l]
    n = len(flat)
    v = [(x, y, z) for x, y in flat] + [(x, y, z + h) for x, y in flat]
    for t in tessellate_polygon([[V((x, y, 0)) for x, y in l] for l in loops]):
        f += [tuple(t), tuple(i + n for i in t)]
    s = 0
    for l in loops:
        for k in range(len(l)):
            a, b = s + k, s + (k + 1) % len(l)
            f.append((a, b, b + n, a + n))
        s += len(l)
    return v, f


def sweep(path, prof, n=8, closed=False, up=None, scale=None):
    """Tube (prof = radius) or section (prof = points) along a path; `up` fixes the section's second axis."""
    P = [V(p) for p in path]
    sec = circ(prof, n) if isinstance(prof, (int, float)) else prof
    N, rings, m = None, [], len(P)
    tan = [((P[(i + 1) % m] if closed or i < m - 1 else P[i]) - (P[i - 1] if closed or i else P[i])).normalized() for i in range(m)]
    frames = []
    for t in tan:
        if up is not None:
            N = V(up).cross(t).normalized()
        else:
            N = N if N is not None else (V((0, 0, 1)) if abs(t.z) < .9 else V((1, 0, 0))).cross(t)
            N = (N - t * N.dot(t)).normalized()
        frames.append((N, t.cross(N)))
    twist = 0
    if closed and up is None:
        a = frames[-1][0] - tan[0] * frames[-1][0].dot(tan[0])
        twist = math.atan2(a.dot(frames[0][1]), a.dot(frames[0][0]))
    for i, (p, (a, b)) in enumerate(zip(P, frames)):
        k, q = (scale(i / (m - 1)) if scale else 1), -twist * i / m
        c, s = math.cos(q), math.sin(q)
        rings.append([p + (a * (u * c - w * s) + b * (u * s + w * c)) * k for u, w in sec])
    return (*loft(rings, not closed, closed), 85 if isinstance(prof, (int, float)) and n > 4 else 42)  # third item: shade round tubes smooth


def torus(R, r, n=24, k=8, z=0):
    n, R = (-n, -R) if R < 0 else (n, R)
    k = min(k, 4 if r < .45 else 5 if r < .9 else 6 if r < 1.5 else 8)
    return lathe([(R + r * math.cos(TAU * i / k), z + r * math.sin(TAU * i / k)) for i in range(k)], n, True) + (85,)


def ball(r, n=16, k=8, a=1.0):
    return lathe([(max(0, r * math.sin(math.pi * i / k)), -r * a * math.cos(math.pi * i / k)) for i in range(k + 1)], n)


def helix(R, r, turns, pitch, n=6, per=14, z=0, a0=0):
    return sweep([(R * math.cos(a0 + TAU * i / per), R * math.sin(a0 + TAU * i / per), z + pitch * i / per) for i in range(int(turns * per) + 1)], r, n)


def gear(teeth, r0, r1, h, holes=()):
    o = []
    for k in range(teeth):
        o += [(r * math.cos(TAU * (k + a) / teeth), r * math.sin(TAU * (k + a) / teeth)) for a, r in ((0, r0), (.28, r0), (.42, r1), (.60, r1), (.74, r0))]
    return ext(o, h, 0, holes)


def drop(h, n=28, m=1.45, x=0, y=0):
    """Raindrop outline, tip up, centred on its box."""
    return [(x + h * .50 * math.sin(t) * math.sin(t / 2) ** m, y + h * .5 * math.cos(t)) for t in (TAU * k / n for k in range(n))]


def dome(outline, h, k=5, z=0, c=None, power=1.0):
    c = c or (sum(p[0] for p in outline) / len(outline), sum(p[1] for p in outline) / len(outline))
    R = [[(x, y, z - .02) for x, y in outline]]
    for i in range(k + 1):
        q = math.pi / 2 * i / k
        s = math.cos(q)
        R.append([(c[0] + (x - c[0]) * s, c[1] + (y - c[1]) * s, z + h * math.sin(q) ** power) for x, y in outline])
    return loft(R)


_glyph = {}
def glyph(ch, res=2, bold=.02):
    """A letter from Blender's own built-in font, one unit tall: verts, faces of a unit-deep solid, and its width."""
    if (ch, res, bold) not in _glyph:
        c = bpy.data.curves.new("t", "FONT"); c.body, c.extrude, c.resolution_u, c.offset = ch, .5, res, bold
        o = bpy.data.objects.new("t", c)
        me = bpy.data.meshes.new_from_object(o)
        x0 = min(v.co.x for v in me.vertices)
        _glyph[ch, res, bold] = ([(v.co.x - x0, v.co.y, v.co.z + .5) for v in me.vertices], [tuple(p.vertices) for p in me.polygons], max(v.co.x for v in me.vertices) - x0)
        bpy.data.objects.remove(o); bpy.data.meshes.remove(me); bpy.data.curves.remove(c)
    return _glyph[ch, res, bold]


def printed(g):
    """Only the top skin of a letter, for ink on a surface."""
    v, f = g
    top = [q for q in f if all(v[i][2] > .5 for i in q)]
    return v, [q if (V(v[q[1]]) - V(v[q[0]])).cross(V(v[q[2]]) - V(v[q[0]])).z > 0 else q[::-1] for q in top]


def wrap(g, r, step=2.0):
    """Bend a flat piece (x across, y up, z out) round an upright cylinder; x = 0 faces -Y."""
    b = bmesh.new(); vs = [b.verts.new(p) for p in g[0]]
    for q in g[1]:
        try: b.faces.new([vs[i] for i in q])
        except ValueError: pass
    bmesh.ops.remove_doubles(b, verts=b.verts, dist=1e-4)
    x0, x1 = min(p[0] for p in g[0]), max(p[0] for p in g[0])
    for k in range(math.ceil(x0 / step), math.floor(x1 / step) + 1):
        bmesh.ops.bisect_plane(b, geom=b.verts[:] + b.edges[:] + b.faces[:], plane_co=(k * step, 0, 0), plane_no=(1, 0, 0))
    b.verts.index_update()
    out = [((r + v.co.z) * math.sin(v.co.x / r), -(r + v.co.z) * math.cos(v.co.x / r), v.co.y) for v in b.verts], [tuple(v.index for v in q.verts) for q in b.faces]
    b.free()
    return out


# ---------------------------------------------------------------- the prop builder
class Prop:
    def __init__(self, name):
        self.name, self.v, self.f, self.fm, self.n, self.mats = name, [], [], [], [], []

    def _mat(self, m):
        if m not in self.mats:
            self.mats.append(m)
        return self.mats.index(m)

    def add(self, geo, mat, M=None, bevel=0, seg=2, edge=None, cuts=(), cutmat=None, sharp=42, flat=False, limit=32, noback=False):
        """geo = (verts, faces) in mm; edge = material for the bevels (wear); cuts = [(geo, matrix)] carved away in the part's own space."""
        sharp = geo[2] if len(geo) > 2 and sharp == 42 else sharp
        def solid(g, M=None):
            b = bmesh.new()
            vs = [b.verts.new(M @ V(p) if M else p) for p in g[0]]
            for q in g[1]:
                try: b.faces.new([vs[i] for i in q])
                except ValueError: pass
            bmesh.ops.remove_doubles(b, verts=b.verts, dist=1e-4)
            bmesh.ops.dissolve_degenerate(b, edges=b.edges, dist=1e-4)
            if not flat:
                bmesh.ops.recalc_face_normals(b, faces=b.faces)
            return b
        def obj(b):
            me = bpy.data.meshes.new("p"); b.to_mesh(me); b.free()
            o = bpy.data.objects.new("p", me); bpy.context.scene.collection.objects.link(o)
            return o
        seg = 1 if bevel < .6 else seg
        names = [mat] + ([edge] if edge else []) + ([cutmat] if cutmat else [])
        b, tmp = solid(geo), []
        if bevel:  # caps with holes arrive as triangles: join them so the bevel has room
            bmesh.ops.dissolve_limit(b, angle_limit=.004, verts=b.verts, edges=b.edges)
        if bevel or cuts:
            o = obj(b); tmp.append(o)
            for nm in names:
                o.data.materials.append(material(nm))
            for g, m in cuts:
                c = obj(solid(g, m)); tmp.append(c); c.data.materials.append(material(cutmat or mat))
                d = o.modifiers.new("c", "BOOLEAN"); d.operation, d.solver, d.object = "DIFFERENCE", "EXACT", c
                if hasattr(d, "material_mode"): d.material_mode = "TRANSFER"
            if bevel:
                w = o.modifiers.new("b", "BEVEL"); w.width, w.segments, w.limit_method, w.angle_limit = bevel, seg, "ANGLE", math.radians(limit)
                w.miter_outer = "MITER_ARC"
                if edge: w.material = 1
            ev = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); me = ev.to_mesh()
            b = bmesh.new(); b.from_mesh(me); ev.to_mesh_clear()
            bmesh.ops.remove_doubles(b, verts=b.verts, dist=2e-3)
            bmesh.ops.dissolve_degenerate(b, edges=b.edges, dist=2e-3)
            slots = [s.material.name[2:] for s in o.material_slots if s.material]
        else:
            slots = names
        for o in tmp:
            me = o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
        M = M or Matrix.Identity(4)
        if noback:  # buried underside of a relief
            b.normal_update()
            bmesh.ops.delete(b, geom=[f for f in b.faces if f.normal.z < -.7], context="FACES")
        b.transform(M)
        if M.determinant() < 0:
            bmesh.ops.reverse_faces(b, faces=b.faces)
        b.normal_update()
        lim, area = math.radians(sharp), {f: f.calc_area() for f in b.faces}
        corner = {}
        for v in b.verts:  # average face normals by area across edges softer than `sharp`
            left = set(v.link_faces)
            while left:
                fan, todo = [], [left.pop()]
                while todo:
                    f = todo.pop(); fan.append(f)
                    for e in f.edges:
                        if v in e.verts and len(e.link_faces) == 2 and e.calc_face_angle(9) < lim:
                            g = e.link_faces[1] if e.link_faces[0] is f else e.link_faces[0]
                            if g in left:
                                left.discard(g); todo.append(g)
                n = V((0, 0, 0))
                for f in fan: n += f.normal * (area[f] + 1e-9)
                n = n.normalized() if n.length > 1e-12 else fan[0].normal
                for f in fan: corner[f, v] = n
        base = len(self.v)
        b.verts.index_update()
        self.v += [v.co * .001 for v in b.verts]
        for t in b.calc_loop_triangles():
            f = t[0].face
            self.f.append(tuple(base + l.vert.index for l in t)); self.n += [corner[f, l.vert] for l in t]
            self.fm.append(self._mat(slots[min(f.material_index, len(slots) - 1)]))
        b.free()

    # small fittings, all standing on local z = 0 and pointing up +Z
    def text(self, s, size, mat, M=None, h=.08, bevel=0, gap=.12, arc=None, inside=False, res=2, space=.38, edge=None, sx=1.0, ink=False, cyl=0, bold=.02, noback=False):
        """Centred lettering; with arc, letters stand on a circle of that radius (inside = reading along the bottom).
        ink = a printed skin h above the surface instead of a solid letter; cyl = wrap round an upright cylinder of that radius."""
        M = M or Matrix.Identity(4)
        W = [space if c == " " else glyph(c, res, bold)[2] * sx for c in s]
        x = -(sum(W) + gap * (len(s) - 1)) / 2
        for c, w in zip(s, W):
            if c != " ":
                g, m = glyph(c, res, bold), T(x * size, 0, 0)
                if arc:
                    a = math.degrees((x + w / 2) * size / arc)
                    m = (RZ(a) @ T(-w * size / 2, -arc - size * .7, 0)) if inside else (RZ(-a) @ T(-w * size / 2, arc, 0))
                if ink: g = printed(g[:2])
                g = [(p[0] * size * sx, p[1] * size, p[2] * h) for p in g[0]], g[1]
                if cyl: g, m = wrap(([(q[0] + x * size, q[1], q[2]) for q in g[0]], g[1]), cyl), T()
                self.add(g, mat, M @ m, bevel, 1, edge, flat=ink, noback=noback)
            x += w + gap

    def screw(self, r, M, mat="G_Steel", h=None, slot=None):
        h = h or r * .45
        a = random.Random(round(M[0][3] * 7 + M[1][3] * 13 + M[2][3] * 3)).uniform(0, 180) if slot is None else slot
        self.add(lathe([(0, -h), (r, -h), (r, h * .45), (r * .82, h * .9), (0, h * 1.1)], 14), mat, M, cuts=[(box(r * 2.4, r * .28, h * 2, 0, 0, h * .35), RZ(a))], cutmat="G_Void")

    def rivet(self, r, M, mat="G_Steel", n=12):
        self.add(lathe([(0, -r * .4), (r, -r * .4), (r, 0), (r * .86, r * .34), (r * .5, r * .58), (0, r * .66)], n), mat, M)

    def nut(self, r, h, M, mat="G_Brass", stud=0, knurl=False):
        self.add(ext(circ(r, 6), h) if not knurl else flute([(0, 0, 0), (r * .92, 0, 0), (r, h * .12, 1), (r, h * .88, 1), (r * .92, h, 0), (0, h, 0)], 16, r * .1, 2, [0, 1]), mat, M, 0 if knurl else r * .1, 2, sharp=30 if knurl else 42)
        if stud:
            self.add(lathe([(0, 0), (r * .45, 0), (r * .45, h + stud - r * .15), (r * .3, h + stud), (0, h + stud)], 12), "G_Steel", M)

    def foot(self, r, h, M, mat="G_Rubber"):
        self.add(lathe([(0, 0), (r * .84, 0), (r * .92, h * .15), (r, h), (0, h)], 16), mat, M, sharp=50)

    def finish(self, ground=True):
        """ground: nothing may dip below the table the prop lies on."""
        if ground:
            self.v = [V((v.x, v.y, max(0, v.z))) for v in self.v]
        me = bpy.data.meshes.new(self.name)
        me.from_pydata(self.v, [], self.f)
        for m in self.mats:
            me.materials.append(material(m))
        me.polygons.foreach_set("material_index", self.fm)
        me.polygons.foreach_set("use_smooth", [True] * len(self.f))
        uv = me.uv_layers.new(name="UVMap").data
        for p in me.polygons:
            t = TILES.get(MATS[self.mats[p.material_index]][0], .25)
            ax = max(range(3), key=lambda k: abs(p.normal[k]))
            for li in p.loop_indices:
                c = me.vertices[me.loops[li].vertex_index].co
                a, b = ((c.y, c.z), (c.x, c.z), (c.x, c.y))[ax]
                uv[li].uv = (a / t + .0625, b / t)  # the offset centres one plank on the origin
        me.normals_split_custom_set(self.n)
        o = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(o)
        return o


# ---------------------------------------------------------------- the nickel
def coin():
    """The Port Sorrow nickel, 22 mm. Heads: a raindrop falling on the city. Tails: an umbrella and five drops, for five."""
    p, N, D, S = Prop("SM_Coin"), "G_Nickel", "G_NickelTone", "G_NickelBright"
    R, F, H = 11.0, .36, 1.95  # radius, field depth below the rim, thickness
    lo, hi = F, H - F
    p.add(lathe([(9.80, lo - .1), (9.93, .09), (10.12, 0), (10.55, 0), (10.80, .08), (10.86, .22), (10.86, H - .22), (10.80, H - .08), (10.55, H), (10.12, H), (9.93, H - .09), (9.80, hi + .1)], -72, True), N, sharp=60)
    n = 240  # reeded edge
    p.add(loft([[((R - d - (0, .13)[k % 2] * e) * math.cos(TAU * k / n), (R - d - (0, .13)[k % 2] * e) * math.sin(TAU * k / n), z) for k in range(n)] for d, z, e in ((.2, .08, 0), (0, .24, 1), (0, H - .24, 1), (.2, H - .08, 0))], False), N, sharp=25)
    p.add(lathe([(0, lo), (9.9, lo), (9.9, hi), (0, hi)], -48), D)
    def beads(M):
        for k in range(60):
            a = TAU * k / 60
            p.add(lathe([(.29, -.03), (.20, .14), (0, .20)], -6), N, M @ T(9.30 * math.cos(a), 9.30 * math.sin(a), 0))
    A = T(0, 0, hi)
    beads(A)
    p.text("PORT SORROW", 2.0, S, A @ T(0, 0, -.03), .25, .05, .20, arc=6.95, sx=.95, bold=.03, noback=True, space=.3)
    p.text("1947", 1.75, S, A @ T(0, 0, -.03), .25, .05, .24, arc=7.0, inside=True, bold=.03, noback=True)
    for s in (-1, 1):
        p.add(dome([(0, -.62), (.34, 0), (0, .62), (-.34, 0)], .24, 1), S, A @ RZ(s * 116) @ T(0, 7.7, 0), sharp=20, noback=True)
    for x, y, l in ((-4.7, 3.3, 1.7), (-3.6, 4.7, 1.2), (-3.2, 2.5, 1.2), (-6.0, 2.1, 1.2), (4.2, 4.2, 1.4), (5.7, 2.4, 1.5), (3.3, 2.5, 1.2)):
        p.add(sweep([(x + .12 * l, y + .5 * l, 0), (x, y, .02), (x - .12 * l, y - .5 * l, 0)], [(-.10, -.03), (.10, -.03), (0, .15)], up=(0, 0, 1)), N, A)
    p.add(dome(drop(8.4, 44, 1.35, 0, 2.05), .34, 7, c=(0, .5), power=.8), S, A)
    p.add(sweep([(-1.45, -.5, .20), (-1.66, .3, .225), (-1.45, 1.2, .24), (-.95, 2.1, .25)], [(-.17, -.06), (.17, -.06), (0, .06)], up=(0, 0, 1), scale=lambda t: .35 + 1.3 * math.sin(math.pi * min(1, t + .12))), D, A)
    base = -3.45
    def tower(x, w, tiers, z, spire=0):
        y = base
        for i, (k, h) in enumerate(tiers):
            p.add(box(w * k, h + .02, z - i * .035 + .02, x, y + h / 2, -.02), N, A, .04, 1, noback=True)
            n = max(1, round(w * k / .5))
            for j in range(n):
                cx = x - w * k / 2 + w * k * (j + .5) / n
                p.add(([(cx + a * .10, y + h / 2 + b * (h / 2 - .16), z - i * .035 + .022) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))], [(0, 1, 2, 3)]), "G_NickelShade", A, flat=True)
            y += h
        if spire:
            p.add(sweep([(x, y - .05, .05), (x, y + spire, .02)], [(-.11, -.05), (.11, -.05), (0, .15)], up=(0, 0, 1), scale=lambda t: 1 - .75 * t), N, A)
    tower(-7.15, 1.0, ((1, 1.6),), .17); tower(7.2, 1.05, ((1, 1.3),), .17)
    tower(-4.05, 1.0, ((1, 2.9), (.7, .5)), .17); tower(4.1, 1.05, ((1, 2.5),), .17); tower(.55, 1.05, ((1, 1.85),), .30); tower(-.62, 1.05, ((1, 1.35), (.6, .3)), .30)
    tower(-5.85, 1.5, ((1, 2.9), (.74, 1.0), (.44, .55)), .25, .85); tower(5.75, 1.55, ((1, 3.2), (.76, .9), (.5, .6), (.26, .35)), .25, .7)
    tower(-2.6, 1.5, ((1, 2.2), (.72, .6)), .33); tower(2.45, 1.5, ((1, 2.4), (.7, .5), (.4, .4)), .33, .55)
    p.add(box(15.4, .26, .30, 0, base - .1, -.02), N, A, .05, 1, noback=True)
    for i, (y, w) in enumerate(((-4.3, 6.2), (-4.95, 5.2), (-5.6, 3.7))):  # harbour water
        n = 26
        p.add(sweep([(-w + 2 * w * k / n, y + .13 * math.sin(k * 1.25 + i), 0) for k in range(n + 1)], [(-.16, -.03), (.16, -.03), (0, .19)], up=(0, 0, 1), scale=lambda t: .25 + .9 * math.sin(math.pi * t) ** .5), N, A)
    # tails
    B = T(0, 0, lo) @ RX(180)
    beads(B)
    p.text("ALL DEBTS", 1.95, S, B @ T(0, 0, -.03), .25, .05, .20, arc=6.95, sx=.95, bold=.03, noback=True, space=.3)
    p.text("FALL DUE", 1.95, S, B @ T(0, 0, -.03), .25, .05, .20, arc=6.95, inside=True, sx=.95, bold=.03, noback=True, space=.3)
    for s in (-1, 1):
        p.add(dome([(r * math.cos(a), r * math.sin(a)) for a, r in ((TAU * k / 10, (.75, .32)[k % 2]) for k in range(10))], .24, 2, c=(0, 0)), S, B @ RZ(s * 90) @ T(0, 7.85, 0))
    cy, rad, n = .35, 5.4, 45
    top = [(rad * math.cos(math.pi * k / n), cy + .1 + rad * .74 * math.sin(math.pi * k / n)) for k in range(n + 1)]
    low = [(-rad + 2 * rad * k / n, cy + .1 + .70 * abs(math.sin(5 * math.pi * k / n))) for k in range(1, n)]
    top[-1] = (-rad, cy + .1)
    p.add(dome(top + low, .32, 6, c=(0, cy + 1.45), power=.75), S, B)
    def lift(x, y): return .32 * max(0, 1 - ((x / rad) ** 2 + ((y - cy - 1.45) / (2.65 if y > cy + 1.45 else 1.4)) ** 2)) ** .5 + .025
    for k in range(6):  # ribs, following the canopy
        x = -rad + 2 * rad * k / 5
        q = [(x * math.sin(math.pi / 2 * i / 8), cy + .12 + rad * .74 * math.cos(math.pi / 2 * i / 8)) for i in range(9)]
        p.add(sweep([(a, b, lift(a, b)) for a, b in q], [(-.11, -.07), (.11, -.07), (0, .05)], up=(0, 0, 1)), D, B)
    p.add(sweep([(0, 4.2, .1), (0, 5.1, .06)], [(-.16, -.1), (.16, -.1), (0, .14)], up=(0, 0, 1), scale=lambda t: 1 - .5 * t), S, B)
    p.add(sweep(cr([(0, .9, .06), (0, -1.5, .06), (0, -4.0, .06), (.35, -4.85, .06), (1.1, -4.95, .06), (1.45, -4.25, .06)], 5), [(-.22, -.09), (.22, -.09), (.12, .14), (-.12, .14)], up=(0, 0, 1)), S, B)
    for x, y in ((-5.0, -1.3), (-2.3, -2.3), (-3.9, -3.9), (2.7, -1.5), (4.6, -2.7)):
        p.add(dome(drop(1.9, 18, 1.35, x, y), .30, 4, c=(x, y - .3), power=.8), S, B)
    return p.finish()


# ---------------------------------------------------------------- gadgets
def wingkey(p, M, s=1.0, mat="G_Brass", shaft=14):
    """Butterfly winding key on a square-ended shaft, turning about local Z with the bow at the top."""
    p.add(lathe(fil([(0, 0), (3.1, 0), (3.1, shaft - 1), (2.2, shaft), (2.2, shaft + 3), (0, shaft + 3)], .5, 2), 16), mat, M @ SC(s, s, s))
    o = fil([(-2.2, 0), (-5, 1), (-10, 0, 3), (-15.5, 3, 5), (-15.5, 13, 5), (-9, 15.5, 5), (-3, 9.5, 3), (0, 8.5, 2), (3, 9.5, 3), (9, 15.5, 5), (15.5, 13, 5), (15.5, 3, 5), (10, 0, 3), (5, 1), (2.2, 0)], .8, 3)
    hole = lambda q: [(q * 9.6 + x, y) for x, y in fil([(-3.2, 4.2), (3.4, 4.6), (3.0, 10.6), (-2.6, 9.4)], 2.4, 2)]
    p.add(ext(o, 1.7, -.85, [hole(-1), hole(1)]), mat, M @ SC(s, s, s) @ T(0, 0, shaft - .5) @ RX(90), .38, 2)


def tripwire():
    """Reel of piano wire on a twisted iron stake, with a crank, a porcelain guide and a snap hook."""
    p = Prop("SM_Gadget_Tripwire")
    cz = 146
    R = []
    for z in [0, 6, 14, 24, 36] + [40 + 70 * k / 30 for k in range(31)] + [130, 232]:  # stake: point, twisted shank, square head
        w = .7 + 4.3 * min(1, z / 62) ** .85
        a = math.radians(45 + 540 * max(0, min(1, (z - 40) / 70)))
        R.append([(w * 1.414 * math.cos(a + TAU * i / 4), 17 + w * 1.414 * math.sin(a + TAU * i / 4), z) for i in range(4)])
    p.add(loft(R), "G_Forged", sharp=50)
    p.add(lathe(fil([(0, 0), (8, 0), (10.5, 4), (11, 9), (8.5, 12.5), (0, 13.2)], 2, 3), 20), "G_Forged", T(0, 17, 224))
    p.add(ext(rect(22, 30, 7), 11, -5.5), "G_Forged", T(0, 17, cz) @ RX(90), 1.2, 2, "G_Steel")
    Q = T(0, 0, cz) @ RX(90)  # local z runs toward the viewer (-Y)
    holes = [circ(5.2, 12, 21 * math.cos(TAU * k / 6), 21 * math.sin(TAU * k / 6)) for k in range(6)]
    for z in (-7.5, 14.5):  # pressed reel cheeks with rolled rims
        p.add(ext(circ(32, 40), 1.4, z, holes), "G_Black", Q)
        p.add(torus(32, 1.6, 40, 6, z + .7), "G_BluedWorn", Q)
        for h in range(6 if z > 0 else 0):
            p.add(torus(5.4, .75, 14, 5), "G_BluedWorn", Q @ T(21 * math.cos(TAU * h / 6), 21 * math.sin(TAU * h / 6), z + 1.4))
    prof = [(9, -6.2)]
    for k in range(17):  # wound wire
        z = -5.6 + k * 1.2
        prof += [(25.2 + (.5 if k % 6 == 3 else 0), z - .6), (26.0 + (.5 if k % 6 == 3 else 0), z)]
    p.add(lathe(prof + [(25.2, 14.2), (9, 14.6)], 32), "G_Steel", Q, sharp=75)
    p.add(lathe(fil([(0, 14), (11, 14), (11, 16.5), (8, 18), (6, 18), (6, 22), (0, 22)], .6, 2), 28), "G_Brass", Q)
    p.add(gear(20, 11.2, 13.4, 2.4), "G_Brass", T(0, 10.6, cz) @ RX(90))  # ratchet at the back
    p.add(ext(fil([(-3, -3), (3, -3), (4, 6), (1.2, 13), (-1.2, 13), (-4, 6)], 1.5, 2), 2, 0), "G_Steel", T(14, 10.8, cz + 13) @ RX(90) @ RZ(38), .3)
    p.add(box(21, 3, 6, 6, 11, cz + 11), "G_Forged", None, .5); p.screw(2.3, T(14, 8.8, cz + 13) @ RX(90))
    # crank with a signal-red turned knob
    C = Q @ T(0, 0, 19.2) @ RZ(-52)
    p.add(ext(fil([(-6.5, -6, 5), (-6.5, 6, 5), (4, 6, 2), (30, 4.2, 3), (35, 4.2, 4), (35, -4.2, 4), (30, -4.2, 3), (4, -6, 2)], 3, 4), 2.6), "G_Steel", C, .5, 2)
    p.nut(5.2, 3.2, C @ T(0, 0, 2.6), "G_Brass", 1.8)
    p.add(lathe([(0, 0), (3.6, 0), (3.6, 1.6), (0, 1.6)], 16), "G_Brass", C @ T(30.5, 0, 2.6))
    p.add(lathe(fil([(0, 0), (3.6, 0), (3.4, 4), (5.6, 11), (5.2, 17), (2.6, 19.5), (0, 19.8)], 1.6, 2), 16), "G_Red", C @ T(30.5, 0, 4.2))
    p.rivet(1.5, C @ T(30.5, 0, 23.9))
    # guide arm: porcelain eye that the wire runs through
    p.add(sweep(cr([(0, 17, 206), (14, 14, 208), (32, 4, 205), (40, -4, 200)], 5), 2.4, 8), "G_Steel")
    p.add(lathe(fil([(5.2, -3.4), (6.6, -4.2), (7.4, -1.6), (6.5, 0), (7.4, 1.6), (6.6, 4.2), (5.2, 3.4), (2.6, 1.8), (2.6, -1.8)], .5, 2), 20, True), "G_White", T(43, -4, 193) @ RY(70))
    p.add(torus(7.0, 1.0, 20, 6), "G_Steel", T(43, -4, 193) @ RY(70))
    wire = cr([(-26.2, -7, cz + 2), (-23, -7, cz + 14), (-8, -6.5, cz + 26.6), (18, -5, cz + 38), (43, -4, 193), (53, -4, 189), (57.5, -4, 176), (58, -4, 150)], 7)
    p.add(sweep(wire, .55, 6), "G_Steel")
    p.add(helix(1.15, .5, 5.5, 1.1, 5, 9, 146), "G_Steel", T(58, -4, 0))
    H = T(58, -4, 0)  # swivel and snap hook
    p.add(torus(3.8, 1.1, 18, 7), "G_Brass", H @ T(0, 0, 142.6) @ RX(90))
    p.add(lathe(fil([(0, 0), (2.4, 0), (4.2, 2), (4.2, 6), (2.6, 8.5), (0, 8.5)], .7, 2), 16), "G_Brass", H @ T(0, 0, 131))
    p.add(sweep(cr([(0, 0, 132), (0, 0, 124), (4, 0, 116), (7.2, 0, 106), (5, 0, 96.5), (-2, 0, 93), (-8.4, 0, 97), (-9.2, 0, 104), (-7.6, 0, 109)], 5), [(1.7 * math.cos(TAU * k / 8), 2.5 * math.sin(TAU * k / 8)) for k in range(8)], up=(0, 1, 0), scale=lambda t: 1.15 - .5 * t ** 3), "G_Steel", H)
    p.add(sweep([(-.4, 0, 122.5), (-5.4, 0, 113), (-8.3, 0, 106.5)], [(-.5, -1.7), (.5, -1.7), (.5, 1.7), (-.5, 1.7)], up=(0, 1, 0)), "G_Brass", H, .2, 1)
    p.rivet(1.6, H @ T(.6, -2.6, 121.5) @ RX(90)); p.rivet(1.6, H @ T(.6, 2.6, 121.5) @ RX(-90))
    return p.finish()


def noisemaker():
    """Clockwork bell: a skeleton movement between brass plates, timer dial, wing key, hammer and gong."""
    p = Prop("SM_Gadget_NoiseMaker")
    p.add(ext(rect(88, 54, 9, 5), 7), "G_Slate", T(0, 0, 3), 1.8, 3, "G_BluedWorn")
    for x in (-1, 1):
        for y in (-1, 1):
            p.foot(6, 3.4, T(x * 34, y * 18, 0))
            p.screw(2.6, T(x * 36.5, y * 20, 10), "G_Brass")
    out = fil([(-32, 0), (32, 0), (32, 44, 14), (18, 62, 10), (-18, 62, 10), (-32, 44, 14)], 2, 6)
    fr = [circ(11.5, 20, 14.5, 18), circ(8.5, 16, -17, 44), fil([(-27, 6), (-4, 6), (-4, 9), (-16, 12), (-27, 22)], 2, 3)]
    for y, hs, m in ((-14, fr, "G_Brass"), (15.6, [circ(12, 20, 13, 20), circ(12, 20, -14, 20), circ(9, 16, 0, 45)], "G_Brass")):
        p.add(ext(out, 1.7, 0, hs), m, T(0, y, 10) @ RX(90), .35, 2)
        p.add(ext(fil([(-30, 0), (30, 0), (30, 7), (-30, 7)], 1.5, 2), 1.8), "G_BrassOld", T(0, y - 1.7 if y < 0 else y + 1.8, 10) @ RX(90), .4, 1)
        for x in (-24, 24):
            p.screw(2.2, T(x, y - 3.5 if y < 0 else y + 1.8, 13.6) @ RX(90 if y < 0 else -90))
    for x, z in ((-27, 40), (27, 40), (-14, 67), (14, 67)):  # pillars and their screws
        p.add(lathe(fil([(0, 0), (3.4, 0), (3.4, 3), (2.2, 5), (2.2, 23), (3.4, 25), (3.4, 28), (0, 28)], 0), 12), "G_Brass", T(x, -14, z) @ RX(-90))
        p.screw(2.3, T(x, -15.7, z) @ RX(90)); p.rivet(2.3, T(x, 15.7, z) @ RX(-90))
    def wheel(x, z, r, teeth, y, h=1.8, mat="G_Brass", spokes=5):
        hs = []
        if r > 9:
            for k in range(spokes):
                a0, a1, i, o = 360 * k / spokes + 12, 360 * (k + 1) / spokes - 12, r * .34, r * .74
                hs.append(circ(o, 4, 0, 0, a0, a1) + circ(i, 3, 0, 0, a1 - 6, a0 + 6))
        G = T(x, y, z) @ RX(90)
        p.add(gear(teeth, r - 1.3, r + .5, h, hs), mat, G)
        p.add(lathe([(0, -2.5), (2.6, -2.5), (2.6, h + 2.5), (0, h + 2.5)], 12), "G_Steel", G)
        p.add(lathe([(0, -30), (1.1, -30), (1.1, 30), (0, 30)], 8), "G_Steel", T(x, .8, z) @ RX(90) @ SC(1, 1, .5))
    wheel(-13, 31, 15.5, 36, 6, 2.2)
    p.add(lathe(fil([(0, 0), (13.6, 0), (13.6, 11), (12.4, 12), (0, 12)], .6, 2), 32), "G_BrassOld", T(-13, 5, 31) @ RX(90))
    wheel(14, 29, 12.4, 30, -5); wheel(-17, 54, 9.6, 24, -7, 1.6, "G_Brass", 4); wheel(1.5, 47, 7, 20, 1)
    for x, z in ((14, 29), (-17, 54), (1.5, 47)):  # pivots in jewelled bushes, back plate
        p.add(lathe(fil([(0, 0), (2.6, 0), (2.2, 1), (0, 1.1)], .3, 1), 14), "G_Steel", T(x, 15.6, z) @ RX(-90))
    # timer dial
    d = T(9, -15.7, 56.5) @ RX(90)
    p.add(lathe(fil([(0, 0), (14, 0), (14.6, 1.4), (13.6, 2.6), (12.6, 2.6), (12.4, 1.6), (0, 1.6)], .3, 2), 40), "G_Steel", d)
    p.add(lathe([(0, 1.5), (12.3, 1.5), (12.3, 1.9), (0, 1.95)], 36), "G_White", d)
    for k in range(12):
        l = 3 if k % 3 == 0 else 1.8
        p.add(box(.9 if k % 3 == 0 else .5, l, .08, 0, 11.4 - l / 2, 1.93), "G_Ink", d @ RZ(30 * k))
    for i, t in enumerate(("0", "15", "30", "45")):
        a = math.radians(90 - 90 * i)
        p.text(t, 3.0, "G_Ink", d @ T(6.4 * math.cos(a), 6.4 * math.sin(a) - 1.1, 1.9), .12, ink=True)
    p.add(ext([(-.9, -3), (.9, -3), (.5, 8.6), (0, 10), (-.5, 8.6)], .5), "G_Red", d @ T(0, 0, 2.3) @ RZ(-58)); p.add(lathe(fil([(0, 1.8), (1.8, 1.8), (1.8, 3.6), (0, 3.9)], .4, 2), 14), "G_Brass", d)
    wingkey(p, T(-13, -14, 31) @ RX(90) @ RZ(24), .92, "G_Steel", 15)
    # gong, post and hammer
    p.add(lathe(fil([(0, 0), (6, 0), (6, 3), (3.4, 5), (3.4, 20), (0, 20)], .6, 2), 18), "G_Steel", T(0, 0, 72))
    p.add(box(12, 34, 3, 0, .8, 70.5), "G_BrassOld", None, .6)
    g = [(33, 0), (34.2, .8), (33.6, 2.4), (32.2, 4), (31, 9), (27.5, 15.5), (21, 20.6), (12, 23.6), (4, 24.2)]
    p.add(lathe(g + [(r - 1.5, z - 1.2) for r, z in g[:0:-1]] + [(31.8, 0)], 56, True), "G_Brass", T(0, 0, 79), sharp=60)
    for r, z in ((29.9, 11.6), (17.2, 22.2)): p.add(torus(r, .55, 48, 6), "G_BrassOld", T(0, 0, 79 + z))
    p.add(lathe(fil([(0, 0), (6.4, 0), (6.4, 1.4), (4.4, 2.2), (5, 6), (3.4, 9), (0, 10.4)], .8, 3), 20), "G_Steel", T(0, 0, 102.6))
    p.add(sweep(cr([(27, .8, 47), (35, .8, 52), (41.5, .8, 62), (42.5, .8, 74), (40.6, .8, 82)], 5), [(-.8, -1.8), (.8, -1.8), (.8, 1.8), (-.8, 1.8)], up=(0, 1, 0)), "G_Steel", None, .25, 1)
    p.add(lathe([(0, -13.5), (2.2, -13.5), (2.2, 13.5), (0, 13.5)], 12), "G_Steel", T(27, .8, 47) @ RX(90))
    p.add(lathe(fil([(0, -5.2), (4.2, -5.2), (5, -2), (5, 2), (4.2, 5.2), (0, 5.2)], 1.2, 3), 20), "G_Steel", T(40.4, .8, 83.5) @ RY(90))
    return p.finish()


def smoke():
    """Painted sheet-steel smoke canister: rolled seams, amber band, stencil, safety lever and pull ring."""
    p = Prop("SM_Gadget_Smoke")
    r = 30
    p.add(lathe(fil([(0, 2.4), (r - 4, 2.4), (r - 3, 0), (r + .9, 0), (r + 1.2, 2), (r, 4), (r, 14), (r - .9, 15.4), (r, 16.8), (r, 104), (r - .9, 105.4), (r, 106.8), (r, 117), (r - 1, 120), (r - 3, 121.5), (0, 121.5)], .7, 2), -56), "G_Slate", sharp=50)
    for z, k in ((1.7, 1), (119.6, 1)): p.add(torus(-r - .2, 1.7, 56, 6, z), "G_BluedWorn")
    band = [(r - .2, 27), (r + .12, 27.1), (r + .12, 39.9), (r - .2, 40)]
    p.add(lathe(band, 56, True), "G_Amber"); p.add(lathe([(r - .2, 43), (r + .12, 43.1), (r + .12, 45.4), (r - .2, 45.5)], 56, True), "G_Amber")
    p.text("SMOKE", 19, "G_White", T(0, 0, 77), .16, gap=.14, ink=True, cyl=r, bold=.05, sx=.86)
    p.text("PORT SORROW FIRE DEPT", 4.4, "G_White", T(0, 0, 69), .16, gap=.12, ink=True, cyl=r, res=1)
    p.text("LOT 17   HOLD AWAY FROM FACE", 3.6, "G_White", T(0, 0, 52.5), .16, gap=.12, ink=True, cyl=r, res=1)
    p.text("NR 4", 9, "G_Ink", T(0, 0, 30.2), .22, gap=.14, ink=True, cyl=r, bold=.04)
    for z in (62, 64.4): p.add(wrap(([(-27, 0, .16), (27, 0, .16), (27, .5, .16), (-27, .5, .16)], [(0, 1, 2, 3)]), r), "G_White", T(0, 0, z), flat=True)
    p.add(ext(rect(4.2, 88, 1.6), 1.1), "G_Slate", RZ(180) @ T(0, -r + .3, 60) @ RX(90), .5, 2, "G_BluedWorn")  # soldered side seam
    top = 121.5
    p.add(lathe(fil([(25.5, top - 1), (25.5, top + 1.6), (22.8, top + 1.6), (21, top + .3), (21, top - 1)], .6, 2), 48, True), "G_Slate")
    for k in range(6):  # vents, sealed with waxed paper discs
        a = math.radians(30 + 60 * k)
        M = T(16.6 * math.cos(a), 16.6 * math.sin(a), top)
        p.add(torus(3.5, .6, 18, 6, .1), "G_BluedWorn", M); p.add(lathe([(0, -.4), (3.4, -.4), (3.4, .22), (0, .3)], 18), "G_Red", M)
    F = T(0, 0, top)
    p.add(lathe(fil([(0, -.5), (12, -.5), (12, 2), (9.5, 3.4), (9.5, 5), (0, 5)], .5, 2), 32), "G_Steel", F)
    p.add(lathe([(0, 4.6)] + [q for k in range(5) for q in ((8.3, 5 + k * 1.1), (7.5, 5.55 + k * 1.1))] + [(8.3, 10.5), (0, 10.5)], 24), "G_Steel", F, sharp=30)
    p.add(ext(circ(10.4, 6), 6), "G_Brass", F @ T(0, 0, 10.2), .7, 2)
    p.add(ext(fil([(-7, 0), (7, 0), (7, 13, 3), (3.5, 17, 3), (-7, 17, 2)], .5, 3), 13, -6.5), "G_SteelDark", F @ T(0, 0, 15.8) @ RX(90), .9, 2, "G_Steel")
    # lever: bent strip over the head and down the side (+X)
    path = [(x, 0, z) for x, z in fil([(-7.4, 33.6), (2, 34.6), (11, 33.4, 6), (18, 22, 9), (35.2, 7, 13), (35.6, -28, 8), (32.6, -58)], 4, 6, False)]
    p.add(sweep(path, [(-.8, -6.2), (.8, -6.2), (.8, 6.2), (-.8, 6.2)], up=(0, 1, 0), scale=None), "G_Steel", F, .35, 1)
    p.add(sweep(path[2:-1], [(-.6, -1.6), (.55, -1.4), (.55, 1.4), (-.6, 1.6)], up=(0, 1, 0)), "G_Steel", F @ T(.9, 0, .7), .3, 1)
    p.add(lathe([(0, -9), (1.7, -9), (1.7, 9), (0, 9)], 12), "G_Steel", F @ T(-3.6, 0, 29.4) @ RX(90)); p.rivet(2.3, F @ T(-3.6, -9, 29.4) @ RX(90)); p.rivet(2.3, F @ T(-3.6, 9, 29.4) @ RX(-90))
    # split pin and pull ring
    p.add(lathe([(0, -13), (1.0, -13), (1.0, 11), (0, 11)], 10), "G_Steel", F @ T(3.4, 0, 21.5) @ RX(90))
    for s in (-1, 1): p.add(sweep([(3.4, 10.5, 21.5), (3.4 + s * 1.4, 13.4, 21.5), (3.4 + s * 3.4, 15.4, 21.4)], .75, 6), "G_Steel", F)
    p.add(torus(2.3, .85, 16, 7), "G_Steel", F @ T(3.4, -14.2, 21.5) @ RY(90))
    ringR = 13.5  # leans outward, resting toward the lid's rim
    p.add(torus(ringR, 1.35, 44, 8), "G_Red", F @ T(3.4, -14.4, 20.6) @ RZ(9) @ RX(40) @ T(0, -ringR + 1.1, 0))
    return p.finish()


def decoy():
    """Wind-up tin penguin in evening dress and a fedora: litho-printed halves, tab seams, wing key in the back."""
    p = Prop("SM_Gadget_Decoy")
    # body profile: height -> half width, half depth
    prof = [(9, 13, 12), (11, 20, 18.5), (16, 25.5, 23.5), (26, 29, 26.5), (38, 28.5, 26), (50, 25, 23), (59, 20.5, 19.5), (65, 18.5, 18), (71, 19, 18.5), (79, 19.6, 19), (87, 18, 17.6), (93, 13.5, 13.4), (96, 8, 8)]
    P = cr(prof, 2)
    def at(z, a, off=0):
        z = max(P[0][0], min(P[-1][0], z))
        i = next((i for i in range(len(P) - 1) if P[i + 1][0] >= z), len(P) - 2)
        t = (z - P[i][0]) / max(1e-6, P[i + 1][0] - P[i][0])
        q = P[i].lerp(P[i + 1], t)
        return V(((q[1] + off) * math.sin(a), -(q[2] + off) * math.cos(a), z))
    n = 38
    p.add(loft([[at(q[0], TAU * k / n) for k in range(n)] for q in P]), "G_Black")
    def patch(fn, z0, z1, mat, off, rows=14, cols=12, c=0):
        """Printed panel: fn(z) gives its half angle."""
        g = [[at(z0 + (z1 - z0) * i / rows, c + fn((i / rows)) * (2 * j / cols - 1), off) for j in range(cols + 1)] for i in range(rows + 1)]
        v = [q for r in g for q in r]
        p.add((v, [(i * (cols + 1) + j, i * (cols + 1) + j + 1, (i + 1) * (cols + 1) + j + 1, (i + 1) * (cols + 1) + j) for i in range(rows) for j in range(cols)]), mat, flat=True)
    patch(lambda t: .98 * max(.02, math.sin(math.pi * min(1, .05 + t * .80))) ** .55, 15.5, 61, "G_White", .42)
    for s in (-1, 1):  # white cheeks meeting the beak
        patch(lambda t: .56 * max(.0, math.sin(math.pi * t)) ** .6, 68, 88, "G_White", .24, 16, 8, s * .50)
        E = at(79.2, s * .50, .3); nrm = V((math.sin(s * .50), -math.cos(s * .50), .06))
        M = aim(E, E + nrm)
        p.add(lathe(fil([(0, -.4), (4.6, -.4), (4.6, .5), (3.6, 1.0), (0, 1.1)], .3, 2), 24), "G_Amber", M)
        p.add(ball(3.2, 18, 8, .5), "G_Black", M @ T(0, 0, .75)); p.add(ball(.8, 8, 4, .6), "G_White", M @ T(-1.0, 1.1, 2.0))
        lid = [(4.9 * math.cos(math.radians(a)), 4.9 * math.sin(math.radians(a))) for a in range(12, 169, 12)]
        p.add(dome(lid, 2.7, 4, 0, (0, 2.2)), "G_Black", M @ RZ(s * 8))
    for z in (27, 35.5, 44):  # shirt studs
        q = at(z, 0, .2); p.rivet(1.7, aim(q, q + V((0, -1, 0))), "G_Brass", 14)
    # beak, two halves
    for m, z, l, h in (("G_Amber", 76, 15, 5.0), ("G_Amber", 72.6, 11.5, 3.0)):
        R = []
        for i in range(8):
            t = i / 7
            w = 7.2 * (1 - t ** 1.7) + .5
            R.append([(w * math.cos(TAU * k / 14), -15.5 - l * t, z - t * t * 3 + (h * (1 - t ** 1.6) + .45) * (math.sin(TAU * k / 14) if math.sin(TAU * k / 14) * (1 if h > 4 else -1) > 0 else .12 * math.sin(TAU * k / 14))) for k in range(14)])
        p.add(loft(R), m, sharp=65)
    # bow tie
    kz = at(63.5, 0, .5)
    for s in (-1, 1):
        o = fil([(0, -2.2), (0, 2.2), (6, 5.4, 2), (14.5, 7.4, 2.5), (13.2, 0, 3), (14.5, -7.4, 2.5), (6, -5.4, 2)], .6, 3)
        p.add(dome(o, 2.4, 4, 0, (8.5, 0), 1.2), "G_Red", T(kz.x, kz.y - 2.2, kz.z) @ RZ(s * -17) @ RX(86) @ SC(s, 1, 1))
        p.add(sweep([(2, 0, 2.2), (6, .5, 2.65), (10, 1.6, 2.2)], .35, 5), "G_RedDeep", T(kz.x, kz.y - 2.2, kz.z) @ RZ(s * -17) @ RX(86) @ SC(s, 1, 1))
    p.add(dome(rect(6, 6.6, 1.8, 3), 2.2, 4), "G_Red", T(kz.x, kz.y - 3.2, kz.z) @ RX(88))
    # tin seam down both sides with folded tabs
    for s in (-1, 1):
        p.add(sweep([at(z, s * math.pi / 2, .1) for z in [11 + 81 * k / 18 for k in range(19)]], [(-.75, -.5), (.75, -.5), (.75, .55), (-.75, .55)], up=(0, 1, 0)), "G_BluedWorn", None, .2, 1)
        # flippers: bent sheet riveted at the shoulder
        rows = []
        for i in range(13):
            t = i / 12
            w = (4.6 + 5.4 * math.sin(math.pi * min(1, t * 1.12 + .12)) ** .8) * (1 - .82 * max(0, (t - .72) / .28) ** 2)
            c = V((s * (22.5 + 13 * t ** .85 + 5 * t ** 4), -1.5 - 5 * t, 57 - 34 * t))
            nx = V((s * .93, 0, .36)).normalized()
            rows.append([c + V((0, w * u, 0)) + nx * (d + 1.0 - 1.6 * u * u) for u, d in ((-1, 0), (-.5, .15), (0, .2), (.5, .15), (1, 0), (1, -.9), (.5, -.9), (0, -.9), (-.5, -.9), (-1, -.9))])
        p.add(loft([r if s > 0 else r[::-1] for r in rows]), "G_Black", None, .22, 1, "G_BluedWorn", sharp=50, limit=55)
        p.rivet(2.4, T(s * 25.4, -1.8, 53.5) @ RY(s * 68), "G_Brass", 16)
        # webbed feet: domed tin with pressed toes
        fo = fil([(-7, 13, 6), (7, 13, 6), (9.5, -4, 4), (16, -21, 4), (9.5, -23.5, 4), (6.8, -20.5, 1.5), (3.8, -26.5, 4), (-3.8, -26.5, 4), (-6.8, -20.5, 1.5), (-9.5, -23.5, 4), (-16, -21, 4), (-9.5, -4, 4)], 3, 2)
        G = T(s * 14, -4, 0) @ RZ(s * 13)
        p.add(ext(fo, 2.2), "G_Amber", G, .5, 1); p.add(dome(fo, 6.5, 5, 2.1, (0, 4), 1.25), "G_Amber", G @ SC(.93, .93, 1))
        for q, (tx, ty) in enumerate(((-12.2, -20), (0, -23.5), (12.2, -20))):
            p.add(sweep([(tx * .12, 1, 8.0), (tx * .45, ty * .42, 6.9), (tx * .78, ty * .76, 4.6), (tx * .92, ty * .93, 2.8)], .9, 6), "G_Amber", G)
    # fedora
    H = T(0, 1.6, 90.2) @ RX(-3) @ RZ(4)
    br = []
    for r, dz in ((15.5, 1.2), (20, .4), (25, .3), (28.2, 1.0), (28.6, 1.5), (28.2, 1.9), (25, 1.3), (20, 1.5), (15.5, 2.6)):
        br.append([((r * .96) * math.cos(TAU * k / 40), (r * 1.06) * math.sin(TAU * k / 40), dz + (max(0, r - 17) / 11.5) * (3.4 * abs(math.cos(TAU * k / 40)) ** 2.2 - 1.6 * max(0, -math.sin(TAU * k / 40)) ** 2 + 1.2 * max(0, math.sin(TAU * k / 40)) ** 2)) for k in range(40)])
    p.add(loft(br, False, True), "G_Slate", H)
    cw = []
    for i, (z, k) in enumerate(((1, 1.0), (6, .985), (11, .95), (15, .90), (18, .82), (19.6, .70), (20, .52), (19.4, .30), (19, .1))):
        ring_ = []
        for j in range(40):
            a = TAU * j / 40
            x, y = 16.6 * k * math.cos(a), 18.6 * k * math.sin(a)
            pinch = 1 - .20 * max(0, -math.sin(a)) ** 1.5 * abs(math.cos(a)) * 2 * min(1, z / 15)
            dent = 4.2 * math.exp(-(x / 4.6) ** 2) * max(0, (z - 12) / 8)
            ring_.append((x * pinch, y, z - dent + (y * -.05)))
        cw.append(ring_)
    p.add(loft(cw), "G_Slate", H)
    p.add(loft([[(16.6 * k * math.cos(TAU * j / 40), 18.6 * k * math.sin(TAU * j / 40), z) for j in range(40)] for k, z in ((1.0, 2.0), (1.03, 2.3), (1.022, 7.0), (.985, 7.3))], False), "G_Red", H, sharp=70)
    p.add(ext(rect(6.5, 6, 1.4), 1.3), "G_Red", H @ T(17.2, 0, 4.7) @ RY(90) @ RZ(90), .4, 2)
    # winding key
    q = at(40, math.pi)
    p.add(lathe(fil([(0, -1), (7.5, -1), (7.5, .8), (5, 1.8), (0, 1.8)], .5, 2), 24), "G_Brass", aim(q, q + V((0, 1, 0))))
    wingkey(p, T(q.x, q.y, q.z) @ RX(-90) @ RZ(18), 1.12, "G_Brass", 15)
    # clockwork pan underneath
    p.add(lathe(fil([(0, 0), (14, 0), (14, 6), (0, 6)], 1, 2), 28), "G_SteelDark", T(0, 1, 4.6))
    return p.finish()


def cable(p, pts, r, mat, k=7, braid=None, n=8):
    """Cloth-covered flex: a tube with a tracer thread wound round it."""
    path = cr(pts, k)
    p.add(sweep(path, r, n), mat)
    if braid:
        # resample evenly, then run one thread around the tube
        L, out, step = 0, [], r * 1.15
        for a, b in zip(path, path[1:]):
            d = (b - a).length
            while L < d:
                out.append(a.lerp(b, L / d)); L += step
            L -= d
        N, hel = None, []
        for i, q in enumerate(out):
            t = (out[min(i + 1, len(out) - 1)] - out[max(0, i - 1)]).normalized()
            N = N if N is not None else (V((0, 0, 1)) if abs(t.z) < .9 else V((1, 0, 0))).cross(t)
            N = (N - t * N.dot(t)).normalized()
            hel.append(q + (N * math.cos(i * .95) + t.cross(N) * math.sin(i * .95)) * r * .97)
        p.add(sweep(hel, r * .25, 3), braid)
    return path


def magnet():
    """Horseshoe magnet with two field coils, dry cell and push switch, strapped to a beech carrying board."""
    p = Prop("SM_Gadget_Magnet")
    p.add(ext(rect(92, 158, 9, 5), 11), "G_Beech", T(0, 22, 2.5), 2.2, 3, "G_Beech")
    for x in (-1, 1):
        for y in (-44, 88): p.foot(6.6, 2.8, T(x * 35, y, 0))
    top, mz = 13.5, 27.5
    # the magnet: red body, bare ground poles, opening toward the viewer (-Y)
    gx, bend = 24.5, -8
    path = [(-gx, -80, 0), (-gx, -60, 0), (-gx, -34, 0)] + [(-gx * math.cos(math.pi * k / 16), bend + gx * math.sin(math.pi * k / 16), 0) for k in range(17)] + [(gx, -34, 0), (gx, -60, 0), (gx, -80, 0)]
    p.add(sweep(path, fil([(-8, -10), (8, -10), (8, 10), (-8, 10)], 1.6, 3), up=(0, 0, 1)), "G_Red", T(0, 0, mz), sharp=60)
    for s in (-1, 1):
        p.add(box(15.4, 21, 19.4, 0, 0, -9.7), "G_Steel", T(s * gx, -88, mz), 1.1, 2)
        p.add(box(17.0, 1.6, 21, 0, 0, -10.5), "G_BluedWorn", T(s * gx, -78.6, mz), .4, 1)
        p.text("NS"[s > 0], 10, "G_White", T(s * gx, -73, mz + 10.05), .12, ink=True, bold=.05)
        # coil bobbin: fibre cheeks and layered copper turns
        for y in (-58, -24):
            p.add(ext(rect(27, 27.5, 5, 4), 2.2, -1.1), "G_Bakelite", T(s * gx, y, mz) @ RX(90), .5, 1)
        sec = rect(24.2, 26, 6, 2)
        p.add(loft([[(a * q, -57 + y, b_ * q) for a, b_ in sec] for k in range(16) for q, y in ((.915, k * 2.04), (.99, k * 2.04 + .55), (.99, k * 2.04 + 1.45))]), "G_Copper", T(s * gx, 0, mz), sharp=80)
        p.add(ext(rect(20.6, 23, 5, 3), 32, 0), "G_BrassOld", T(s * gx, -25, mz) @ RX(90))
        p.add(box(9, 23.5, .5, 0, 0, 0), "G_Paper", T(s * gx, -41, mz + 13.4))
    # brass saddle over the bend
    p.add(sweep([(q[0], 0, q[1]) for q in fil([(-46, 1), (-37, 1, 2), (-36, 25.6, 4), (36, 25.6, 4), (37, 1, 2), (46, 1)], 3, 4, False)], [(-.9, -7), (.9, -7), (.9, 7), (-.9, 7)], up=(0, 1, 0)), "G_Brass", T(0, 1, top), .4, 1)
    for s in (-1, 1): p.screw(3.2, T(s * 41.4, 1, top + 1.9), "G_Steel")
    # dry cell lying across the board
    B = T(0, 58, top + 21.6)
    p.add(lathe(fil([(0, -40), (20, -40), (20, 34), (0, 34)], 1.4, 3), 40), "G_Slate", B @ RY(90))
    p.add(lathe([(19.8, -36), (20.2, -35.9), (20.2, 26.9), (19.8, 27)], 40, True), "G_Paper", B @ RY(90))
    for a, b_ in ((-36.2, -29), (20, 27.2)): p.add(lathe([(20, a), (20.42, a + .1), (20.42, b_ - .1), (20, b_)], 40, True), "G_Red", B @ RY(90))
    def onbatt(s_, size, x, a, mat, **k):  # letters run along X, facing out of the cell
        p.text(s_, size, mat, B @ RX(a) @ T(x, 0, 20.36), .1, ink=True, **k)
    onbatt("NIGHT LINE", 5.7, 4, 57, "G_Ink", bold=.045, sx=.84); onbatt("DRY CELL", 4.6, 4, 35, "G_InkRed", bold=.03); onbatt("4 VOLTS", 3.8, 4, 78, "G_Ink")
    p.add(lathe(fil([(0, 33), (17.4, 33), (17.4, 35), (0, 35)], .5, 2), 36), "G_Bakelite", B @ RY(90))
    p.nut(5.2, 4, B @ RY(90) @ T(0, 0, 35), "G_Brass", 3, True); p.nut(4, 3.4, B @ RY(90) @ T(-10.5, 0, 35), "G_Brass", 3, True)
    p.add(box(80, 8, 9, 0, 0, 0), "G_Beech", T(0, 40.5, top), 2); p.add(box(80, 8, 9, 0, 0, 0), "G_Beech", T(0, 75.5, top), 2)
    # leather strap and buckle over the cell
    st = [(36.6, .8, 0), (27.5, .8, 0)] + [(21.3 * math.cos(a), 21.6 + 21.3 * math.sin(a), 0) for a in (math.radians(12 + 156 * k / 22) for k in range(23))] + [(-27.5, .8, 0), (-36.6, .8, 0)]
    p.add(sweep([(0, y, z) for y, z, _ in st], [(-.8, -6), (.8, -6), (.8, 6), (-.8, 6)], up=(1, 0, 0)), "G_Leather", T(-25, 58, top), .4, 1, "G_LeatherEdge", limit=50)
    for y in (-32.5, 32.5): p.rivet(2.4, T(-25, 58 + y, top + 1.6), "G_Brass", 16)
    p.add(sweep([(x, y, 0) for x, y in rect(18, 14, 3, 3)], 1.1, 8, True), "G_Brass", T(-25, 58, top + 21.6) @ RX(38) @ T(0, 0, 22.4))
    p.add(sweep([(0, -7, .3), (0, 0, 1.3), (0, 7.4, .9)], .85, 6), "G_Brass", T(-25, 58, top + 21.6) @ RX(38) @ T(0, 0, 22.4))
    # push switch on the board, and the cloth flex joining everything
    S = T(33, 26, top)
    p.add(lathe(fil([(0, 0), (10, 0), (10, 3), (7.5, 6.5), (5.2, 7), (0, 7)], 1, 3), 28), "G_Bakelite", S); p.add(lathe(fil([(0, 6), (4.2, 6), (4.2, 9.5), (3, 10.8), (0, 11)], .6, 2), 20), "G_Red", S)
    p.add(torus(5, .7, 24, 6, 7), "G_Brass", S)
    e = V(B @ V((38, 0, 0))); e2 = V(B @ V((38, 0, 10.5)))
    cable(p, [(37.5, 58, top + 21.6), (43.5, 56, top + 21), (44, 48, top + 10), (41, 38, top + 2.3), (36, 33, top + 2.3)], 1.5, "G_BraidDark", 7, "G_Amber")
    cable(p, [(31, 18, top + 3), (30, 13, top + 4), (37, 6, top + 14), (38.5, -10, top + 14), (34, -20, top + 20), (30, -26, mz + 9)], 1.5, "G_BraidDark", 7, "G_Amber")
    cable(p, [(37.5, 58, top + 32.1), (43, 52, top + 33), (36, 38, top + 39), (4, 28, top + 32), (-26, 22, top + 30), (-31, 0, top + 29), (-29, -22, mz + 11), (-26, -27, mz + 11.5)], 1.5, "G_BraidDark", 7, "G_Amber")
    # folding ring handle
    p.add(ext(rect(30, 12, 3, 3), 1.6), "G_Brass", T(0, 92.5, top), .4, 1)
    for s in (-1, 1): p.screw(2.1, T(s * 11, 92.5, top + 1.6)); p.add(torus(3.2, 1.1, 14, 6), "G_Brass", T(s * 5.5, 94.4, top + 3) @ RY(90))
    p.add(sweep([(x, y, 0) for x, y in fil([(-7, 0), (7, 0), (15, 5), (15, 21), (-15, 21), (-15, 5)], 5, 5)], 1.6, 8, True), "G_Steel", T(0, 94.2, top + 3.4) @ RX(-16))
    return p.finish()


def croc(p, M, boot):
    """Spring clip: two toothed jaws, coil and rubber sleeve. Jaws point along local +X, tail at the origin."""
    for s in (1, -1):
        J = M @ SC(1, 1, s) @ RY(-5.5)
        R = []
        for x, w, h, z in ((16, 4.6, 3.8, 1.6), (24, 4.8, 4.8, .9), (31, 4.3, 4.6, .4), (42, 3.0, 3.6, .15), (52, 1.9, 2.4, .1), (54, 1.4, 1.6, .2)):
            R.append([(x, y, z + h * q) for y, q in ((w, 0), (w, .62), (w * .66, 1), (-w * .66, 1), (-w, .62), (-w, 0), (-w + .8, 0), (-w * .5, .72), (w * .5, .72), (w - .8, 0))])
        p.add(loft(R), "G_Copper" if boot == "G_Red" else "G_Steel", J, .22, 1, sharp=35, limit=40)
        for k in range(8):  # teeth, alternating top and bottom
            x = 35 + k * 2.3
            w = 3.7 - (x - 35) * .115
            for y in (-w + .15, w - .95): p.add(loft([[(x - 1.05, y, .8), (x + 1.05, y, .8), (x + .1, y, -.75)], [(x - 1.05, y + .8, .8), (x + 1.05, y + .8, .8), (x + .1, y + .8, -.75)]]), "G_Steel", J)
    p.add(lathe([(0, -6.2), (1.5, -6.2), (1.5, 6.2), (0, 6.2)], 12), "G_Steel", M @ T(26, 0, 0) @ RX(90))
    for s in (-1, 1): p.rivet(2.1, M @ T(26, s * 5.2, 0) @ RX(-90 * s), "G_Brass")
    p.add(helix(2.5, .6, 5, 1.4, 5, 10, -3.5), "G_Steel", M @ T(26, 0, 0) @ RX(90))
    p.add(loft([[(x, w * math.cos(TAU * k / 20), h * math.sin(TAU * k / 20)) for k in range(20)] for x, w, h in ((-7, 1.6, 1.6), (-6.6, 3.0, 3.0), (-3, 3.4, 3.4), (-2.4, 2.9, 2.9), (-1.2, 2.9, 2.9), (-.6, 3.7, 3.7), (1, 3.8, 3.8), (1.6, 3.3, 3.3), (2.6, 3.3, 3.3), (3.2, 4.3, 4.4), (9, 5.8, 6.4), (16, 6.1, 7.5), (21, 5.9, 7.7), (22.6, 6.2, 8.1), (23.4, 5.9, 7.8), (23.2, 5.0, 6.8), (18, 4.8, 6.4))]), boot, M, sharp=60)


def fusejumper():
    """Jumper lead: cartridge fuse in brass clips on a bakelite block, cloth flex and two spring clips."""
    p = Prop("SM_Gadget_FuseJumper")
    K = T(0, -30, 0) @ RZ(-6)
    p.add(ext(rect(84, 34, 6, 4), 8), "G_Bakelite", K @ T(0, 0, 1.2), 1.6, 3)
    for x in (-1, 1):
        for y in (-1, 1): p.add(lathe([(0, 0), (3, 0), (3, 1.4), (0, 1.4)], 12), "G_Rubber", K @ T(x * 34, y * 11, 0))
    p.add(ext(rect(78, 28, 4, 3), .7), "G_Bakelite", K @ T(0, 0, 9.1), .3, 1)
    z = 21.0
    fz = K @ T(0, 0, z) @ RY(90)
    p.add(lathe([(0, -26), (6.3, -26), (6.3, 26), (0, 26)], 28), "G_White", fz)
    p.add(lathe([(6.2, -13.5), (6.42, -13.4), (6.42, 13.4), (6.2, 13.5)], 28, True), "G_Paper", fz)
    p.text("15 AMP", 4.6, "G_Red", K @ T(0, 0, z) @ RX(28) @ T(0, -1.6, 6.5), .1, ink=True, bold=.05)
    for y in (-3.4, 4.2): p.add(box(22, .5, .05, 0, y, 0), "G_Red", K @ T(0, 0, z) @ RX(28 + (18 if y > 0 else -18) * 1.6) @ T(0, -y, 6.42))
    for s in (-1, 1):
        p.add(lathe(fil([(0, 13), (7.0, 13), (7.0, 27), (5.4, 28.6), (0, 28.8)], .8, 3), 32), "G_Copper", fz @ (RX(180) if s < 0 else T()))
        p.add(torus(7.02, .35, 32, 5, 15.4), "G_BrassOld", fz @ (RX(180) if s < 0 else T()))
        # spring clip gripping the ferrule
        half = [(2.2, 10.9 - z)] + [(7.75 * math.cos(q), 7.75 * math.sin(q)) for q in [math.radians(-52 + 13 * k) for k in range(8)]] + [(7.6, 8.2), (9.6, 11.4)]
        pts = [(-x, y) for x, y in half[::-1]] + half
        p.add(sweep([(0, x, y) for x, y in pts], [(-.45, -4.2), (.45, -4.2), (.45, 4.2), (-.45, 4.2)], up=(1, 0, 0)), "G_Brass", K @ T(s * 20.5, 0, z), .2, 1)
        p.add(ext(rect(22, 11, 1.5, 2), 1.3), "G_Brass", K @ T(s * 27, 0, 9.7), .35, 1)
        p.add(lathe([(0, 0), (3.6, 0), (3.6, .5), (0, .5)], 18), "G_BrassOld", K @ T(s * 34, 0, 11)); p.nut(3.4, 3.2, K @ T(s * 34, 0, 11.5), "G_Brass", 2.2, True)
        p.add(torus(3.6, .9, 18, 6), "G_Copper", K @ T(s * 34, 0, 10.9 + .5))
    e = K @ V((38, 0, 11.5)); w = K @ V((-38, 0, 11.5))
    r = 2.0
    cable(p, [tuple(e), (47, -34.5, 10), (60, -31, 4), (74, -14, r), (70, 12, r), (48, 30, r), (14, 34, r), (-16, 22, r), (-22, 6, r + .4), (-4, -4, r), (22, 1, r), (36, 16, r + 1.2), (38, 30, r * 3 + .4), (34, 44, r), (40, 58, r), (56, 64, r + .6), (67, 62, 5.2), (76, 57.5, 7.2)], r, "G_BraidDark", 6, "G_Amber")
    croc(p, T(83, 54, 8.0) @ RZ(-24) @ RX(9) @ RY(1.5), "G_Red")
    cable(p, [tuple(w), (-47, -25, 10), (-60, -24, 4), (-76, -12, r), (-82, 10, r), (-70, 30, r), (-48, 36, r), (-34, 26, r), (-38, 11, r), (-54, 8, r), (-62, 20, r + 1.4), (-60, 33, r * 3 + .4), (-60, 46, r + .6), (-68, 57, 5.2), (-77, 61, 7.2)], r, "G_BraidDark", 6, "G_White")
    croc(p, T(-84, 63.5, 8.0) @ RZ(162) @ RX(-7) @ RY(1.5), "G_Rubber")
    return p.finish()


def sleepgas():
    """Scent atomiser put to other uses: cut-glass flask, brass spray head and a netted rubber bulb with a tassel."""
    p = Prop("SM_Gadget_SleepGas")
    def oct_(w, z, cut=.62): return [(x, y, z) for x, y in ((w * cut, -w), (w, -w * cut), (w, w * cut), (w * cut, w), (-w * cut, w), (-w, w * cut), (-w, -w * cut), (-w * cut, -w))]
    X = T(-24, 0, 0)
    p.add(loft([oct_(25, 0), oct_(27, 2), oct_(27, 7), oct_(24.5, 9.5)]), "G_GlassClear", X, .55, 1, "G_GlassEdge", sharp=20, limit=12)
    p.add(loft([oct_(24.4, 9), oct_(26, 12), oct_(26, 39)]), "G_GlassGas", X, .4, 1, "G_GlassEdge", sharp=20, limit=12)
    p.add(loft([oct_(26, 39.0), oct_(26, 48), oct_(20, 58), oct_(10.8, 63.4), oct_(10.2, 68)]), "G_GlassClear", X, .5, 1, "G_GlassEdge", sharp=20, limit=12)
    for s in (-1, 1):  # stepped glass fins at the sides
        for w, h, d in ((3.2, 40, 13), (6.0, 30, 9), (8.6, 20, 5.5)):
            p.add(box(w * 2, d * 2, h, 0, 0, 0), "G_GlassClear", X @ T(s * 25.5, 0, 1.0), .5, 1, "G_GlassEdge", sharp=20)
    # label
    L = X @ T(0, -26, 27) @ RX(90)
    p.add(ext(fil([(-13, -13), (13, -13), (13, 7), (8, 13), (-8, 13), (-13, 7)], 1.2, 2), .35), "G_Paper", L)
    o = fil([(-11.8, -11.8), (11.8, -11.8), (11.8, 6.6), (7.4, 11.8), (-7.4, 11.8), (-11.8, 6.6)], .8, 2)
    i_ = [(x * .955, y * .955) for x, y in o]
    p.add(ext(o, .06, .33, [i_]), "G_Ink", L)
    p.text("HUSH", 6.4, "G_Ink", L @ T(0, -4.6, .35), .1, ink=True, bold=.05); p.text("SWEET DREAMS", 2.2, "G_Red", L @ T(0, -8.9, .35), .1, ink=True, res=1, bold=.04)
    moon = [(3.7 * math.cos(math.radians(a)), 3.7 * math.sin(math.radians(a))) for a in range(60, 301, 16)] + [(1.75 + 3.25 * math.cos(math.radians(a)), 3.25 * math.sin(math.radians(a))) for a in range(276, 83, -16)]
    p.add(ext(moon, .1, .33), "G_Ink", L @ T(.6, 6, 0))
    for x, y in ((4.4, 7.4), (6.4, 4.4), (3.6, 4.6)): p.add(ext([(r * math.cos(TAU * k / 8), r * math.sin(TAU * k / 8)) for k, r in ((k, (.95, .3)[k % 2]) for k in range(8))], .1, .33), "G_Ink", L @ T(x, y, 0))
    # brass collar, pillar and spray head facing -Y
    C = X @ T(0, 0, 66)
    p.add(flute([(0, 0, 0), (12.6, 0, 0), (13.6, 1, 1), (13.6, 8, 1), (12.6, 9, 0), (0, 9, 0)], 36, .55, 3, [0, 1, 1]), "G_Brass", C, sharp=35)
    p.add(lathe(fil([(0, 9), (11, 9), (11, 10.8), (8, 12.6), (5.2, 14, 1), (4.6, 20), (6.4, 21.5), (6.4, 23), (0, 23)], .8, 3), 32), "G_Brass", C)
    N = C @ T(0, 0, 29)
    p.add(ball(8.4, 28, 14), "G_Brass", N)
    p.add(lathe(fil([(0, 0), (5.2, 0), (4.2, 9), (5.6, 10.5), (5.6, 12.5), (3.4, 14), (3.0, 19), (3.9, 20), (3.9, 23), (2.6, 24.4), (1.0, 24.4), (.9, 23), (0, 23)], .5, 2), 24), "G_Brass", N @ RX(90) @ T(0, 0, 5))
    p.add(lathe([(0, 23.2), (1.0, 23.2), (0, 23.4)], 10), "G_Void", N @ RX(90) @ T(0, 0, 5))
    p.add(lathe(fil([(0, 7), (3, 7), (2.2, 10), (3.6, 13), (2.2, 16), (0, 17)], .8, 3), 20), "G_Brass", N)
    # hose from the head's right side down to the bulb lying on the table
    p.add(lathe(fil([(0, 6), (4.6, 6), (4.6, 10), (3.2, 11), (3.2, 17), (0, 17)], .5, 2), 20), "G_Brass", N @ RY(90))
    hx = -24 + 14
    hose = cr([(hx, 0, 95), (hx + 10, 0, 95), (22, -1, 90), (35, -3, 70), (37, -5, 42), (38, -7, 34), (47, -10, 22.5), (58, -12, 20.5)], 7)
    p.add(sweep(hose, 2.9, 10), "G_RubberRed")
    for q in range(3, len(hose) - 4, 1):  # woven sleeve rings
        d = (hose[q + 1] - hose[q - 1]).normalized()
        if q % 3 == 0: p.add(torus(2.95, .34, 10, 3), "G_Thread", aim(hose[q], hose[q] + d))
    U = T(58, -12, 20.5) @ RZ(-12) @ RY(90)
    p.add(lathe(fil([(0, -6), (4.2, -6), (4.2, -3), (6.6, 0), (6.6, 3.5), (0, 3.5)], .6, 2), 24), "G_Brass", U)
    bl, br_, z0 = 60, 20.3, 1.5
    pr = [(max(4, br_ * math.sin(math.pi * (.045 + .91 * t)) ** .82), z0 + bl * t) for t in (k / 18 for k in range(19))]
    p.add(lathe([(0, z0)] + pr + [(0, z0 + bl)], 32), "G_RubberRed", U)
    def rad(z):
        for (r0, a), (r1, b_) in zip(pr, pr[1:]):
            if a <= z <= b_ + 1e-6: return r0 + (r1 - r0) * (z - a) / (b_ - a)
        return 4
    for d in (-1, 1):  # silk net
        for k in range(12):
            q = [(rad(z0 + bl * t) + .22, TAU * (k / 12 + d * .42 * t), z0 + bl * t) for t in (i / 13 for i in range(14))]
            p.add(sweep([(r * math.cos(a), r * math.sin(a), z) for r, a, z in q], .42, 3), "G_Thread", U)
    p.add(lathe(fil([(0, z0 + bl - 2), (6, z0 + bl - 2), (6, z0 + bl + 2.5), (3, z0 + bl + 5), (0, z0 + bl + 5)], .8, 2), 20), "G_Brass", U)
    # tassel lying slack on the table
    e = U @ V((0, 0, z0 + bl + 4.5))
    cord = cr([tuple(e), (e.x + 5, e.y - .5, 16), (e.x + 8, e.y - 5, 6), (e.x + 6, e.y - 13, 4.2)], 6)
    p.add(sweep(cord, 1.0, 6), "G_Thread")
    H = aim(cord[-1], cord[-1] + V((-.25, -1, -.03)))
    p.add(ball(3.8, 16, 8, 1.1), "G_Red", H @ T(0, 0, 3)); p.add(torus(2.7, .7, 14, 5, 6.6), "G_Thread", H)
    rnd = random.Random(8)
    for k in range(30):
        a, r = TAU * k * .382, 2.5 * math.sqrt((k + .5) / 34)
        x, y = r * math.cos(a), r * math.sin(a)
        l = rnd.uniform(20, 23)
        q = [H @ V((x, y, 5.6)), H @ V((x * 1.5, y * 1.3, 12)), H @ V((x * 2.3 + rnd.uniform(-.5, .5), y * 1.2, 5.6 + l))]
        q = [V((u.x, u.y, max(.5, u.z - (0, .4, 1.4)[i]))) for i, u in enumerate(q)]
        p.add(sweep(cr(q, 3), .42, 3), "G_Red")
    return p.finish()


def springtrap():
    """Folded spring plate: treaded launch plate latched down over a steel tray, coil springs on the hinge."""
    p = Prop("SM_Gadget_SpringTrap")
    W, D = 156, 122
    for x in (-1, 1):
        for y in (-1, 1): p.foot(8, 4, T(x * 64, y * 47, 0))
    # tray: pressed sheet with a turned-up lip
    lip = rect(W, D, 10, 5)
    p.add(loft([[(x * k, y * k2, z) for x, y in lip] for k, k2, z in ((.96, .955, 3.4), (.99, .987, 4), (1, 1, 6), (1, 1, 14), (.988, .985, 14), (.985, .98, 6.6), (.95, .945, 5.4))]), "G_Slate", None, .3, 1, "G_BluedWorn", sharp=50, limit=50)
    p.add(sweep([(x * .995, y * .994, 14) for x, y in lip], 1.25, 8, True), "G_BluedWorn")
    # hinge barrel along the back with alternate knuckles
    hy, hz = 47, 17
    p.add(lathe([(0, -70), (2.6, -70), (2.6, 70), (0, 70)], 16), "G_Steel", T(0, hy, hz) @ RY(90))
    for s in (-1, 1): p.add(lathe(fil([(0, 0), (4.6, 0), (4.6, 2), (3, 4), (0, 4.4)], .6, 2), 16), "G_Brass", T(s * 69.5, hy, hz) @ RY(90 * s))
    for x in (-62, -8, 8, 62):
        p.add(lathe(fil([(0, -6.5), (5, -6.5), (5, 6.5), (0, 6.5)], .5, 2), 24), "G_SteelDark", T(x, hy, hz) @ RY(90))
        p.add(ext([(-5, 0), (5, 0), (7, -12.4), (-7, -12.4)], 12.4, -6.2), "G_SteelDark", T(x, hy, hz) @ RY(90) @ RZ(90), .4, 1)
    for s in (-1, 1):
        x0 = s * 35
        p.add(helix(6.6, 1.35, 10.5, 3.0, 6, 12, -15.7), "G_Steel", T(x0, hy, hz) @ RY(90))
        for e, dz in ((-15.7, 0), (15.7, 0)):
            q = T(x0, hy, hz) @ RY(90) @ V((6.6 if e < 0 else -6.6, 0, e))
            tgt = (x0 + e * 1.0, 20, 6.6) if e < 0 else (x0 + e, 18, 23.6)
            p.add(sweep(cr([tuple(q), (q.x, 38, 7.6 if e < 0 else 23.9), tgt], 5), 1.35, 8), "G_Steel")
    # treaded plate, resting nearly level on the tray
    P_ = T(0, hy, hz + 4.6)
    pw, pd = 142, 100
    o = [(x, y - pd / 2 - 1) for x, y in rect(pw, pd, 7, 5)]
    notch = [rect(34, 14, 2.5, 3, s * 35, -3) for s in (-1, 1)]
    hol = [circ(4.2, 14, s * 58, -90) for s in (-1, 1)] + notch
    p.add(ext(o, 2.4, 0, hol), "G_Forged", P_, .5, 2, "G_Steel")
    for s in (-1, 1): p.add(torus(4.4, .8, 16, 6, 2.3), "G_Steel", P_ @ T(s * 58, -90, 0))
    lz = [(4.8 * math.cos(t), 1.25 * math.sin(t)) for t in (TAU * k / 8 for k in range(8))]
    for i in range(15):
        for j in range(8):  # raised lozenge tread
            x, y = -58.8 + i * 8.4, -80 + j * 8.4
            if abs(x) < 24 and -64 < y < -36: continue
            p.add(lathe([(1, -.05), (.72, .85), (0, .95)], -8), "G_Steel", P_ @ T(x, y, 2.4) @ RZ(45 if (i + j) % 2 else -45) @ SC(4.7, 1.3, 1), noback=True)
    # warning plate: red triangle and stripes
    p.add(ext(rect(42, 24, 3, 3), .9), "G_Amber", P_ @ T(0, -50.4, 2.3), .3, 1, "G_Steel")
    tri = fil([(-9, -7), (9, -7), (0, 8.4)], 1.6, 3)
    p.add(ext(tri, .12, .85), "G_Black", P_ @ T(-9, -50.6, 2.3)); p.add(ext([(-1, -1.8), (1, -1.8), (1.6, 4.2), (-1.6, 4.2)], .1, .92), "G_Amber", P_ @ T(-9, -50.6, 2.3)); p.add(ext(circ(1.2, 10, 0, -4.1), .1, .92), "G_Amber", P_ @ T(-9, -50.6, 2.3))
    p.text("MIND", 5.6, "G_Black", P_ @ T(9.2, -48.6, 3.2), .1, ink=True, bold=.05, sx=.85); p.text("THE STEP", 3.5, "G_Black", P_ @ T(9.2, -55.6, 3.2), .1, ink=True, bold=.04, sx=.88)
    for s in (-1, 1):
        for y in (-41.5, -59.3): p.rivet(1.1, P_ @ T(s * 18.6, y, 3.2), "G_Steel", 8)
    # front lip with hazard stripes, and the latch
    p.add(box(pw - 14, 2.2, 13, 0, -pd - .6, -9.6), "G_Black", P_, .5, 1, "G_BluedWorn")
    for k in range(-5, 6):
        x = k * 11.2
        if abs(x) > 14: p.add(([(x - 4.5, 0, -8.6), (x + .8, 0, -8.6), (x + 4.5, 0, 2.4), (x - .8, 0, 2.4)], [(0, 1, 2, 3)]), "G_Amber", P_ @ T(0, -pd - 1.82, 0), flat=True)
    L = T(0, -D / 2 + 3.4, 5.6)
    p.add(box(22, 7, 3, 0, 0, 0), "G_Steel", L, .5); p.add(box(15, 3.2, 21.5, 0, -2.6, 0), "G_Steel", L, .8, 2)
    p.add(ext(fil([(-3, 18.2), (3, 18.2), (12, 18.2, 2), (12, 21.4, 1.5), (-1.2, 21.4, 3), (-4.4, 21.4, 2), (-4.4, 14)], .8, 3), 12, -6), "G_Steel", L @ T(0, -.6, 0) @ RZ(90) @ RX(90), .4, 1)
    for x in (-8, 8): p.screw(1.9, L @ T(x, .8, 3))
    p.add(lathe(fil([(0, 0), (3, 0), (3, 4), (6.4, 7), (6.4, 10.5), (4.2, 12.4), (0, 12.8)], 1.2, 3), 24), "G_Red", L @ T(0, -4.2, 12) @ RX(90))
    return p.finish()


# ---------------------------------------------------------------- burglar's tools
GUN = Matrix(((0, 0, -1, 0), (-1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))  # side-view drawing (x forward, y up, z right) to world: muzzle to -Y
GUN_UP, CYL = 113.2, (22.2, -12.2)  # bore height above the ground; cylinder centre in the drawing
JOINTS = {"SM_Revolver_Cylinder": (0, -CYL[0] * .001, (GUN_UP + CYL[1]) * .001)}


def revolver():
    """A six-shot, four-inch .38 of no particular make: blued steel, stepped rib, walnut grips. Bore along -Y."""
    p = Prop("SM_Revolver")
    G = T(0, 0, GUN_UP) @ GUN
    AX = lambda x, y=0: G @ T(x, y, 0) @ RY(90)  # local z runs toward the muzzle
    out = fil([(60, 9.6, 2), (-7, 9.6, 2), (-11, 3, 3), (-17, -3, 3), (-24, -8, 6), (-30.5, -16, 8), (-29.5, -29, 9), (-36, -44, 14), (-49, -66, 20), (-57.5, -88, 18), (-61.5, -105, 6), (-43, -110, 20), (-23, -106.5, 6), (-28.5, -93, 14), (-23.5, -74, 20), (-16, -57, 12), (-8, -46.5, 7), (6, -43, 6), (42, -43, 6), (54, -37, 7), (60, -23, 5)], 3, 4)[::-1]
    win = fil([(1, 7.1), (42.6, 7.1), (42.6, -31.6), (1, -31.6)], 2, 3)
    slot = (ext([(-7.2, 20), (-7.2, -7), (-50, -7), (-50, 20)], 8.6, -4.3), None)
    groove = (box(60, 2.4, 2, 24, 0, 0), T(0, 8.6, 0) @ RX(-90))
    p.add(ext(out, 14.4, -7.2, [win]), "G_Blued", G, 1.3, 1, "G_BluedWorn", cuts=[slot, groove], limit=50)
    def oval(x, ry, rz, y=CYL[1], n=36, e=2.0): return [(x, y + ry * math.copysign(abs(math.cos(TAU * k / n)) ** (2 / e), math.cos(TAU * k / n)), rz * math.copysign(abs(math.sin(TAU * k / n)) ** (2 / e), math.sin(TAU * k / n))) for k in range(n)]
    p.add(loft([oval(1.35, 16.6, 17.2), oval(.7, 17.4, 18), oval(-3.6, 17.4, 18), oval(-7, 16.6, 16.6), oval(-11.5, 14.6, 13), oval(-16, 12, 9.4), oval(-20, 9, 7)]), "G_Blued", G, sharp=60)  # recoil shield
    p.add(loft([oval(1.1, 17.2, 17.8), oval(.5, 17.9, 18.5), oval(-.2, 17.9, 18.5), oval(-.8, 17.2, 17.8)]), "G_BluedWorn", G, sharp=60)
    p.add(lathe([(0, 0), (1.6, 0), (1.6, .3), (0, .3)], 12), "G_Void", AX(.85, 0))
    # barrel, crown, bore
    p.add(lathe(fil([(4.4, 97.0), (4.4, 72), (0, 71.9), (0, 0), (10.4, 0), (10.4, 16), (9.3, 19), (8.5, 60), (8.3, 96), (7.6, 98.2, 1.0), (6.0, 98.2), (5.5, 97.0), (4.7, 97.0)], 0), -36), "G_Blued", AX(43), sharp=48)
    p.add(lathe([(5.5, 96.8), (5.4, 97.12), (4.75, 97.12), (4.25, 96.4), (4.25, 95), (5.5, 95)], -36, True), "G_BluedWorn", AX(43), sharp=70); p.add(lathe([(0, 73), (4.38, 73), (4.38, 73.4), (0, 73.4)], -18), "G_Void", AX(43))
    for k in range(6): p.add(sweep([(4.36 * math.cos(q), 4.36 * math.sin(q), z) for q, z in ((k * TAU / 6 + i * .12, 73.5 + i * 5.7) for i in range(5))], .42, 4), "G_BluedWorn", AX(43))
    # stepped rib and ramp sight with a brass bead
    p.add(ext(fil([(56, 5), (56, 9.6), (138, 9.6), (139.6, 7.6), (139.6, 5)], .6, 1), 6.4, -3.2), "G_Blued", G, .5, 1, "G_BluedWorn")
    p.add(ext(fil([(56, 5), (56, 11), (118, 11), (124, 9.4), (124, 5)], .8, 1), 4.0, -2.0), "G_Blued", G, .4, 1, "G_BluedWorn")
    for k in range(19): p.add(box(.7, 3.2, .35, 60 + k * 3.0, 0, 0), "G_BluedWorn", G @ T(0, 10.9, 0) @ RX(-90), noback=True)
    p.add(ext(fil([(112, 9), (118, 11), (131, 17.6, 1.5), (134.6, 17.6, .8), (136, 9), (136, 7), (112, 7)], 1, 2), 3.0, -1.5), "G_Blued", G, .4, 1, "G_BluedWorn"); p.rivet(1.05, G @ T(134.2, 15.6, 0) @ RY(82), "G_Brass", 10)
    # ejector shroud with a deco step, and the rod head
    p.add(ext(fil([(52, -4), (106, -4), (112, -7, 2), (110, -17, 5), (104, -19, 4), (52, -19)], 1.5, 3), 10.4, -5.2), "G_Blued", G, 1.6, 2, "G_BluedWorn", limit=50)
    for i in range(3): p.add(ext(rect(40 - i * 9, 1.0, .45, 2), 11.2, -5.6), "G_BluedWorn", G @ T(82 - i * 4.5, -9 - i * 2.6, 0))
    p.add(flute([(0, 0, 0), (2.4, 0, 0), (2.4, 5, 0), (3.6, 5.4, 1), (3.6, 13, 1), (2.8, 14, 0), (0, 14, 0)], 14, .4, 2, [0, 1]), "G_Steel", AX(106, CYL[1]), sharp=35)
    # crane: yoke in front of the cylinder, and the arbor the cylinder turns on
    p.add(ext(fil([(43, -1), (59, -1), (59, -31, 9), (50, -36, 6), (43, -36)], 1, 3), 17.6, -8.8), "G_Blued", G, 1.4, 2, "G_BluedWorn", limit=50)
    p.add(lathe([(0, 0), (3.2, 0), (3.2, 44), (0, 44)], 16), "G_Steel", AX(.5, CYL[1]))
    # guard, trigger, hammer
    g = cr([(41, -39), (46.5, -47), (45, -59), (35, -67.5), (20, -69.5), (4, -67.5), (-7.5, -59.5), (-13.5, -50)], 5)
    p.add(sweep([(q.x, q.y, 0) for q in (V((*a, 0)) for a in g)], fil([(-1.5, -4.6), (1.5, -4.6), (1.5, 4.6), (-1.5, 4.6)], .9, 2), up=(0, 0, 1)), "G_Blued", G, sharp=50)
    for s in (-1, 1): p.add(sweep([(q.x, q.y, s * 4.55) for q in (V((*a, 0)) for a in g[2:-2])], .42, 4), "G_BluedWorn", G)
    p.add(sweep([(*q, 0) for q in cr([(15, -39), (13.6, -46), (14.4, -53.5), (18.6, -61.5)], 5)], fil([(-2.4, -3.6), (2.4, -3.6), (2.4, 3.6), (-2.4, 3.6)], 1.2, 2), up=(0, 0, 1), scale=lambda t: 1.15 - .42 * t), "G_Steel", G, sharp=50)
    p.add(ext(fil([(-6, -12), (-3.6, 0), (-3.2, 9.4, 1), (-8.4, 12.2, 2), (-15, 13.2, 3), (-24, 17.6, 3), (-31, 17.2, 1.5), (-31.4, 14.4, 1.2), (-24.5, 11, 4), (-18.6, 4, 4), (-17, -4), (-17.5, -12)], 1, 3), 7.6, -3.8), "G_Steel", G, .6, 2)
    p.add(ext(rect(7.2, 8.6, 2, 3), 1.6, -.8), "G_Steel", G @ T(-27.6, 16.7, 0) @ RZ(3) @ RX(90), .3)
    for k in range(6): p.add(box(.5, 8.2, .45, -24.8 - k * 1.05, 0, 0), "G_SteelDark", G @ T(0, 17.35 + k * -.03, 0) @ RX(-90))
    # side plate and its screws (right), thumb latch (left)
    p.add(ext(fil([(-20, -14, 4), (-3, -33), (10, -34), (36, -34, 3), (36, -41, 2), (0, -41, 4), (-14, -46, 5), (-26, -34, 6)], 2, 3), .45, 7.15), "G_Blued", G, .2, 1, "G_BluedWorn")
    for x, y in ((-19, -22), (-15, -40), (31, -37.4)): p.screw(2.5, G @ T(x, y, 7.5), "G_BluedWorn")
    LT = G @ T(-16.5, -16, -8.6) @ RY(180)
    p.add(ext(rect(13, 8.4, 3.4, 4), 4.2, -1), "G_Blued", LT, .8, 2, "G_BluedWorn")
    for a in range(5):
        for b in range(3): p.add(lathe([(.95, 0), (0, .75)], -4), "G_BluedWorn", LT @ T(-4 + a * 2, -2 + b * 2, 3.15), noback=True, sharp=20)
    p.screw(1.7, G @ T(31, -37.4, -7.4) @ RY(180), "G_BluedWorn"); p.add(lathe([(0, 0), (1.9, 0), (1.6, .6), (0, .7)], 14), "G_BluedWorn", G @ T(12, -39, -7.2) @ RY(180))
    # walnut grips: domed panels with cut chequering, a raindrop medallion and the grip screw
    pan = fil([(-23.5, -36, 5), (-15.5, -48.5, 5), (-18.3, -58, 12), (-25.2, -74.5, 20), (-30.2, -93, 14), (-25.6, -104.6, 4), (-43, -107.9, 20), (-59.4, -103.4, 5), (-55.6, -88.4, 18), (-47.2, -67.2, 20), (-34.4, -45.5, 14), (-31, -33, 6)], 4, 3)
    c, H = (-37, -76), 8.6
    def height(x, y):
        d = V((x - c[0], y - c[1]))
        if d.length < 1e-6: return H
        best = 0
        for a, b in zip(pan, pan[1:] + pan[:1]):
            e = V(b) - V(a); den = d.x * e.y - d.y * e.x
            if abs(den) < 1e-9: continue
            w = V(a) - V(c)
            t, u = (w.x * e.y - w.y * e.x) / den, (w.x * d.y - w.y * d.x) / den
            if t > 0 and -1e-6 <= u <= 1 + 1e-6: best = max(best, 1 / t)
        return H * max(0, 1 - best * best) ** .33
    for s in (1, -1):
        M = G @ T(0, 0, s * 7.1) @ SC(1, 1, s)
        rings = [[(x, y, -.1) for x, y in pan], [(x, y, 1.6) for x, y in pan]]
        for q in (.985, .94, .86, .74, .56, .30):
            rings.append([(c[0] + (x - c[0]) * q, c[1] + (y - c[1]) * q, max(1.6, H * (1 - q * q) ** .33)) for x, y in pan])
        p.add(loft(rings), "G_Walnut", M, sharp=70)
        ux, uy = V((.40, .917)).normalized(), V((.917, -.40)).normalized()  # along and across the grip
        o = V((-41.5, -83))
        dia, wd, ln = [], 9.6, 19.5
        for a in range(-14, 15):
            for b in range(-9, 10):
                u, v = (a + b) * 1.45, (a - b) * .95
                if abs(u) / ln + abs(v) / wd > 1.0: continue
                q = o + ux * u + uy * v
                quad = [q + ux * 1.4, q + uy * .92, q - ux * 1.4, q - uy * .92]
                z = height(*q)
                p.add(([(*k, height(*k) + .02) for k in quad] + [(*q, z + .62)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)]), "G_Walnut", M, sharp=10)
        rim = [o + ux * ln * a + uy * wd * b for a, b in ((1.09, 0), (0, 1.12), (-1.09, 0), (0, -1.12))]
        rim = [a.lerp(b, k / 8) for a, b in zip(rim, rim[1:] + rim[:1]) for k in range(8)]
        p.add(sweep([(q.x, q.y, height(*q) + .02) for q in rim], .38, 4, True), "G_Walnut", M)
        z = height(-27.5, -51.5)
        tilt = V((height(-28.5, -51.5) - height(-26.5, -51.5), height(-27.5, -52.5) - height(-27.5, -50.5), 2)).normalized()
        B = M @ T(-27.5, -51.5, z + .15) @ V((0, 0, 1)).rotation_difference(tilt).to_matrix().to_4x4()
        p.add(lathe(fil([(0, -2), (5.6, -2), (5.6, .5), (4.8, .9), (4.5, .55), (0, .55)], .3, 1), 28), "G_Brass", B); p.add(dome(drop(6.4, 20), .5, 3), "G_Steel", B @ T(0, 0, .55))
        p.screw(2.2, M @ T(o.x, o.y, height(*o) + .5), "G_Brass"); p.add(torus(2.6, .5, 18, 5, .15), "G_Brass", M @ T(o.x, o.y, height(*o) + .3))
    # lanyard loop
    p.add(lathe([(0, 0), (3, 0), (2.4, 2), (0, 2)], 14), "G_Steel", G @ T(-44, -107.6, 0) @ RX(90)); p.add(torus(3.0, .85, 16, 6), "G_Steel", G @ T(-44, -110.2 + .85, 0) @ RY(90))
    return [p.finish(), cylinder()]


def cylinder():
    """Six chambers, loaded. Origin on its own axis at mid-length, turning about Y; the ratchet faces the hammer."""
    p = Prop("SM_Revolver_Cylinder")
    A = GUN @ RY(90)  # local z toward the muzzle; local -x is up
    L, r, pc = 38.4, 18.3, 12.2
    ang = [180 + 60 * k for k in range(6)]
    cuts = [(lathe([(0, -30), (4.75, -30), (4.75, 30), (0, 30)], 16), RZ(a) @ T(pc, 0, 0)) for a in ang]
    for a in ang:
        cuts.append((lathe([(0, -4.6), (2.6, -3.9), (4.6, -2), (5.4, .6), (5.4, 30), (0, 30)], 16), RZ(a + 30) @ T(21.0, 0, -1)))
        cuts.append((box(3.4, 3.6, 5.2, 0, 0, 0), RZ(a + 9) @ T(r + .4, 0, -L / 2 + 5)))
    p.add(lathe(fil([(0, -L / 2), (r, -L / 2, .6), (r, L / 2 - 2.6, 1), (r - 1.8, L / 2, 1), (0, L / 2)], .8, 2), -48), "G_Blued", A, .35, 1, "G_BluedWorn", cuts=cuts, sharp=38, limit=38)
    p.add(torus(r, .22, 60, 4, -L / 2 + 3.4), "G_BluedWorn", A)
    for a in ang:
        M = A @ RZ(a) @ T(pc, 0, 0)
        p.add(lathe(fil([(0, -L / 2 - 1.15), (2.1, -L / 2 - 1.15), (2.2, -L / 2 - .95), (2.45, -L / 2 - .95), (2.55, -L / 2 - 1.2), (5.0, -L / 2 - 1.2), (5.45, -L / 2 - .9), (5.45, -L / 2 + .1), (0, -L / 2 + .1)], 0), 22), "G_Brass", M, sharp=50)
        p.add(lathe([(0, -L / 2 - 1.32), (1.9, -L / 2 - 1.25), (2.05, -L / 2 - 1.0), (0, -L / 2 - 1.0)], 14), "G_Copper", M)
        p.add(lathe([(0, -10), (4.7, -10), (4.7, 6), (4.2, 9), (3, 11.6), (1.4, 12.8), (0, 13)], 16), "G_SteelDark", M)
    p.add(ext([(q * math.cos(math.radians(a)), q * math.sin(math.radians(a))) for k in range(6) for a, q in ((60 * k, 4.2), (60 * k + 14, 6.6), (60 * k + 40, 6.4))], 1.5, -L / 2 - 1.4), "G_Steel", A, .25)
    p.add(lathe(fil([(3.3, L / 2 - 1), (6.6, L / 2 - 1), (6.6, L / 2 + .9), (3.3, L / 2 + .9)], .4, 1), 28, True), "G_BluedWorn", A)
    p.add(lathe([(0, L / 2 - .5), (3.4, L / 2 - .5), (3.4, L / 2 + .2), (0, L / 2 + .2)], 20), "G_Void", A)
    return p.finish(False)


def stitches(p, path, pitch=4.2, r=.42, mat="G_Thread", closed=False):
    """Saddle stitching along a path: short thread bars with gaps."""
    pts = [V(q) for q in path] + ([V(path[0])] if closed else [])
    seg, L = [], 0
    for a, b in zip(pts, pts[1:]):
        seg.append((L, a, b)); L += (b - a).length
    n = max(1, round(L / pitch))
    def at(d):
        for l, a, b in reversed(seg):
            if d >= l - 1e-6: return a.lerp(b, min(1, (d - l) / max(1e-6, (b - a).length)))
        return pts[0]
    for k in range(n):
        a, b = at(L * (k + .17) / n), at(L * (k + .83) / n)
        p.add(sweep([a, a.lerp(b, .5) + V((0, 0, r * .5)), b], r, 3, up=(0, 0, 1)), mat)


def stethoscope():
    """Safecracker's ears: chrome chest piece, red rubber tubing, sprung binaurals and bone ear tips, laid out on the table."""
    p = Prop("SM_Stethoscope")
    C = T(-52, -108, 0)
    # chest piece: bell below, diaphragm above
    p.add(lathe(fil([(0, 1.5), (13, 1.5), (15.5, 0), (17.4, .4), (17, 2.4), (11.5, 6), (9, 8.5), (9, 12.5), (13, 14.4), (21, 16), (22.6, 17), (22.6, 20.6), (21.2, 21.6), (19.6, 21.6), (19.2, 20.7), (0, 20.7)], .7, 2), 44), "G_Steel", C, sharp=48)
    p.add(flute([(22.4, 17.3, 0), (23.2, 17.7, 1), (23.2, 20, 1), (22.4, 20.4, 0)], 44, .5, 2, [0, 1]), "G_Steel", C, sharp=35)
    p.add(lathe([(0, 20.6), (19.3, 20.6), (19.3, 20.95), (12, 21.15), (0, 21.2)], 36), "G_White", C)
    p.add(torus(12.5, .22, 36, 4, 21.12), "G_Thread", C); p.add(torus(4, .2, 20, 4, 21.18), "G_Thread", C)
    st = C @ T(8, 0, 10.5) @ RY(90)
    p.add(lathe(fil([(0, 0), (4.6, 0), (4.6, 5), (3.4, 6.4), (3.4, 12), (4.4, 13), (3.4, 15.5), (4.4, 16.5), (3.4, 19), (0, 19)], .5, 1), 18), "G_Steel", st)
    # main tube to the Y piece
    r = 4.7
    tube = cr([(-30, -108, 10.5), (-14, -108, 9.5), (14, -104, r), (52, -88, r), (70, -56, r), (52, -24, r), (18, -12, r), (2, 6, r), (0, 26, 6.4), (0, 34, 6.8)], 6)
    p.add(sweep(tube, r, 14), "G_RubberRed")
    for q, d in ((tube[0], (1, 0, 0)), (tube[-1], (0, -1, 0))): p.add(torus(r - .1, .9, 18, 6), "G_RubberRed", aim(q, q + V(d)))
    Y = T(0, 30, 6.8)
    p.add(lathe(fil([(0, 0), (3.6, 0), (3.6, 8), (5.6, 9.5), (5.6, 14), (4.6, 16), (0, 17)], .6, 2), 20), "G_Steel", Y @ RX(-90))
    p.add(ball(5.4, 20, 10), "G_Steel", Y @ T(0, 15.5, 0))
    for s in (-1, 1):
        D = V((s * .62, .78, 0)).normalized(); a = V((0, 45.5, 6.8))
        p.add(lathe(fil([(0, 0), (3.7, 0), (3.7, 9), (4.4, 10), (3.4, 12.5), (3.4, 20), (0, 20)], .4, 1), 16), "G_Steel", aim(a, a + D))
        b = a + D * 13
        leg = cr([tuple(b), tuple(b + D * 10), (s * 33, 82, 6.6), (s * 41, 102, 6.6), (s * 45, 118, 6.6)], 4)
        p.add(sweep(leg, 4.4, 12), "G_RubberRed")
        for q, d in ((leg[0], D), (leg[-1], V((0, 1, 0)))): p.add(torus(4.3, .85, 16, 6), "G_RubberRed", aim(q, q + d))
        ear = cr([(s * 44.2, 112, 6.6), (s * 48, 128, 6.6), (s * 57, 158, 6.6), (s * 62, 190, 6.8), (s * 56, 216, 7.4), (s * 40, 231, 8.2), (s * 26, 236, 8.6)], 6)
        p.add(sweep(ear, 3.0, 10), "G_Steel")
        p.add(lathe(fil([(0, 0), (4.1, 0), (4.1, 5), (0, 5)], .7, 2), 16), "G_Steel", aim(ear[6], ear[6] + (ear[7] - ear[5])))
        e = ear[-1]; d = (ear[-1] - ear[-3]).normalized()
        p.add(lathe(fil([(0, -3.5), (3.9, -3.5), (4.1, -1), (5.4, 1), (6.9, 4), (6.6, 7.5), (4.8, 10.8), (2.4, 12.6), (1.2, 12.4), (0, 11.6)], .9, 2), 18), "G_White", aim(e, e + d)); p.add(lathe([(0, 11.9), (1.3, 12.5), (0, 12.7)], 10), "G_Void", aim(e, e + d))
        # spring clamp
        k = ear[9]
        p.add(lathe(fil([(0, -5.5), (4.3, -5.5), (4.3, 5.5), (0, 5.5)], .6, 2), 18), "G_Steel", aim(k, k + (ear[10] - ear[8]))); p.screw(1.7, T(k.x, k.y, k.z + 4.4))
    k = ear[9]
    sp = cr([(-k.x - 1.5, k.y, 6.8), (-k.x + 11, k.y - 7, 6.8), (-24, k.y - 25, 6.8), (0, k.y - 32, 6.8), (24, k.y - 25, 6.8), (k.x - 11, k.y - 7, 6.8), (k.x + 1.5, k.y, 6.8)], 5)
    p.add(sweep(sp, [(-.55, -4), (.55, -4), (.55, 4), (-.55, 4)], up=(0, 0, 1)), "G_SteelDark", None, .2, 1, "G_Steel")
    return p.finish()


def lockpickroll():
    """Leather tool roll, half unrolled: stitched pocket, eight picks and wrenches, strap and brass buckle."""
    p = Prop("SM_LockpickRoll")
    W0, y0, y1, th = -118, -72, 72, 2.2
    # the hide: flat, then rolling up on the right
    path = [(W0, 1.1)] + [(W0 + 14 * k, 1.1) for k in range(1, 14)] + [(78, 1.1)]
    n = 40
    for k in range(1, n + 1):
        a = TAU * 1.55 * k / n
        r = 15.5 - 6.4 * k / n
        path.append((80 + r * math.sin(a), 1.1 + 15.5 - r * math.cos(a)))
    p.add(sweep([(x, 0, z) for x, z in path], fil([(-1.1, y0), (1.1, y0), (1.1, y1), (-1.1, y1)], .5, 1), up=(0, 1, 0)), "G_Leather", None, .3, 1, "G_LeatherEdge", sharp=50, limit=60)
    p.add(ext(rect(186, 136, 3, 2), .5), "G_Felt", T(-20, 0, 2.05))
    # pocket: one strip, bulging over each tool
    slots = [-104 + 21.5 * k for k in range(8)]
    def zf(x):
        d = min(abs(x - c) for c in slots)
        return 2.7 + 5.4 * max(0, math.cos(min(1, d / 9.4) * math.pi / 2)) ** 1.3
    xs = [slots[0] - 10.75 + 21.5 * 8 * k / 64 for k in range(65)]
    sec = [(x, zf(x)) for x in xs]
    top = [(x, z + 1.5) for x, z in sec]
    prof = sec + top[::-1]
    p.add(loft([[(x, y, z) for x, z in prof] for y in (-66, -65.4, 5.4, 6)]), "G_LeatherDark", None, .25, 1, "G_LeatherEdge", sharp=45, limit=55)
    for k in range(9):
        x = slots[0] - 10.75 + 21.5 * k
        x = max(xs[0] + 1.8, min(xs[-1] - 1.8, x))
        stitches(p, [(x, -63, zf(x) + 1.62), (x, 3, zf(x) + 1.62)], 6, .55)
    for y in (69, -69.6):
        stitches(p, [(W0 + 3, y, 2.35), (76, y, 2.35)], 6, .55)
    stitches(p, [(W0 + 2.6, -67, 2.35), (W0 + 2.6, 67, 2.35)], 5.6, .5)
    # tools: tip shapes drawn in plan, handles down in the pocket
    def flat(x, o, t=1.3, z=3.6, mat="G_Steel", rot=0, hs=()): p.add(ext(o, t, 0, hs), mat, T(x, 0, z) @ RZ(rot), .3, 1)
    shank = lambda tip, w=1.7: [(-w, -20), (w, -20), (w, 18), (1.15, 26)] + tip + [(-1.15, 26), (-w, 18)]
    tips = [
        fil(shank([(1.1, 50), (1.6, 56, 2), (5.2, 58.4, 1), (4.2, 60.2, 1), (-.4, 59.6, 3), (-1.1, 52)]), .5, 2),       # hook
        fil(shank([(1.1, 47), (3.6, 53), (.2, 61), (-1.1, 58)]), .3, 2),                                                    # half diamond
        fil(shank([(1.1, 42), (2.6, 44.5), (1.2, 47), (2.8, 49.5), (1.2, 52), (2.9, 54.5), (1.0, 57), (.4, 60), (-1.1, 58)]), .8, 2),  # rake
        fil(shank([(1.1, 50)] + [(2.8 * math.sin(math.radians(a)), 53.6 - 2.8 * math.cos(math.radians(a))) for a in range(40, 330, 24)] + [(-1.1, 50)]), .2, 1),  # ball
    ]
    for i, o in enumerate(tips):
        x = slots[i]
        flat(x, o, rot=(-1.5, 1, -.5, 1.8)[i])
        M = T(x, 0, 4.3) @ RZ((-1.5, 1, -.5, 1.8)[i])
        if i in (0, 2):  # turned brass or walnut handles, just showing above the pocket
            p.add(lathe(fil([(0, -48), (3.0, -48), (3.6, -30), (2.9, 4), (3.6, 9), (3.4, 14), (1.8, 17), (0, 17)], .8, 2), 16), "G_Brass" if i == 0 else "G_Walnut", M @ T(0, 0, .5) @ RX(-90)); p.add(torus(3.5, .5, 16, 5, 11), "G_BrassOld", M @ T(0, 0, .5) @ RX(-90))
        else:
            p.add(ext(rect(8, 58, 3, 3, 0, -14), 3.4, -1), "G_SteelDark" if i == 1 else "G_RedDeep", M, .7, 2)
            for y in (2, 11): p.rivet(1.3, M @ T(0, y - 1, 2.4), "G_Brass", 10)
    x = slots[4]  # torsion wrench: bent flat spring
    p.add(sweep(cr([(x, -30, 4.2), (x, 0, 4.2), (x, 44, 4.2), (x + .6, 52, 4.2), (x + 5, 56.5, 4.2), (x + 13, 57.5, 4.2)], 5), [(-.6, -1.8), (.6, -1.8), (.6, 1.8), (-.6, 1.8)], up=(0, 0, 1)), "G_BluedWorn", None, .2, 1)
    x = slots[5]  # skeleton key
    K = T(x, 0, 5.0)
    p.add(lathe(fil([(0, -34), (2.1, -34), (2.1, 34), (3.3, 35), (3.3, 37.5), (2.1, 38.5), (2.1, 60), (1.5, 61.5), (0, 61.5)], .4, 1), 14), "G_Steel", K @ RX(-90))
    p.add(ext(fil([(1.6, 48), (9.6, 48), (9.6, 51), (6.6, 51), (6.6, 53.2), (9.6, 53.2), (9.6, 59), (1.6, 59)], .4, 1), 1.8, -.9), "G_Steel", K, .25)
    x = slots[6]  # needle file
    F = T(x, 0, 4.4)
    p.add(loft([[(w * a, y, h * b) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for y, w, h in ((-10, 1.5, 1), (10, 1.5, 1), (14, 2.5, 1.2), (44, 2.3, 1.1), (64, .7, .5))]), "G_SteelDark", F, .2, 1, "G_Steel", sharp=30)
    for k in range(24): p.add(box(4.6 - .02 * k, .35, .12, 0, 0, 0), "G_Steel", F @ T(0, 15 + k * 1.25, 1.12) @ RZ(28))
    p.add(lathe(fil([(0, -46), (3.4, -46), (4.1, -20), (3.0, 4), (3.8, 9), (2.2, 13), (0, 13)], 1, 3), 16), "G_Beech", F @ T(0, 0, .6) @ RX(-90)); p.add(lathe([(0, 9), (3.6, 9), (2.6, 13.4), (0, 13.4)], 16), "G_Brass", F @ T(0, 0, .6) @ RX(-90))
    x = slots[7]  # dentist's mirror
    D = T(x, 0, 4.6)
    p.add(flute([(0, -46, 0), (2.4, -45, 1), (2.4, 12, 1), (1.4, 16, 0), (1.1, 42, 0), (0, 43, 0)], 10, .35, 2, [0, 1]), "G_Steel", D @ RX(-90), sharp=40)
    p.add(lathe(fil([(0, -.9), (6.6, -.9), (7.2, 0), (7.2, 1), (6.4, 1.3), (6.2, .8), (0, .8)], .2, 1), 28), "G_Steel", D @ T(0, 49.6, .4) @ RX(10)); p.add(lathe([(0, .75), (6.2, .75), (6.2, .95), (0, .95)], 28), "G_NickelBright", D @ T(0, 49.6, .4) @ RX(10))
    # strap wrapped round the rolled end, with its buckle
    q = [(80 + 16.9 * math.sin(math.radians(a)), 1.2 + 15.5 + 16.9 * -math.cos(math.radians(a))) for a in range(20, 246, 9)]
    p.add(sweep([(x, 0, z) for x, z in q], [(-.7, -7), (.7, -7), (.7, 7), (-.7, 7)], up=(0, 1, 0)), "G_LeatherDark", T(0, 34, 0), .3, 1, "G_LeatherEdge", limit=50)
    B = T(80, 34, 16.7) @ RY(28) @ T(0, 0, 18.0)
    p.add(sweep([(x, y, 0) for x, y in rect(15, 21, 3, 3)], 1.35, 8, True), "G_Brass", B @ T(0, 0, .4)); p.add(sweep([(-7, 0, 1.0), (0, 0, 1.9), (8, 0, 1.4)], .95, 7), "G_Brass", B)
    p.add(sweep([(0, -9, .4), (0, 9, .4)], 1.0, 7), "G_Brass", B @ T(-7.4, 0, 0))
    # loose tail of the strap on the table at the left
    tl = cr([(W0 + 12, 0, 3.0), (W0 - 2, 0, 3.3), (W0 - 16, -2, 1.0), (W0 - 34, -8, .9), (W0 - 52, -9, 1.6), (W0 - 64, -5, 2.6)], 5)
    p.add(loft([[(q.x, q.y + w, q.z + h) for w, h in ((-7 * k, -.8), (7 * k, -.8), (7 * k, .8), (-7 * k, .8))] for q, k in [(q, 1 if i < len(tl) - 4 else (.92, .72, .4, .08)[i - len(tl) + 4]) for i, q in enumerate(tl)]]), "G_LeatherDark", None, .3, 1, "G_LeatherEdge", sharp=40, limit=50)
    for k in range(3): p.add(torus(1.7, .5, 12, 5), "G_Brass", T(W0 - 28 - k * 9, -6.6 - k * .7, 1.75 + k * .1))
    for y in (-4.4, 4.4): p.rivet(1.6, T(W0 + 7, y, 3.8), "G_Brass", 12)
    return p.finish()


def torch():
    """Fluted two-cell torch: black enamel barrel, polished head and cap, slide switch, hanging ring. Beam along -Y."""
    p = Prop("SM_Torch")
    R0 = 28.0
    A = T(0, 88, R0) @ RX(90)  # local z runs forward, tail at 0
    p.add(flute([(0, 6, 0), (16.6, 6, 0), (17.4, 8, 1), (17.4, 66, 1), (17.4, 69, 0), (16.6, 70, 0), (0, 70, 0)], 20, 1.0, 4), "G_Black", A, sharp=50)
    p.add(flute([(0, 94, 0), (16.6, 94, 0), (17.4, 95, 0), (17.4, 98, 1), (17.4, 121, 1), (16.6, 123, 0), (0, 123, 0)], 20, 1.0, 4), "G_Black", A, sharp=50)
    p.add(lathe(fil([(0, 69), (18.4, 69), (18.4, 72), (17.6, 73), (17.6, 91), (18.4, 92), (18.4, 95), (0, 95)], .7, 2), 48), "G_Steel", A, sharp=50)
    # tail cap with stepped rings, spring-loaded stud and hanging ring
    p.add(lathe(fil([(0, -3), (8, -3), (12, -1.6), (14, 1), (17.6, 2), (18.6, 3.4), (18.6, 8), (18, 9.6), (0, 9.6)], .9, 2), 48), "G_Steel", A, sharp=50)
    p.add(flute([(18.2, 3.6, 0), (19.1, 4, 1), (19.1, 7.6, 1), (18.2, 8, 0)], 40, .45, 2, [0, 1]), "G_Steel", A, sharp=35)
    p.add(torus(18.1, .5, 48, 6, 11), "G_Steel", A)
    p.add(ext(fil([(-4, 0), (4, 0), (4, 5, 3.8), (-4, 5, 3.8)], .3, 4), 5, -2.5), "G_Steel", A @ T(0, -9.5, -2.6) @ RX(-90), .4, 1)
    rr = 7.6
    p.add(torus(rr, 1.15, 28, 8), "G_Steel", T(0, 88 + 6.0, R0 - 9.5 - rr + .3) @ RX(90))
    # head: cone, cooling rings, bezel
    p.add(lathe(fil([(0, 121), (18.6, 121), (18.6, 125), (17.6, 126), (17.6, 129), (19, 131), (25.4, 148, 6), (26.4, 160), (26.4, 163), (22, 163), (0, 150)], .8, 2), 56), "G_Steel", A, sharp=50)
    for z in (133.5, 137.5, 141.5): p.add(torus(17.6 + (z - 129) * .42 + .55, .75, 52, 6, z), "G_Black", A)
    p.add(lathe(fil([(24.4, 158), (27.2, 158), (R0, 159.4), (R0, 167), (27, 169), (25.2, 169), (24.4, 167)], .7, 2), 56, True), "G_Steel", A, sharp=50)
    # reflector bowl, bulb and lens ring
    p.add(lathe([(24.6, 166.4), (24.2, 166.2), (22.6, 160), (18.6, 153), (13, 147.6), (7, 144.6), (4.4, 144.2), (4.4, 143), (24.8, 143)], 48, True), "G_NickelBright", A, sharp=60)
    p.add(torus(24.4, .7, 52, 6, 167.2), "G_Rubber", A)
    p.add(lathe([(0, 140), (4.5, 140), (4.5, 146), (3.6, 147), (0, 147)], 18), "G_Brass", A)
    p.add(lathe([(0, 146.5), (2.6, 147), (3.2, 149.4), (4.6, 152.6), (4.4, 155.4), (2.8, 157.6), (0, 158.4)], -24), "G_Bulb", A)
    # switch: plate, slot and signal-red slider on top (+Z)
    SW = T(0, 88 - 82, R0 + 17.2) @ RZ(180)
    p.add(ext(rect(10.5, 34, 5, 5), 2.2, -.8), "G_Steel", SW, .6, 2); p.add(ext(rect(5.2, 25, 2.6, 4), .4, 1.2), "G_Void", SW)
    p.add(ext(rect(6.8, 11.5, 2.4, 3), 3.0, 1.3), "G_Red", SW @ T(0, 4.5, 0), .7, 2)
    for k in range(4): p.add(box(5.4, .8, .7, 0, 0, 0), "G_RedDeep", SW @ T(0, 1.6 + k * 1.9, 4.2))
    for y in (-14.6, 14.6): p.screw(1.35, SW @ T(0, y, 1.45))
    p.add(lathe(fil([(0, -.5), (3, -.5), (3, 1.2), (0, 1.8)], .5, 1), 16), "G_Red", SW @ T(0, -8.3, 1.4))
    # maker's name round the middle band
    p.text("LANTERN & CO  PORT SORROW", 3.6, "G_Ink", T(0, 88, R0) @ RX(90) @ RZ(90) @ T(0, 0, 80.4), .12, ink=True, cyl=17.6, res=1)
    return p.finish()


# ---------------------------------------------------------------- loot
def drape(g, fz, step=6.0):
    """Lay a flat printed piece over a surface z = fz(x), cutting it finely enough to follow."""
    b = bmesh.new(); vs = [b.verts.new(q) for q in g[0]]
    for q in g[1]:
        try: b.faces.new([vs[i] for i in q])
        except ValueError: pass
    x0, x1 = min(q[0] for q in g[0]), max(q[0] for q in g[0])
    for k in range(math.ceil(x0 / step), math.floor(x1 / step) + 1):
        bmesh.ops.bisect_plane(b, geom=b.verts[:] + b.edges[:] + b.faces[:], plane_co=(k * step, 0, 0), plane_no=(1, 0, 0))
    b.verts.index_update()
    out = [(v.co.x, v.co.y, v.co.z + fz(v.co.x)) for v in b.verts], [tuple(v.index for v in q.verts) for q in b.faces]
    b.free()
    return out


def cashbundle():
    """A strap of a hundred Port Sorrow Exchange twenties: sprung ends, uneven edges, engraved face, printed paper band."""
    p = Prop("SM_CashBundle")
    rnd = random.Random(20)
    L, W, H, N = 156, 66, 11.0, 34
    swell = lambda x: 1 + .20 * min(1, abs(x) / 70) ** 1.6 - .05 * max(0, 1 - abs(x) / 22)
    st = [-78, -60, -40, -16, 0, 16, 40, 60, 78]
    for k in range(N):
        dx, dy, a = (0, 0, 0) if k == N - 1 else (rnd.uniform(-.9, .9), rnd.uniform(-.7, .7), rnd.uniform(-.005, .005))
        z0, z1 = H * k / N, H * (k + 1) / N - .06
        p.add(loft([[(x + dx, y * W / 2 + dy + x * a, z * swell(x)) for y, z in ((-1, z0), (1, z0), (1, z1), (-1, z1))] for x in st]), "G_Note" if k in (0, N - 1) else ("G_PaperEdge", "G_PaperEdgeDark")[k % 5 in (1, 2)])
    p.add(box(L - 2, W - 2, H - 1, 0, 0, .3), "G_PaperEdgeDark")
    zt = lambda x: (H - .06) * swell(x)
    I, off = "G_NoteInk", .10
    def ink(o, mat=I, hs=(), z=off):
        g = printed(ext(o, 1, 0, hs)); p.add(drape(([(q[0], q[1], z) for q in g[0]], g[1]), zt), mat, flat=True)
    def word(t, size, x, y, mat=I, bold=.03, sx=1.0, z=off, res=1, rot=0):
        WW = [.38 if c == " " else glyph(c, res, bold)[2] * sx for c in t]
        u = -(sum(WW) + .12 * (len(t) - 1)) / 2
        for c, w in zip(t, WW):
            if c != " ":
                g = printed(glyph(c, res, bold)[:2])
                p.add(drape(([(x + (q[0] * sx + u) * size, y + q[1] * size, z) for q in g[0]], g[1]), zt), mat, flat=True)
            u += w + .12
    for a, b in ((151, 61), (145, 55.4)): ink(rect(a, b), hs=[rect(a - (1.6 if a > 150 else .7), b - (1.6 if a > 150 else .7))])
    def wave(y, x0, x1, am, wl, ph, w=.28):  # engraver's lathe work
        n = int((x1 - x0) / 1.6)
        t = [(x0 + (x1 - x0) * i / n, y + am * math.sin(TAU * (x0 + (x1 - x0) * i / n) / wl + ph)) for i in range(n + 1)]
        v = [(x, yy + s * w, off) for x, yy in t for s in (-1, 1)]
        p.add(([(a, b, c + zt(a)) for a, b, c in v], [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) for i in range(n)]), I, flat=True)
    for y in (-29.1, 29.1):
        for x0, x1 in ((-60, -17), (17, 60)):
            for ph in (0, math.pi): wave(y, x0, x1, .95, 6, ph, .16)
    for sx_ in (-1, 1):  # corner counters
        for sy in (-1, 1):
            c = (sx_ * 66.5, sy * 22.4)
            star = [(c[0] + (6.3 + .7 * (k % 2)) * math.cos(TAU * k / 28), c[1] + (5.0 + .6 * (k % 2)) * math.sin(TAU * k / 28)) for k in range(28)]
            ink(star); word("20", 6.4, c[0], c[1] - 2.3, "G_Note", .05, z=off + .08, res=2)
    # left: engraved vignette of the harbour light in an oval
    vx = -39
    el = lambda a, b, n=36: [(vx + a * math.cos(TAU * k / n), b * math.sin(TAU * k / n)) for k in range(n)]
    ink(el(16.5, 21.5), hs=[el(15.6, 20.6)]); ink(el(14.9, 19.9))
    for k in range(9):  # sky lines
        y = -4 + k * 2.4
        w = 14.0 * math.sqrt(max(0, 1 - (y / 19.2) ** 2)) - .4
        ink([(vx - w, y - .24), (vx + w, y - .24), (vx + w, y + .24), (vx - w, y + .24)], "G_Note", z=off + .06)
    ink([(vx - 3.4, -9), (vx + 3.4, -9), (vx + 2.1, 8), (vx - 2.1, 8)], "G_Note", z=off + .12); ink([(vx - 3, 8), (vx + 3, 8), (vx + 3, 9.2), (vx - 3, 9.2)], I, z=off + .18); ink([(vx - 1.8, 9.2), (vx + 1.8, 9.2), (vx + 1.8, 12), (vx, 14.4), (vx - 1.8, 12)], "G_Note", z=off + .12)
    for q in (-5, 0, 5): ink([(vx - 2.9 + abs(q) * .02, q - 1), (vx + 2.9, q - 1), (vx + 2.7, q + .8), (vx - 2.7, q + .8)], I, z=off + .18)
    for s in (-1, 1): ink([(vx + s * 2.2, 11.1), (vx + s * 11, 13.6), (vx + s * 12.2, 8.6), (vx + s * 2.2, 10.1)][::s], "G_Note", z=off + .14)
    ink([(vx - 9.6, -12), (vx - 5, -8.6), (vx + 5, -8.6), (vx + 9.6, -12), (vx + 8.4, -14.6), (vx - 8.4, -14.6)], "G_Note", z=off + .12)
    word("PORT SORROW", 3.9, 0 + 39, 20.4, bold=.05); word("EXCHANGE NOTE", 2.7, 39, 16.0, bold=.03)
    word("TWENTY", 8.4, 39, -23.4, bold=.07, sx=.88, res=2); word("PAYABLE AFTER DARK", 1.9, 39, -12.6)
    word("B 0471947 C", 3.2, 36, 9.6, "G_InkRed", .04)
    seal = [(52.5 + (6.6 if k % 2 else 5.7) * math.cos(TAU * k / 40), -2.4 + (6.6 if k % 2 else 5.7) * math.sin(TAU * k / 40)) for k in range(40)]
    ink(seal, "G_InkRed", [circ(4.7, 24, 52.5, -2.4)]); ink(drop(7.4, 20, 1.35, 52.5, -2.2), "G_InkRed")
    for i in range(3): wave(-1.5 - i * 2.8, 23, 43, .35, 20 - i * 5, i, .14)
    # paper band, glued at the back
    b0 = 15
    sec = [(-W / 2 - .55, .15), (W / 2 + .55, .15), (W / 2 + .55, H * .97 + .1), (-W / 2 - .55, H * .97 + .1)]
    zb = lambda x: zt(b0) + .30  # drawn tight, so flat
    rows = []
    for x in (-b0, -8, 0, 8, b0):
        q = [(-W / 2 - .7, 0), (W / 2 + .7, 0), (W / 2 + .8, zb(x) * .5), (W / 2 + .5, zb(x)), (-W / 2 - .5, zb(x)), (-W / 2 - .8, zb(x) * .5)]
        rows.append([(x, y, z) for y, z in q])
    p.add(loft(rows), "G_Paper", sharp=40)
    I2 = "G_InkRed"
    for x in (-12.6, 12.6): p.add(([(x - .9, -W / 2, zb(x) + .09), (x + .9, -W / 2, zb(x) + .09), (x + .9, W / 2, zb(x) + .09), (x - .9, W / 2, zb(x) + .09)], [(0, 1, 2, 3)]), I2, flat=True)
    B = T(0, 0, zb(0) + .06) @ RZ(90)
    p.text("NIGHT DEPOSIT", 4.8, "G_Ink", B @ T(0, 2.6, 0), .12, ink=True, bold=.05); p.text("100 NOTES", 3.6, I2, B @ T(0, -3.0, 0), .12, ink=True, bold=.04)
    p.text("COUNTED BY  J.V.", 2.5, "G_Ink", B @ T(0, -7.6, 0), .12, ink=True, res=1)
    for s in (-1, 1): p.text("2000", 5.6, I2, T(0, s * (W / 2 + .82), 3.4) @ RZ(0 if s < 0 else 180) @ RX(90), .12, ink=True, bold=.05)
    return p.finish()


def goldbar():
    """Cast bullion bar: draft-angled sides, shrink-dished top, cold flow marks, punched assay stamp and number."""
    p = Prop("SM_GoldBar")
    from mathutils import noise
    n, H = 104, 40
    def ring(hx, hy, z, e): return [V((hx * math.copysign(abs(math.cos(a)) ** (2 / e), math.cos(a)), hy * math.copysign(abs(math.sin(a)) ** (2 / e), math.sin(a)), z)) for a in ts]
    ts = []
    for q in range(4):  # points gathered at the corners
        for k in range(n // 4):
            u = k / (n // 4) * 2 - 1
            ts.append(q * math.pi / 2 + math.pi / 4 + math.pi / 4 * math.copysign(abs(u) ** .55, u))
    rows = [(97, 33, 0, 9), (99.4, 35.4, .7, 9), (100, 36, 2.2, 9)] + [(100 - 7 * t, 36 - 6.5 * t, 2.2 + 33.5 * t, 9) for t in (.2, .4, .6, .8, 1)] + [(92.2, 28.8, 38.2, 9), (90.4, 27.0, 39.7, 9), (88, 24.8, H, 8), (84, 22, 39.7, 8), (78, 19, 39.3, 7), (62, 14, 39.05, 5), (36, 8, 39, 3), (12, 3, 39, 2)]
    R = []
    for hx, hy, z, e in rows:
        r = ring(hx, hy, z, e)
        for v in r:
            d = noise.noise(v * .035) * .55 + noise.noise(v * .11) * .22
            v += V((v.x / 100, v.y / 36, 0)).normalized() * d * (1 if 1 < z < 39 else .3) + V((0, 0, d * .55 if z > 36 else 0))
        R.append(r)
    stamp = []
    def cut(o, d, x, y, rot=0): stamp.append((ext(o, 6, -d), T(x, y, 39.05) @ RZ(rot)))
    cut([(12.5 * math.cos(TAU * k / 40), 9.6 * math.sin(TAU * k / 40)) for k in range(40)], .9, -56, 0, 2)
    cut(rect(50, 11, 2.5, 3), .8, 4, 4.4, -.6); cut(rect(38, 7.4, 1.8, 3), .8, 4, -8.2, .5); cut(rect(13, 13, 3, 3), .9, 57, 0, -3)
    F = T(0, -32.75, 19) @ RX(90 - 11)  # the long side facing the viewer
    stamp.append((ext(rect(84, 8.4, 2, 3), 6, -1.1), F))
    p.add(loft(R), "G_Gold", cuts=stamp, cutmat="G_GoldDeep", sharp=48)
    def raised(t, size, x, y, rot, d, **k): p.text(t, size, "G_Gold", T(x, y, 39.05 - d - .1) @ RZ(rot), .75, .10, noback=True, **k)
    raised("PORT SORROW", 6.0, 4, 2.4, -.6, .8, bold=.04, sx=.9); raised("NR 04719", 5.0, 4, -10.0, .5, .8, bold=.04)
    p.add(dome(drop(13, 28), .9, 4), "G_Gold", T(-56, .4, 38.0) @ RZ(2)); p.add(sweep([(10.6 * math.cos(TAU * k / 36), 7.9 * math.sin(TAU * k / 36), 0) for k in range(36)], .42, 5, True), "G_Gold", T(-56, 0, 38.3) @ RZ(2))
    raised("24", 7.2, 57, -2.6, -3, .9, bold=.05)
    p.text("REFINED AT GALLOWS POINT", 4.6, "G_Gold", F @ T(0, -1.6, -1.2), .85, noback=True, bold=.04, res=1)
    # handling scratches
    rnd = random.Random(3)
    for k in range(16):
        x, y, a, l = rnd.uniform(-80, 80), rnd.uniform(-15, 15), rnd.uniform(-40, 40), rnd.uniform(5, 16)
        if (abs(x - 4) < 34 and abs(y) < 15) or abs(x + 56) < 20 or abs(x - 57) < 14: continue
        p.add(sweep([(-l / 2, 0, 0), (0, .4, 0), (l / 2, 0, 0)], [(-.18, -.1), (.18, -.1), (0, .12)], up=(0, 0, 1)), "G_GoldDeep", T(x, y, 39.25) @ RZ(a))
    return p.finish()


def ledger():
    """The Velvet Hour's second set of books: half-bound in oxblood with raised bands, brass corners, clasp and ribbon."""
    p = Prop("SM_Ledger")
    W, D, H, t = 216, 300, 44, 3.6
    x0, x1 = -W / 2, W / 2
    # boards
    for z in (0, H - t):
        p.add(ext(rect(W - 8, D, 2.5, 2, 4), t), "G_LeatherDark", T(0, 0, z), 1.1, 2, "G_LeatherEdge")
    # leather spine, wrapped round, with raised bands
    def sp(k=0, inset=0): return [(x0 + 40, H + .45 + k)] + [(x0 + 13 - (17 + k) * math.sin(math.pi * q / 14) ** .8, H / 2 + (H / 2 + .45 + k) * math.cos(math.pi * q / 14)) for q in range(15)] + [(x0 + 40, -.0 - k * 0)]
    outer = sp(); inner = [(x + (2.2 if 0 < i < 16 else 0), z + (-1.0 if i < 8 else 1.0)) for i, (x, z) in enumerate(outer)]
    outer = [(x, max(0, z)) for x, z in outer]; inner = [(x, max(.4, z)) for x, z in inner]
    p.add(loft([[(x, y, z) for x, z in outer + inner[::-1]] for y in (-D / 2 - .3, -D / 2 + 1.0, D / 2 - 1.0, D / 2 + .3)]), "G_LeatherOx", sharp=55)
    for y in (-108, -64, 0, 64, 108):
        b = [(x0 + 13 - 17.2 * math.sin(math.pi * q / 14) ** .8, H / 2 + (H / 2 + .5) * math.cos(math.pi * q / 14)) for q in range(1, 14)]
        p.add(sweep([(x, y, z) for x, z in b], [(-2.2, -3.6), (0, -3.2), (1.5, -1.8), (1.9, 0), (1.5, 1.8), (0, 3.2), (-2.2, 3.6)], up=(0, 1, 0)), "G_LeatherOx", sharp=80)
        for dy in (-5.2, 5.2): p.add(sweep([(x - .15, y + dy, z) for x, z in b], .38, 4), "G_Brass")
    p.add(sweep([(x0 + 38.6, -D / 2 + 1, H + .42), (x0 + 38.6, D / 2 - 1, H + .42)], .4, 4), "G_Brass"); 
    # page block: gathered leaves
    n, px0, px1, py = 34, x0 + 6, x1 - 5, D / 2 - 5
    rnd = random.Random(12)
    R = []
    for k in range(n + 1):
        z = t - .1 + (H - 2 * t + .2) * k / n
        for d in ((0,) if k in (0, n) else (rnd.uniform(.35, .8), rnd.uniform(-.1, .15))):
            bow = 3.2 * math.sin(math.pi * k / n)
            R.append([(px0 + d + 0, -py + d, z), (px1 - d - bow, -py + d, z), (px1 - d - bow, py - d, z), (px0 + d, py - d, z)])
    p.add(loft(R), "G_PaperEdge", sharp=15)
    for k in range(3, 33, 3):  # signatures show as darker lines
        z = t + (H - 2 * t) * k / n
        b = 3.2 * math.sin(math.pi * k / n)
        p.add(box(px1 - px0 - b - .1, 2 * py + .1, (.22, .4, .28)[k % 9 // 3], (px0 + px1 - b) / 2, 0, z), "G_PaperEdgeDark")
    for i, z in enumerate((14.5, 21, 27, 33)):  # index tabs down the fore edge
        p.add(ext(fil([(0, -7), (6.4, -7), (6.4, 7), (0, 7)], 2, 3), .5), ("G_Red", "G_Amber", "G_Paper", "G_Slate")[i], T(px1 - 5.2, 60 - i * 26, z))
    # brass corners, both boards
    for sy in (-1, 1):
        for z, up in ((H, 1), (0, 0)):
            c = (x1 + .5, sy * (D / 2 + .5))
            tri = [(c[0], c[1]), (c[0] - 34, c[1]), (c[0] - 27, c[1] - sy * 4), (c[0] - 4, c[1] - sy * 27), (c[0], c[1] - sy * 34)]
            tri = fil(tri, 2, 3)
            p.add(ext(tri, t + .9 + (0 if up else -.45), 0), "G_Brass", T(0, 0, H - t - .4 if up else 0), .6, 2)
            if up:
                for a, b in ((-6, -6), (-20, -4.4), (-4.4, -20)): p.rivet(1.5, T(c[0] + a, c[1] + sy * b, H + .5), "G_BrassOld", 12)
    # blind-tooled frame and the label
    fr = rect(W - 66, D - 26, 4, 3, 15, 0)
    for i, (k, r) in enumerate(((1, .55), (.965, .3))): p.add(sweep([(15 + (x - 15) * k, y * (1 - (1 - k) * .72), H + .05) for x, y in fr], r, 4, True), "G_Brass")
    LB = T(15, 52, H)
    def ticket(w, h, r): # corners scooped
        o = []
        for cx, cy, a0 in ((w, -h, 180), (w, h, 270), (-w, h, 0), (-w, -h, 90)): o += [(cx + r * math.cos(math.radians(a0 - 18 * k)), cy + r * math.sin(math.radians(a0 - 18 * k))) for k in range(6)]
        return o
    p.add(ext(ticket(47, 29, 8), .5), "G_LeatherOx", LB, .2, 1, "G_Brass"); p.add(ext(ticket(43.5, 25.5, 8), .3, .45), "G_Paper", LB)
    p.add(ext(ticket(41, 23, 8), .10, .72, [ticket(40.2, 22.2, 8)[::-1]]), "G_Ink", LB)
    p.text("LEDGER", 13, "G_Ink", LB @ T(0, 2.4, .75), .12, ink=True, bold=.05); p.text("PRIVATE ACCOUNTS", 4.6, "G_Red", LB @ T(0, -6.8, .75), .12, ink=True, bold=.035); p.text("PORT SORROW  1947", 4.2, "G_Ink", LB @ T(0, -14.6, .75), .12, ink=True)
    # clasp on the fore edge
    C = T(x1, 0, 0)
    p.add(sweep(cr([(-26, 0, H + 1.0), (-8, 0, H + 1.0), (1.6, 0, H - .8), (3.4, 0, H - 8), (3.4, 0, H - 20)], 5), [(-.8, -9), (.8, -9), (.8, 9), (-.8, 9)], up=(0, 1, 0)), "G_Brass", C, .35, 1)
    for x, y in ((-20, -5), (-20, 5)): p.screw(1.9, C @ T(x, y, H + 1.7), "G_BrassOld")
    p.add(sweep(cr([(-1.0, 0, 3), (1.4, 0, 4), (2.2, 0, 10), (2.2, 0, H - 19)], 4), [(-.8, -9), (.8, -9), (.8, 9), (-.8, 9)], up=(0, 1, 0)), "G_Brass", C, .35, 1)
    p.add(ext(rect(23, 17, 3, 3), 4), "G_Brass", C @ T(3.4, 0, H - 21) @ RY(90) @ RZ(90), .8, 2); p.add(lathe(fil([(0, 0), (3.6, 0), (3.6, 1), (0, 1.2)], .3, 1), 18), "G_Steel", C @ T(7.4, 0, H - 19) @ RY(90))
    p.add(ext(fil([(-.8, -4.6), (.8, -4.6), (.5, -1.2), (.5, .6), (-.5, .6), (-.5, -1.2)], 0), .1, 1.18), "G_Void", C @ T(7.4, 0, H - 17.6) @ RY(90) @ RZ(90))
    # ribbon marker spilling out toward the viewer
    rb = cr([(20, -py + 14, 24), (20, -py - 1, 24), (20.5, -D / 2 - 5, 21), (21, -D / 2 - 8.5, 10), (22, -D / 2 - 11, 2.4), (24, -D / 2 - 19, .7), (27, -D / 2 - 32, .8)], 5)
    p.add(loft([[(q.x - 3.6, q.y - (2 if i == len(rb) - 1 else 0), q.z - .0), (q.x, q.y + (3 if i == len(rb) - 1 else 0), q.z), (q.x + 3.6, q.y - (2 if i == len(rb) - 1 else 0), q.z), (q.x + 3.6, q.y - .35, q.z + .4), (q.x, q.y + (3 if i == len(rb) - 1 else 0) - .35, q.z + .4), (q.x - 3.6, q.y - .35, q.z + .4)] for i, q in enumerate(rb)]), "G_Red", sharp=60)
    return p.finish()


def assets():
    return [coin(), tripwire(), noisemaker(), smoke(), decoy(), magnet(), fusejumper(), sleepgas(), springtrap(),
            *revolver(), stethoscope(), lockpickroll(), torch(), cashbundle(), goldbar(), ledger()]
