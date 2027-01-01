"""The materials only the town has: windows that go dark one by one, night sky, rain, steam, light cones, signs that lead the way, the test room.
What Unreal's nodes would need twenty boxes for stands here as a few lines of shader code (CODE); the numbers are those of the browser (Web/src/street.js, shop.js, ways.js, room.js).
No Unreal at the top, so that a check can compile CODE elsewhere."""

# name: (what goes in with its width, width of the result, the code). Unreal's x is east, y is south, z is up
CODE = {
    # Low clouds lit by the city, and roofs with a few late windows along the horizon. Bolt: 0 to 1.6
    "sky": ((("V", 3), ("T", 1), ("Bolt", 1), ("Dir", 1)), 3, """
float y = max(V.z, 0.0), c = 0.0;
float2 q = V.xy / (y + 0.22);
float3 often = float3(1.6, 3.7, 8.0), much = float3(0.55, 0.30, 0.15), drift = float3(0.012, -0.017, 0.020);
for (int o = 0; o < 3; o++) {
	float2 p = q * often[o] + T * drift[o], i = floor(p), f = frac(p);
	f = f * f * (3.0 - 2.0 * f);
	float s = 0.0;
	for (int k = 0; k < 4; k++) {
		float2 e = float2(k % 2, k / 2), g = frac((i + e) * float2(123.34, 456.21));
		g += dot(g, g + 45.32);
		s += frac(g.x * g.y) * lerp(1.0 - f.x, f.x, e.x) * lerp(1.0 - f.y, f.y, e.y);
	}
	c += s * much[o];
}
float3 col = lerp(float3(0.020, 0.016, 0.017), float3(0.0045, 0.0065, 0.012), smoothstep(0.0, 0.55, y)) * (0.55 + c * 1.1);
col += float3(0.018, 0.0095, 0.005) * exp(-y * 7.0) * (0.6 + c);
float2 away = V.xy - float2(cos(Dir), sin(Dir));
col += float3(0.55, 0.68, 1.0) * Bolt * (c * c * 1.5 + 0.15) * (0.35 + 0.65 * exp(-dot(away, away)));
float a = atan2(V.y, V.x) * 13.0, i = floor(a), f = frac(a);
float2 one = frac(float2(i, 3.0) * float2(123.34, 456.21)), two = frac(float2(i, 8.0) * float2(123.34, 456.21));
one += dot(one, one + 45.32); two += dot(two, two + 45.32);
float high = 0.05 + 0.085 * frac(one.x * one.y) + 0.05 * step(0.8, frac(two.x * two.y)) * step(0.3, f) * step(f, 0.6);
if (V.z < high) {
	col = float3(0.0042, 0.0048, 0.0075) * (1.0 + Bolt * 3.0);
	float2 w = float2(f * 5.0, V.z * 62.0), g = frac(w), n = frac((floor(w) + i * 7.0) * float2(123.34, 456.21));
	n += dot(n, n + 45.32);
	float r = frac(n.x * n.y);
	if (r > 0.86 && g.x > 0.25 && g.x < 0.7 && g.y > 0.3 && g.y < 0.75) col += float3(0.30, 0.16, 0.06) * (0.4 + r);
	col += float3(0.010, 0.008, 0.009) * exp(-y * 30.0);
}
return col;"""),
    # How bright the window with the number UV.x of this house burns, and in which light. UV.y is 0 above the ground floor
    "window": ((("UV", 2), ("Seed", 1)), 3, """
float r = frac(sin(floor(UV.x * 256.0) * 12.9898 + floor(Seed * 997.0) * 78.233) * 43758.5453);
float on = UV.y > 0.5 ? 1.0 : step(0.46, r) * (0.55 + 1.1 * frac(r * 17.0));
float3 warm = frac(r * 53.0) > 0.86 ? float3(0.62, 0.95, 1.25) : lerp(float3(1.12, 0.92, 0.72), float3(0.95, 1.04, 1.12), frac(r * 29.0));
return on * (UV.y > 0.5 ? float3(1.0, 1.0, 1.0) : warm);"""),
    # By day nobody has a lamp on (NRTownDay.cpp takes Glow down): dark glass with the sky in it, and only a little of the blind behind it
    "dayglass": ((("C", 3), ("Glow", 1)), 3, """
return lerp(float3(0.030, 0.037, 0.045) + C * 0.07, C * 0.35, saturate(Glow * 4.0 - 0.1));"""),
    "gloss": ((("Glow", 1),), 1, """
return lerp(0.13, 0.35, saturate(Glow * 4.0 - 0.1));"""),
    # Paint on bricks: they show through by their own light and dark, and where the rain has run the paint is gone
    "ghost": ((("Brick", 3), ("C", 3), ("P", 3)), 3, """
float2 q = float2((P.x + P.y) * 0.0075, P.z * 0.0052), w = float2((P.x + P.y) * 0.034, P.z * 0.0042), e = float2((P.x + P.y) * 0.05, P.z * 0.14);
#define H(p) frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453)
#define S(p) lerp(lerp(H(floor(p)), H(floor(p) + float2(1, 0)), smoothstep(0, 1, frac(p.x))), lerp(H(floor(p) + float2(0, 1)), H(floor(p) + float2(1, 1)), smoothstep(0, 1, frac(p.x))), smoothstep(0, 1, frac(p.y)))
float worn = smoothstep(0.52, 0.80, 0.50 * S(q) + 0.24 * S(w) + 0.26 * S(e));
#undef S
#undef H
return lerp(C * (0.35 + 5.6 * Brick.r), Brick * float3(0.9, 1.0, 1.0), worn * 0.78);"""),
    # A tube without current is pale glass, not black
    "tube": ((("C", 3), ("Lit", 1)), 3, """
return lerp(0.42 + C * 0.30, C * 0.1, saturate(Lit * 2.0));"""),
    # No two houses have the same brick
    "brick": ((("Seed", 1), ("P", 3)), 3, """
// weather over several metres, so that the picture of the bricks does not repeat: patches, and runs that come down
float2 q = float2((P.x + P.y) * 0.0021 + Seed * 31.0, P.z * 0.0016), w = float2((P.x + P.y) * 0.011 + Seed * 17.0, P.z * 0.0012);
#define H(p) frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453)
#define S(p) lerp(lerp(H(floor(p)), H(floor(p) + float2(1, 0)), smoothstep(0, 1, frac(p.x))), lerp(H(floor(p) + float2(0, 1)), H(floor(p) + float2(1, 1)), smoothstep(0, 1, frac(p.x))), smoothstep(0, 1, frac(p.y)))
float a = (0.80 + 0.34 * S(q)) * (0.88 + 0.22 * S(w));
#undef S
#undef H
float k = frac(Seed * 5.7);
return a * (k < 0.3 ? float3(1.0, 1.0, 1.0) : k < 0.55 ? float3(0.80, 0.86, 0.95) : k < 0.8 ? float3(1.18, 1.0, 0.86) : float3(0.72, 0.66, 0.66));"""),
    # A single worn tube blinks. Fl is what the whole town's current does
    "neon": ((("T", 1), ("Seed", 1), ("Fl", 1)), 1, """
if (Seed < 0.87) return Fl;
float n = frac(sin(floor(T * 13.0) * 12.9898 + Seed * 78.233) * 43758.5453);
return Fl * (1.0 - 0.85 * step(0.72, n) * step(0.5, sin(T * 0.7 + Seed * 40.0)));"""),
    # Drops: seen from the side they vanish, and right before the eye as well. Near is 0 at the eye.
    # R0 to R3 are the nearest roofs and Car the car he sits in (place, then sine and cosine of its turn), all in centimetres: no drop falls through them
    "drop": ((("N", 3), ("V", 3), ("Deep", 1), ("Much", 1), ("Warm", 1), ("Strong", 1), ("Place", 3), ("R0", 4), ("R1", 4), ("R2", 4), ("R3", 4), ("Car", 4)), 3, """
float2 p = Place.xy, d = p - Car.xy;
#define DRY(R) (all(p > R.xy) && all(p < R.zw))
if (DRY(R0) || DRY(R1) || DRY(R2) || DRY(R3)) return 0;
#undef DRY
float f = -d.x * Car.z - d.y * Car.w, r = d.x * Car.w - d.y * Car.z;
if (dot(Car.zw, Car.zw) > 0.5 && Place.z < 160.0 && f > -175.0 && f < 95.0 && abs(r) < 80.0) return 0;
float side = smoothstep(0.08, 0.45, abs(dot(N, V))) * smoothstep(40.0, 180.0, Deep);
return lerp(float3(0.052, 0.066, 0.090), float3(0.34, 0.21, 0.11), saturate(Warm)) * Much * Strong * side;"""),
    # Lamplight in dusty air: soft towards the rim of the cone and towards its end. Up is 1 at the lamp
    "beam": ((("N", 3), ("V", 3), ("Up", 1), ("Place", 3), ("T", 1), ("On", 1)), 3, """
float f = abs(dot(N, V)), s = 0.8 + 0.2 * sin(Place.x * 0.05 + Place.z * 0.03 + T * 0.3) * sin(Place.y * 0.04 - T * 0.2);
return float3(1.0, 0.64, 0.33) * pow(f, 2.2) * pow(saturate(Up), 1.9) * 0.08 * On * s;"""),
    "dust": ((("Glint", 1), ("T", 1), ("On", 1)), 3, """
return float3(1.0, 0.7, 0.4) * (0.3 + 0.7 * pow(0.5 + 0.5 * sin(T * 0.5 + Glint * 44.0), 3.0)) * 0.22 * On;"""),
    "float": ((("Glint", 1), ("T", 1)), 3, """
float s = Glint * 100.0;
return float3(sin(T * 0.13 + s) * 25.0, cos(T * 0.11 + s * 2.0) * 25.0, sin(T * 0.09 + s * 3.0) * 12.0);"""),
    # A pane of the car he sits in: drops that sit and dry, and thin runs on their way down. At is the place in the frame of the car, in centimetres
    "cellpane": ((("At", 3), ("T", 1)), 3, """
float2 g = float2(At.x, At.z) * 0.01; float a = 0.0;
#define H2(c) frac(sin(float2(dot(c, float2(127.1, 311.7)), dot(c, float2(269.5, 183.3)))) * 43758.5453)
for (int k = 0; k < 2; k++) { // drops that sit: bright at their lower rim, as a drop shows the lamp upside down
	float2 q = g * (k ? 70.0 : 34.0), i = floor(q), h = H2(i + k * 17.0), h2 = H2(i + 5.3);
	float life = frac(T * (0.02 + 0.05 * h2.x) + h2.y), r = (0.16 + 0.16 * h2.x) * smoothstep(0.0, 0.25, life) * (1.0 - smoothstep(0.9, 1.0, life));
	float2 d = frac(q) - 0.35 - 0.3 * h; float l = length(d);
	a += step(k ? 0.5 : 0.68, h.x) * (1.0 - smoothstep(r * 0.55, r + 0.05, l)) * (0.07 + 0.75 * h2.y * smoothstep(0.0, -0.9, d.y / max(r, 0.02)));
}
for (int n = 0; n < 2; n++) { // drops that run down and leave a wet trail
	float w = n ? 13.0 : 8.0, c = floor(g.x * w); float2 h = H2(float2(c, 3.0 + n * 9.0));
	float fall = T * (0.10 + 0.22 * h.x), y = frac(g.y * 0.9 + fall + h.y * 7.0), x = abs(frac(g.x * w) - 0.5 + 0.16 * sin(g.y * 21.0 + h.y * 30.0)) / w;
	a += step(0.3, h.x) * ((1.0 - smoothstep(0.002, 0.0075, length(float2(x, min(y, 1.0 - y) / 0.9 * 0.55)))) * 1.5 + (1.0 - smoothstep(0.001, 0.0045, x)) * (1.0 - smoothstep(0.05, 0.62, y)) * 0.34);
}
#undef H2
return float3(1.0, 0.74, 0.46) * 0.16 * a + float3(0.0015, 0.0018, 0.0026);"""),
    "pane": ((("At", 3), ("T", 1), ("Rain", 1)), 3, """
float2 g = float2(At.y + At.x * 0.9, At.z) * 0.01, q = g * 58.0, i = floor(q);
float h[4];
float2 seed[4] = {i, i + 7.0, i + 3.0, float2(floor(g.x * 26.0), 4.0)};
for (int k = 0; k < 4; k++) {
	float2 p = frac(seed[k] * float2(123.34, 456.21));
	p += dot(p, p + 45.32);
	h[k] = frac(p.x * p.y);
}
float life = frac(T * (0.05 + 0.1 * h[0]) + h[0] * 9.0);
float2 d = frac(q) - 0.3 - 0.4 * float2(h[1], h[2]);
float a = step(0.62, h[0]) * (1.0 - smoothstep(0.05, 0.24, length(d))) * (1.0 - life) * (0.35 + 0.65 * smoothstep(0.0, 0.2, d.y + 0.1));
float n = h[3], y = frac(g.y * 1.3 + T * (0.10 + 0.22 * n) + n * 5.0), off = abs(frac(g.x * 26.0) - 0.5 + 0.12 * sin(g.y * 40.0 + n * 20.0));
a += step(0.55, n) * (1.0 - smoothstep(0.02, 0.16, off)) * smoothstep(0.0, 0.03, y) * (1.0 - smoothstep(0.03, 0.22, y)) * 0.5;
return float3(0.062, 0.051, 0.044) * a * saturate(Rain) + float3(0.0012, 0.0015, 0.0020);"""),
    # A floodlight on the roof, always from the side, so that round things look round
    "uplit": ((("N", 3), ("V", 3)), 1, """
float3 u = float3(0.0, 0.0, 1.0), F = normalize(normalize(cross(V, u) + 0.0001) * 0.75 + V * 0.35 - u * 0.62);
return 0.04 + 1.7 * pow(max(dot(N, F), 0.0), 1.7) + 3.0 * pow(max(dot(N, normalize(V + F)), 0.0), 40.0) + 0.3 * pow(1.0 - max(dot(N, V), 0.0), 4.0);"""),
    # What is lit from below at night. By day the far chimneys and cranes behind the ends of the streets are old sooty things in the haze, and what hangs low keeps its colour
    "uplitday": ((("Place", 3), ("N", 3), ("Day", 1)), 1, """
float3 p = Place * 0.01; float far = smoothstep(17.0, 23.0, p.z);
float2 q = float2(abs(N.x) > abs(N.y) ? p.y : p.x, p.z);
float2 cell = floor(float2(q.x * 0.55, q.y * 0.9)), f = frac(float2(q.x * 0.55, q.y * 0.9)); f = f * f * (3.0 - 2.0 * f);
#define H(c) frac(sin(dot(c, float2(12.9898, 78.233))) * 43758.5453)
float patchy = lerp(lerp(H(cell), H(cell + float2(1, 0)), f.x), lerp(H(cell + float2(0, 1)), H(cell + float2(1, 1)), f.x), f.y);
#undef H
float hoop = 1.0 - 0.55 * (1.0 - smoothstep(0.05, 0.08, abs(frac(p.z / 3.6) - 0.5))), soot = lerp(1.0, 0.35, smoothstep(34.0, 58.0, p.z));
return lerp(0.3, lerp(0.85, 0.15 * (0.65 + 0.7 * patchy) * hoop * soot, far), Day);"""),
    "run": ((("T", 1), ("Phase", 1)), 1, "return 0.16 + 1.5 * smoothstep(0.55, 1.0, frac(T * 0.55 + Phase));"),
    "byday": ((("Day", 1), ("Left", 1)), 1, "return lerp(1.0, Left, saturate(Day * 1.4));"),
    "blink": ((("T", 1), ("Phase", 1)), 1, "return smoothstep(-0.1, 0.5, sin(T * 2.1 + Phase));"),
    "wind": ((("T", 1), ("Place", 3), ("Much", 1)), 3, """
float a = sin(T * 1.3 + Place.x * 0.004 - Place.y * 0.007) + 0.5 * sin(T * 2.9 - Place.y * 0.017);
return float3(a * 6.0 * Much, 0.0, a * 2.0 * Much);"""),
    # Bare walls with a measure on them: thin lines every metre, strong ones every five. Place in centimetres
    "measure": ((("Place", 3), ("N", 3), ("Tone", 1)), 3, """
float3 n = abs(N);
float2 p = (n.z > 0.6 ? Place.xy : n.x > n.y ? Place.yz : Place.xz) * 0.01;
float2 e = max(fwidth(p), 0.0001) * 0.8, a = abs(frac(p - 0.5) - 0.5), b = abs(frac(p * 0.2 - 0.5) - 0.5) * 5.0;
float2 thin = 1.0 - smoothstep(float2(0.008, 0.008), 0.008 + e, a), wide = 1.0 - smoothstep(float2(0.022, 0.022), 0.022 + e, b);
float dim = saturate(1.0 - max(e.x, e.y) * 2.5);
return Tone * (1.0 - 0.30 * max(thin.x, thin.y) * dim - 0.45 * max(wide.x, wide.y)) * float3(1.0, 1.0, 1.02);"""),
}
# The sky of every hour: the night above when Day is 0, else grey clouds. Day and Warm (the glow of a low sun on the horizon) 0 to 1, Sun the way to it
DAY_SKY = """
struct FNight { float3 Main(float3 V, float T, float Bolt, float Dir) { %s } };
FNight S;
float3 night = S.Main(V, T, Bolt, Dir);
float y = max(V.z, 0.0), c = 0.0;
float2 q = V.xy / (y + 0.30);
float3 often = float3(0.9, 2.3, 5.6), much = float3(0.52, 0.31, 0.17), drift = float3(0.010, -0.014, 0.018);
for (int o = 0; o < 3; o++) {
	float2 p = q * often[o] + T * drift[o], i = floor(p), f = frac(p);
	f = f * f * (3.0 - 2.0 * f);
	float s = 0.0;
	for (int k = 0; k < 4; k++) {
		float2 e = float2(k %% 2, k / 2), g = frac((i + e) * float2(123.34, 456.21));
		g += dot(g, g + 45.32);
		s += frac(g.x * g.y) * lerp(1.0 - f.x, f.x, e.x) * lerp(1.0 - f.y, f.y, e.y);
	}
	c += s * much[o];
}
c = smoothstep(0.18, 0.82, c);
float up = smoothstep(0.0, 0.7, y);
float3 grey = lerp(float3(0.29, 0.31, 0.335), float3(0.155, 0.18, 0.22), up) * (0.55 + 0.95 * c);
float near = saturate(dot(V, Sun));
grey += float3(0.30, 0.28, 0.24) * pow(near, 14.0) * (0.35 + 0.5 * c);
grey = lerp(grey, float3(1.25, 0.50, 0.22) * (0.35 + 0.9 * c), Warm * exp(-y * 2.6) * (0.40 + 0.60 * pow(0.5 + 0.5 * dot(normalize(V.xy + 1e-4), normalize(Sun.xy + 1e-4)), 2.0)));
float a = atan2(V.y, V.x) * 13.0, i = floor(a), f = frac(a);
float2 one = frac(float2(i, 3.0) * float2(123.34, 456.21)), two = frac(float2(i, 8.0) * float2(123.34, 456.21));
one += dot(one, one + 45.32); two += dot(two, two + 45.32);
float high = 0.05 + 0.085 * frac(one.x * one.y) + 0.05 * step(0.8, frac(two.x * two.y)) * step(0.3, f) * step(f, 0.6);
if (V.z < high) grey = lerp(float3(0.17, 0.183, 0.205), float3(0.25, 0.265, 0.29), saturate(1.0 - V.z / high) * 0.8);
return lerp(night, grey * Day, saturate(Day * 6.0)) + night * (1.0 - saturate(Day * 2.0)) * saturate(Day * 6.0);
"""
CODE["day_sky"] = ((("V", 3), ("T", 1), ("Bolt", 1), ("Dir", 1), ("Day", 1), ("Warm", 1), ("Sun", 3)), 3, DAY_SKY % CODE["sky"][2].strip())
NEON = ("M_NeonRed", "M_NeonAmber", "M_NeonTeal", "M_PR_NeonGreen")
WINDOWS = ("M_BldBlindLit", "M_BldRoom", "M_BldDrapeLit", "M_BldWallLit", "M_BldShadow", "M_BldPrism", "M_BldPrismDim", "M_BldBlock")
CAR = {"M_VhBeam": 0, "M_VhLens": 0, "M_VhPark": 0, "M_VhTail": 1, "M_VhBeacon": 2}  # lamps of the cars: which number of the car switches them
NIGHT = "T_Drops", "T_Splash", "T_Puff", "T_WaySigns_C", "T_WaySigns_R", "T_WayTone_C", "T_WayTone_R", "T_Crew"  # pictures of Art/unreal/town


def make(man, tex, stock):
    """All of them. man: nr_plan.made(). tex: the pictures by name. stock: the ordinary materials by slot, from nr_assets. Returns slot -> material for models of the town only, and name -> material for the rest."""
    import unreal
    import nr_assets as art
    from nr_assets import MEL, feed, node, scalar, times, wire
    HOME = f"{art.GAME}/Town"
    LC = unreal.LinearColor

    def code(m, name, **come):
        """A box with shader code; everything in `come` goes into the input of the same name."""
        row, wide, text = CODE[name]
        ins = []
        for n, _ in row:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", n)
            ins.append(i)
        kind = unreal.CustomMaterialOutputType
        x = node(m, "Custom", code=text.strip(), inputs=ins, description=name, output_type={1: kind.CMOT_FLOAT1, 2: kind.CMOT_FLOAT2, 3: kind.CMOT_FLOAT3}[wide])
        if set(come) != {n for n, _ in row}:
            raise RuntimeError(f"{name} wants {[n for n, _ in row]}")
        for n, a in come.items():
            wire(a, x, n)
        return x

    own = lambda m, i, v=1.0, name="Data": scalar(m, f"{name}{i}", v, use_custom_primitive_data=True, primitive_data_index=i)  # a number the game writes on the thing

    def four(m, i):
        """Four numbers the game writes on the thing, from place i on."""
        x = own(m, i, 0.0)
        for k in (1, 2, 3):
            both = wire(x, node(m, "AppendVector"), "A")
            x = wire(own(m, i + k, 0.0), both, "B")
        return x

    each = lambda m, i, v: wire(node(m, "PerInstanceCustomData", data_index=i, const_default_value=v), node(m, "VertexInterpolator"))  # a number every copy has for itself. The corners know it, so they hand it to the picture points, as in nr_hands.py
    mask = lambda m, a, c: wire(a, node(m, "ComponentMask", r="r" in c, g="g" in c, b="b" in c, a=False))
    colour = lambda m, *c: node(m, "Constant3Vector", constant=LC(*c, 1))
    corner = lambda m, **k: node(m, "TextureCoordinate", **k)
    shown = lambda m, name, kind, uv=None: (lambda x: wire(uv, x) and x if uv else x)(node(m, "TextureSample", texture=tex[name], sampler_type=getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_" + kind)))
    nanite = lambda m: MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE)
    copies = lambda m: MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    glowing = lambda m, blend="ADDITIVE": art.put(m, blend_mode=getattr(unreal.BlendMode, "BLEND_" + blend), shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    tint = lambda m: node(m, "VectorParameter", parameter_name="Color", default_value=LC(1, 1, 1, 1))

    def window(m, t):
        lit, c = code(m, "window", UV=corner(m), Seed=each(m, 0, .37)), tint(m)
        glow = scalar(m, "Glow", .5)
        feed(code(m, "dayglass", C=times(m, c, lit), Glow=glow), "BASE_COLOR")
        feed(code(m, "gloss", Glow=glow), "ROUGHNESS")
        feed(times(m, times(m, c, glow), lit), "EMISSIVE_COLOR")
        nanite(m), copies(m)

    def brick(m, t):
        c = times(m, times(m, art.picture(m, "BaseMap", t["T_Brick_C"], "COLOR"), tint(m)), code(m, "brick", Seed=each(m, 0, .37), P=place(m)))
        feed(c, "BASE_COLOR")
        feed(times(m, art.picture(m, "RoughMap", t["T_Brick_R"], "MASKS"), scalar(m, "Roughness", 1.0), "R"), "ROUGHNESS")
        flat = wire(art.picture(m, "NormalMap", t["T_Brick_N"], "NORMAL"), node(m, "LinearInterpolate", const_alpha=.5))  # half as deep: beside a lamp the edges of the bricks glared white
        feed(wire(node(m, "Constant3Vector", constant=LC(0, 0, 1, 1)), flat, "B"), "NORMAL")
        nanite(m), copies(m)

    def ghost(m, t):
        feed(code(m, "ghost", Brick=art.picture(m, "BaseMap", t["T_Brick_C"], "COLOR"), C=tint(m), P=place(m)), "BASE_COLOR")
        feed(scalar(m, "Roughness", .9), "ROUGHNESS")
        feed(wire(node(m, "Constant3Vector", constant=LC(0, 0, 1, 1)), wire(art.picture(m, "NormalMap", t["T_Brick_N"], "NORMAL"), node(m, "LinearInterpolate", const_alpha=.5)), "B"), "NORMAL")
        nanite(m), copies(m)

    def neon(m, t):
        c = tint(m)
        feed(code(m, "tube", C=c, Lit=own(m, 0)), "BASE_COLOR")
        feed(node(m, "Constant", r=.3), "ROUGHNESS")
        feed(times(m, times(m, c, scalar(m, "Glow", 12.0)), code(m, "neon", T=node(m, "Time"), Seed=each(m, 0, .5), Fl=own(m, 0))), "EMISSIVE_COLOR")
        nanite(m), copies(m)

    def carlamp(which):
        def graph(m, t):
            c = tint(m)
            feed(wire(c, node(m, "Multiply", const_b=.35)), "BASE_COLOR")
            feed(node(m, "Constant", r=.15), "ROUGHNESS")
            feed(times(m, times(m, c, scalar(m, "Glow", 1.0)), own(m, which, 0.0)), "EMISSIVE_COLOR")
        return graph

    def sky(m, t):
        art.put(m, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, is_sky=True)
        ahead = wire(node(m, "CameraVectorWS"), node(m, "Multiply", const_b=-1.0))
        way = mask(m, four(m, 4), "rgb")
        feed(code(m, "day_sky", V=ahead, T=node(m, "Time"), Bolt=own(m, 0, 0.0), Dir=own(m, 1, .6), Day=own(m, 2, 0.0), Warm=own(m, 3, 0.0), Sun=way), "EMISSIVE_COLOR")

    def place(m):
        """Where in the world, as plain numbers: Unreal 5 hands the bare node to shader code as a type of its own that has no .xy, and the material would not compile."""
        return wire(node(m, "WorldPosition"), node(m, "TruncateLWC"))

    def seen(m):
        return dict(N=node(m, "VertexNormalWS"), V=node(m, "CameraVectorWS"))

    def drops(m, t):
        glowing(m)
        fall = node(m, "AppendVector")
        wire(node(m, "Constant", r=0.0), fall, "A")
        wire(wire(own(m, 0, 0.0), node(m, "Multiply", const_b=-1 / 3)), fall, "B")
        uv = wire(corner(m), node(m, "Add"))
        wire(fall, uv, "B")
        look = code(m, "drop", **seen(m), Deep=node(m, "PixelDepth"), Much=each(m, 0, 1.0), Warm=each(m, 1, 0.0), Strong=own(m, 1), Place=place(m), Car=four(m, 18), **{f"R{i}": four(m, 2 + i * 4) for i in range(4)})
        feed(times(m, look, shown(m, "T_Drops", "COLOR", uv), "", "R"), "EMISSIVE_COLOR")
        copies(m)

    def soft(picture, much):
        def graph(m, t):
            glowing(m)
            feed(times(m, times(m, shown(m, picture, "COLOR"), each(m, 0, 0.0)), colour(m, *much)), "EMISSIVE_COLOR")
            copies(m)
        return graph

    def smoke(m, t):
        """Dark smoke has to cover what lies behind it."""
        glowing(m, "TRANSLUCENT")
        tone = each(m, 1, .1)
        feed(times(m, colour(m, .9, .92, 1.0), tone), "EMISSIVE_COLOR")
        feed(times(m, shown(m, "T_Puff", "COLOR"), each(m, 0, 0.0), "R"), "OPACITY")
        copies(m)

    def beam(m, t):
        glowing(m)
        feed(code(m, "beam", **seen(m), Up=mask(m, corner(m), "g"), Place=place(m), T=node(m, "Time"), On=own(m, 0)), "EMISSIVE_COLOR")

    def pane(m, t):
        """Takes the place of the glass while he sits inside. The game writes how much it rains as the fourth number of the car."""
        glowing(m)
        space = unreal.MaterialPositionTransformSource
        at = wire(node(m, "WorldPosition"), node(m, "TransformPosition", transform_source_type=space.TRANSFORMPOSSOURCE_WORLD, transform_type=space.TRANSFORMPOSSOURCE_LOCAL))
        feed(code(m, "pane", At=at, T=node(m, "Time"), Rain=own(m, 3, 0.0)), "EMISSIVE_COLOR")

    def cellpane(m, t):
        """Rain on the glass of the cell window, lit by the lamp across the street."""
        glowing(m)
        space = unreal.MaterialPositionTransformSource
        at = wire(node(m, "WorldPosition"), node(m, "TransformPosition", transform_source_type=space.TRANSFORMPOSSOURCE_WORLD, transform_type=space.TRANSFORMPOSSOURCE_LOCAL))
        feed(code(m, "cellpane", At=at, T=node(m, "Time")), "EMISSIVE_COLOR")

    def dust(m, t):
        glowing(m)
        glint = mask(m, corner(m), "r")
        feed(code(m, "dust", Glint=glint, T=node(m, "Time"), On=own(m, 0)), "EMISSIVE_COLOR")
        feed(code(m, "float", Glint=glint, T=node(m, "Time")), "WORLD_POSITION_OFFSET")

    way = man.get("ways", {"glow": 1.0, "sign_glow": 1.0})

    def paint(kind):
        """Plain parts of the signs: colour and glow stand in one small picture, the number that starts a blinking lamp in the other corner."""
        def graph(m, t):
            tone, shine = shown(m, "T_WayTone_C", "COLOR"), shown(m, "T_WayTone_R", "LINEAR_COLOR")
            phase = wire(mask(m, corner(m), "g"), node(m, "OneMinus"))
            power = wire(times(m, shine, shine, "R", "R"), node(m, "Multiply", const_b=way["glow"]))
            more = {"Run": lambda: code(m, "run", T=node(m, "Time"), Phase=phase), "Blink": lambda: code(m, "blink", T=node(m, "Time"), Phase=phase), "Uplit": lambda: code(m, "uplit", N=node(m, "PixelNormalWS"), V=node(m, "CameraVectorWS")), "Neon": lambda: own(m, 0)}.get(kind)
            if more:
                power = times(m, power, more())
            power = times(m, power, code(m, "byday", Day=own(m, 7, 0.0), Left=node(m, "Constant", r=.06 if kind == "Uplit" else .25)))
            feed(times(m, tone, code(m, "uplitday", Place=place(m), N=node(m, "VertexNormalWS"), Day=own(m, 7, 0.0)), "RGB") if kind == "Uplit" else tone, "BASE_COLOR", "" if kind == "Uplit" else "RGB")
            feed(node(m, "Constant", r=.55), "ROUGHNESS")
            feed(times(m, tone, power, "RGB"), "EMISSIVE_COLOR")
            nanite(m)  # before anything moves: Unreal 5.8 makes shaders at once here, and stops when the material moves its corners but is not compiled anew yet
            if kind == "Wind":
                feed(code(m, "wind", T=node(m, "Time"), Place=place(m), Much=phase), "WORLD_POSITION_OFFSET")
        return graph

    def painted(m, t):
        c, shine = shown(m, "T_WaySigns_C", "COLOR"), shown(m, "T_WaySigns_R", "MASKS")
        feed(c, "BASE_COLOR", "RGB")
        feed(node(m, "Constant", r=.6), "ROUGHNESS")
        feed(times(m, c, times(m, wire(times(m, shine, shine, "R", "R"), node(m, "Multiply", const_b=way["sign_glow"])), code(m, "byday", Day=own(m, 7, 0.0), Left=node(m, "Constant", r=.15))), "RGB"), "EMISSIVE_COLOR")
        nanite(m)

    def crew(m, t):
        """The old photograph in the Comet, behind glass."""
        feed(shown(m, "T_Crew", "COLOR"), "BASE_COLOR", "RGB")
        feed(node(m, "Constant", r=.22), "ROUGHNESS")
        nanite(m)

    def chalk(m, t):
        art.put(m, blend_mode=unreal.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.04)
        feed(colour(m, .40, .39, .35), "BASE_COLOR")
        feed(node(m, "Constant", r=.95), "ROUGHNESS")
        feed(shown(m, "T_WaySigns_C", "COLOR"), "OPACITY_MASK", "G")

    def measure(m, t):
        feed(code(m, "measure", Place=place(m), N=node(m, "VertexNormalWS"), Tone=own(m, 0, .35)), "BASE_COLOR")
        feed(wire(own(m, 1, 0.0), wire(node(m, "Constant", r=.06), wire(node(m, "Constant", r=.85), node(m, "LinearInterpolate"), "A"), "B"), "Alpha"), "ROUGHNESS")  # the second number: wet
        copies(m)

    def earth(m, t):
        feed(colour(m, .0035, .0034, .004), "BASE_COLOR")
        feed(node(m, "Constant", r=1.0), "ROUGHNESS")

    def parent(name, graph):
        """As art.parent, but in the folder of the town, and made again when the code or a number in it changes."""
        import hashlib
        import inspect
        a = art.asset(name, HOME, unreal.Material, unreal.MaterialFactoryNew())
        mark = art.RECIPE + hashlib.md5((inspect.getsource(make) + repr(CODE) + repr(sorted((k, v) for k, v in way.items() if k in ("glow", "sign_glow")))).encode()).hexdigest()
        if not art.signed(a, mark):
            MEL.delete_all_material_expressions(a)
            graph(a, tex)
            MEL.recompile_material(a)
            art.sign(a, mark)
        return a

    out, bad = {}, []
    graphs = {"M_TwnRain": drops, "M_TwnSplash": soft("T_Splash", (.075, .085, .10)), "M_TwnPuff": soft("T_Puff", (.10, .10, .115)), "M_TwnSmoke": smoke, "M_TwnPaneRain": pane, "M_TwnCellPane": cellpane, "M_TwnCrew": crew, "M_TwnBeam": beam, "M_TwnDust": dust, "M_TwnSky": sky, "M_TwnMeasure": measure, "M_TwnEarth": earth,
              "M_TwnWaySign": painted, "M_TwnWayChalk": chalk, "M_TwnWindow": window, "M_TwnBrick": brick, "M_TwnGhost": ghost, "M_TwnNeon": neon, **{f"M_TwnCarLamp{i}": carlamp(i) for i in sorted(set(CAR.values()))},
              **{"M_TwnWay" + k: paint(k) for k in ("Paint", "Run", "Uplit", "Blink", "Wind", "Neon")}}
    for name, graph in graphs.items():
        try:
            out[name] = parent(name, graph)
        except Exception as e:
            bad.append(f"{name} ({e})")
    art.tally("looks", len(graphs), bad)

    def child(slot, base):
        v = man["materials"][slot]
        i = art.asset("MI_Twn" + slot[1:], HOME, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mark = art.RECIPE + base + repr(sorted(v.items()))
        if not art.signed(i, mark):
            MEL.set_material_instance_parent(i, out[base])
            MEL.set_material_instance_vector_parameter_value(i, "Color", LC(*v["color"], 1))
            for key, k in (("Glow", "glow"), ("Roughness", "roughness")):
                if (key == "Glow") != (base in ("M_TwnBrick", "M_TwnGhost")):
                    MEL.set_material_instance_scalar_parameter_value(i, key, v[k])
            MEL.update_material_instance(i)
            art.sign(i, mark)
        return i

    swap, bad = {}, []
    for slot, v in man["materials"].items():
        base = "M_TwnNeon" if slot in NEON else "M_TwnWindow" if slot in WINDOWS else "M_TwnBrick" if v.get("texture") == "Brick" else "M_TwnGhost" if slot.startswith("M_TwnAd") else f"M_TwnCarLamp{CAR[slot]}" if slot in CAR else ""
        if base in out:
            try:
                swap[slot] = child(slot, base)
            except Exception as e:
                bad.append(f"{slot} ({e})")
    art.tally("look_children", len(swap) + len(bad), bad)
    return swap, out
