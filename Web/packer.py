"""Writes meshes as small typed buffers the playtest loads directly."""
import gzip
import json
import numpy as np


class Packer:
    def __init__(self, mats, alpha=None, light=2.2, scale=3600):
        self.blob, self.off, self.mats, self.alpha = [], 0, mats, alpha or {}
        self.meta = {"scale": scale, "uv": 1500, "light": light, "materials": {}}

    def push(self, a):
        b = a.tobytes(); b += b"\0" * (-len(b) % 4); at = self.off; self.blob.append(b); self.off += len(b); return at

    def add(self, parts):
        """parts: material -> list of (positions, normals, uvs, light) per corner. Z up becomes Y up."""
        out, S = [], self.meta["scale"]
        for mat, chunks in sorted(parts.items()):
            P, N, U, C = (np.concatenate(c) for c in zip(*chunks)); tex = self.mats[mat][0]
            a = np.zeros(len(P), dtype=[("p", "<i2", 3), ("l", "<u2"), ("n", "i1", 3), ("x", "i1"), ("c", "u1", 4), ("u", "<i2", 2)])
            assert np.abs(P).max() * self.meta["scale"] < 32760, "too big for 16 bits: %.2f m" % np.abs(P).max()
            a["p"] = np.round(np.stack([P[:, 0], P[:, 2], -P[:, 1]], 1) * S); a["n"] = np.round(np.stack([N[:, 0], N[:, 2], -N[:, 1]], 1) * 21) * 6
            a["c"][:, :3] = np.round(np.sqrt(np.clip(C / self.meta["light"], 0, 1)) * 127) * 2; a["c"][:, 3] = 255
            if tex: a["u"] = np.clip(np.round(U * self.meta["uv"] / 8) * 8, -32760, 32760)
            u, idx = np.unique(np.ascontiguousarray(a).view(f"V{a.dtype.itemsize}").ravel(), return_inverse=True); t = idx.ravel().astype(np.uint32).reshape(-1, 3)
            t = t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]; wide = len(u) > 65535
            # Renumber in order of use: neighbours sit together, which compresses and draws better.
            flat = t.ravel(); first = np.full(len(u), len(flat), np.int64); np.minimum.at(first, flat, np.arange(len(flat))); order = np.argsort(first); order = order[first[order] < len(flat)]
            back = np.zeros(len(u), np.uint32); back[order] = np.arange(len(order)); u, flat = u[order], back[flat]
            out.append({"m": mat, "v": self.push(np.frombuffer(u.tobytes(), np.uint8)), "nv": len(u), "i": self.push(flat.astype("<u4" if wide else "<u2")), "ni": int(flat.size), "wide": wide})
            t, c, r, m, g = self.mats[mat][:5]; self.meta["materials"][mat] = {"tex": t, "c": [round(float(v), 4) for v in c], "r": r, "m": m, "g": g, "a": self.alpha.get(mat, 1)}
        return out

    def save(self, stem):
        open(stem + ".bin", "wb").write(gzip.compress(b"".join(self.blob), 9, mtime=0)); json.dump(self.meta, open(stem + ".json", "w"), separators=(",", ":"))
        return round(self.off / 1e6, 2)


def corners(me, M=None, light=None):
    """material name -> arrays for one evaluated Blender mesh."""
    me.calc_loop_triangles(); nt = len(me.loop_triangles); L = np.empty(nt * 3, np.int64); me.loop_triangles.foreach_get("loops", L); mi = np.empty(nt, np.int64); me.loop_triangles.foreach_get("material_index", mi)
    vi = np.empty(len(me.loops), np.int64); me.loops.foreach_get("vertex_index", vi); q = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get("co", q); q = q.reshape(-1, 3)[vi[L]]
    n = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get("vector", n); n = n.reshape(-1, 3)[L]; uv = np.zeros((len(L), 2), np.float32)
    if me.uv_layers: b = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get("uv", b); uv = b.reshape(-1, 2)[L]; uv = uv - np.round(np.median(uv, 0))
    if M is not None: M = np.array(M, np.float32); q = q @ M[:3, :3].T + M[:3, 3]; n = n @ np.linalg.inv(M[:3, :3]); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-6)
    lm, out = np.repeat(mi, 3), {}
    for s in np.unique(lm):
        w = lm == s; out.setdefault(me.materials[int(s)].name.split(".")[0][2:], []).append((q[w], n[w], uv[w], np.full((w.sum(), 3), light if light is not None else 2.2, np.float32)))
    return out
