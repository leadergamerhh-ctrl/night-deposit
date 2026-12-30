// The first shot of the opening, all of it: a wall in the rain, the sign, the puddle and the nickel that falls into it.
// A copy of the shader in Web/src/title.js; the nickel is new here, because it cannot stand in front of a flat page.
// Content/Python/nr_screen.py puts this text between "struct FShot {" and "};" and calls Main. Art/unreal/screen/look.py shows the same text in a browser.
float Chance(float2 p) { return frac(sin(dot(p, float2(41.3, 289.1))) * 43758.5); }
float Cloud(float2 p) { float2 i = floor(p); float2 f = frac(p); f = f * f * (3.0 - 2.0 * f); return lerp(lerp(Chance(i), Chance(i + float2(1.0, 0.0)), f.x), lerp(Chance(i + float2(0.0, 1.0)), Chance(i + float2(1.0, 1.0)), f.x), f.y); }

float3 Wall(Texture2D Sign, SamplerState SignSampler, float2 p, float Time, float On, float Shape, float Calm, float Lod) // bricks, the light of a window, and the sign
{
	float2 b = float2(p.x * 7.5, p.y * 17.0);
	b.x += 0.5 * fmod(abs(floor(b.y)), 2.0);
	float2 f = frac(b);
	float2 i = floor(b);
	float Brick = smoothstep(0.0, 0.07, f.x) * smoothstep(1.0, 0.93, f.x) * smoothstep(0.0, 0.14, f.y) * smoothstep(1.0, 0.86, f.y);
	float t = 0.5 + 0.5 * Chance(i);
	float3 c = float3(0.013, 0.0125, 0.016) * t * (0.35 + 0.65 * Brick);
	float2 q = float2(p.x / (min(Shape, 2.1) * 0.86) + 0.5, (p.y - 0.70) / (min(Shape, 2.1) * 0.86 * 0.25) + 0.5);
	float3 m = float3(0.0, 0.0, 0.0);
	if (q.x > 0.0 && q.x < 1.0 && q.y > 0.0 && q.y < 1.0) { m = Texture2DSampleLevel(Sign, SignSampler, float2(q.x, 1.0 - q.y), Lod).rgb; }
	float K = smoothstep(0.7710, 0.7830, q.x) * smoothstep(0.8499, 0.8379, q.x); // the S has a loose wire: seen from second 5.4 on, the sign is there until 6.4
	float W = smoothstep(0.4166, 0.4406, q.x); // DEPOSIT wakes after NIGHT
	float Bad = (1.0 - Calm) * step(0.72, sin((Time + 2.7) * 0.9) + 0.35 * sin((Time + 2.7) * 2.3)) * step(0.45, Chance(float2(floor(Time * 13.0), 3.0)));
	float Lit = On * (1.0 - K * Bad * 0.93);
	if (On < 1.0) { Lit *= lerp(step(0.42, Chance(float2(floor(Time * 21.0), 1.0))), step(0.55, On) * step(0.42, Chance(float2(floor(Time * 24.0), 7.0))), W); }
	c += float3(1.0, 0.045, 0.05) * (m.g * 1.15 + m.r * 2.4) * Lit + float3(1.0, 0.55, 0.45) * m.b * 2.2 * Lit + float3(0.016, 0.017, 0.022) * m.r * (1.0 - Lit * 0.9);
	float d = length(float2(q.x - 0.5, (q.y - 0.5) * 0.34));
	c += float3(1.0, 0.045, 0.05) * On * 0.16 * exp(-d * d * 9.0) * (0.45 + 0.55 * Brick) * t;
	float w = length((p - float2(-Shape * 0.44, 0.98)) * float2(1.0, 0.8)) * 2.4;
	c += float3(1.0, 0.6, 0.28) * 0.05 * exp(-w * w) * (0.5 + 0.5 * Brick);
	return c;
}

float3 Rings(float2 p, float Time) // rain on the puddle. xy: how the water leans, z: how high it stands
{
	float2 g = float2(0.0, 0.0);
	float s = 0.0;
	for (int k = 0; k < 3; k++)
	{
		float n = float(k);
		float2 q = p * (3.2 + n * 1.7) + n * 17.0;
		float2 i = floor(q);
		for (int y = -1; y < 2; y++)
		{
			for (int x = -1; x < 2; x++)
			{
				float2 o = i + float2(float(x), float(y));
				float T = Time * 0.62 + Chance(o + n * 3.0) * 9.0;
				float e = floor(T);
				float l = frac(T);
				float2 d = q - (o + 0.2 + 0.6 * float2(Chance(o + e), Chance(o - e * 1.3)));
				float r = length(d);
				float a = (r - l * 1.5) * 6.0;
				float w = sin((r - l * 1.5) * 26.0) * exp(-a * a) * (1.0 - l);
				g += normalize(d + 0.0001) * w;
				s += w;
			}
		}
	}
	return float3(g, s);
}

float3 Turned(float3 v, float3 a) // about x, then y, then z, backwards
{
	float3 s = sin(a);
	float3 c = cos(a);
	v = float3(v.x, c.x * v.y + s.x * v.z, c.x * v.z - s.x * v.y);
	v = float3(c.y * v.x - s.y * v.z, v.y, c.y * v.z + s.y * v.x);
	return float3(c.z * v.x + s.z * v.y, c.z * v.y - s.z * v.x, v.z);
}

float4 Nickel(Texture2D Coin, SamplerState CoinSampler, float2 v, float3 At, float3 Spin, float On) // v: place on the picture, one unit is its height. The eye sits 3 in front and sees 34 degrees
{
	float3 o = Turned(float3(0.0, 0.0, 3.0) - At, Spin);
	float3 d = Turned(normalize(float3(v * 0.61146, -1.0)), Spin);
	float t = 99.0;
	float3 n = float3(0.0, 0.0, 1.0);
	float Tone = 0.7;
	float Side = sign(o.z);
	float a = (Side * 0.0186 - o.z) / (abs(d.z) < 0.0001 ? 0.0001 : d.z);
	float2 h = o.xy + d.xy * a;
	if (a > 0.0 && dot(h, h) < 0.0441)
	{
		t = a;
		float2 u = h / 0.42;
		float3 m = Texture2DSampleLevel(Coin, CoinSampler, float2(Side > 0.0 ? 0.25 + u.x * 0.5 : 0.75 - u.x * 0.5, 0.5 - u.y), 1.0).rgb;
		n = normalize(float3((m.r - 0.502) * 2.0 * Side, (m.g - 0.502) * 2.0, Side * 0.8));
		Tone = m.b;
	}
	float A = dot(d.xy, d.xy);
	float B = dot(o.xy, d.xy);
	float D = B * B - A * (dot(o.xy, o.xy) - 0.0441);
	if (D > 0.0)
	{
		a = (-B - sqrt(D)) / max(A, 0.00001);
		float3 e = o + d * a;
		if (a > 0.0 && a < t && abs(e.z) < 0.0186) { t = a; n = float3(normalize(e.xy), 0.0); Tone = 0.45 + 0.35 * step(0.5, frac(atan2(e.y, e.x) * 19.1)); }
	}
	if (t > 98.0) { return float4(0.0, 0.0, 0.0, 0.0); }
	float3 p = o + d * t;
	float3 c = float3(0.0, 0.0, 0.0);
	for (int k = 0; k < 3; k++)
	{
		float3 L = Turned((k == 0 ? float3(1.6, 1.4, 2.4) : k == 1 ? float3(-2.0, 0.4, 1.0) : float3(0.0, -1.4, 1.2)) - At, Spin) - p;
		float3 Hue = k == 0 ? float3(17.0, 15.0, 13.0) : k == 1 ? float3(3.0 + On * 6.0, 0.5, 0.7) : float3(1.6, 2.6, 4.6);
		float Far = dot(L, L);
		L = normalize(L);
		float3 M = normalize(L - d);
		float S = saturate(dot(n, M));
		c += Hue / (1.0 + Far) * (saturate(dot(n, L)) * 0.05 + (pow(S, 90.0) * 1.5 + pow(S, 14.0) * 0.16) * saturate(dot(n, L) * 3.0));
	}
	float3 R = reflect(d, n);
	c += float3(0.10, 0.12, 0.16) * smoothstep(-0.2, 0.9, R.y) + float3(0.05, 0.045, 0.04) * smoothstep(0.55, 0.75, sin(R.x * 5.0 + R.y * 3.0));
	return float4(c * float3(0.62, 0.63, 0.66) * (0.25 + Tone), 1.0);
}

float3 Main(Texture2D Sign, SamplerState SignSampler, Texture2D Coin, SamplerState CoinSampler, float2 Uv, float Time, float On, float Hit, float Shape, float Calm, float Zoom, float Lod, float4 At, float3 Spin, float Fine)
{
	float Edge = 0.40; // where the wall stands in the puddle
	float2 u0 = float2(Uv.x, 1.0 - Uv.y);
	float2 u = (u0 - float2(0.5, 0.40)) * Zoom + float2(0.5, 0.40);
	float2 p = float2((u.x - 0.5) * Shape, u.y);
	float3 c;
	if (u.y > Edge) { c = Wall(Sign, SignSampler, p, Time, On, Shape, Calm, Lod); }
	else
	{
		float z = 0.16 / (Edge - u.y + 0.045);
		float2 w = float2(p.x * z * 1.5, z * 2.0);
		float3 r = Rings(w, Time);
		float2 g = r.xy;
		if (Hit > 0.0 && Hit < 7.0)
		{
			float2 d = w - float2(0.0, 1.33333);
			float R = length(d);
			for (int k = 0; k < 3; k++)
			{
				float T = Hit - float(k) * 0.16;
				if (T > 0.0) { float e = R - T * 0.95; g += normalize(d + 0.0001) * sin(e * 22.0) * exp(-e * e * 16.0) * exp(-T * 0.75) * 2.6; }
			}
		}
		float2 q = float2(p.x + g.x * 0.020 / z + (Cloud(w * 9.0) - 0.5) * 0.006, Edge + (Edge - u.y) * 1.42 + g.y * 0.030 / z);
		float Shore = smoothstep(0.36, 0.6, Cloud(w * float2(0.55, 0.8) + 4.0) + 0.36 * smoothstep(1.4, 0.2, abs(p.x)));
		float Low = 1.0 - saturate((Edge - u.y) * 2.2);
		float3 a = Wall(Sign, SignSampler, q, Time, On, Shape, Calm, Lod + 0.7) * (0.30 + 0.70 * Low * Low) * 1.05 + float3(0.004, 0.006, 0.011);
		float Rough = Cloud(w * 24.0) * 0.5 + Cloud(w * 60.0) * 0.5;
		float x = p.x / (Shape * 0.5);
		float3 s = float3(0.012, 0.012, 0.014) * (0.4 + Rough) + float3(1.0, 0.05, 0.05) * On * 0.035 * exp(-x * x) * Rough * (1.0 - (Edge - u.y) * 1.5);
		c = lerp(s, a, 0.18 + 0.82 * Shore) + float3(0.35, 0.42, 0.55) * max(r.z, 0.0) * 0.05;
	}
	c += float3(0.45, 0.55, 0.75) * 0.004 * smoothstep(0.12, 0.0, abs(u.y - Edge));
	if (At.w > 0.5) // the nickel, four looks for each dot so that its edge is smooth
	{
		float2 v = float2((u0.x - 0.5) * Shape, u0.y - 0.5);
		float2 m = At.xy / (3.0 - At.z) / 0.61146;
		if (length(v - m) < 0.14)
		{
			float4 s = float4(0.0, 0.0, 0.0, 0.0);
			for (int k = 0; k < 4; k++) { s += Nickel(Coin, CoinSampler, v + (float2(fmod(float(k), 2.0), floor(float(k) * 0.5)) - 0.5) * 0.5 * Fine, At.xyz, Spin, On) * 0.25; }
			c = c * (1.0 - s.a) + s.rgb;
		}
	}
	for (int k = 0; k < 3; k++) // rain, three sheets of it
	{
		float n = float(k);
		float x = u.x * (90.0 + n * 70.0) * Shape * 0.6 + u.y * 3.0;
		float a = Chance(float2(floor(x), n));
		float y = frac(u.y * (1.1 - n * 0.2) + Time * (1.9 + a * 0.8 + n * 0.3) + a * 13.0);
		float l = smoothstep(0.10, 0.0, y) * step(0.70, a) * smoothstep(0.5, 0.2, abs(frac(x) - 0.5));
		c += lerp(float3(0.30, 0.38, 0.52), float3(0.9, 0.15, 0.16), On * 0.35) * l * (0.05 - n * 0.011);
	}
	// the film of the browser: exposure, its curve, a little less colour, darker corners
	c *= (1.75 + On * 0.35) * 0.8 * 1.25;
	c = saturate(c * (2.51 * c + 0.03) / (c * (2.43 * c + 0.59) + 0.14));
	float l = dot(c, float3(0.3, 0.59, 0.11));
	c = lerp(c, lerp(l * float3(0.90, 0.98, 1.12), c, smoothstep(0.0, 0.35, l)), 0.35);
	return c * (1.0 - smoothstep(0.38, 1.05, length(float2((u0.x - 0.5) * min(Shape, 1.8), u0.y - 0.5))) * 0.62);
}
