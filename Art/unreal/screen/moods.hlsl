// What he feels, over the finished picture: a hurt, gas or a steady aim, the mask coming down, rain in the eye, speed, and the black and white film in which red stays.
// A copy of the last shader in Web/src/gfx.js. Content/Python/nr_screen.py puts this text between "struct FMood {" and "};" and calls Main. Look(uv) is the picture behind; nr_screen.py and look.py each say how to read it.
float Chance(float2 p, float Time) { return frac(sin(dot(p, float2(12.99, 78.23)) + Time * 7.0) * 43758.5); }

float Hole(float2 p) // the eyes of the mask: below 0 inside
{
	p.x = abs(p.x) - 0.335;
	p.x *= 0.92;
	p.y += p.x * 0.16;
	float2 q = abs(p) / float2(0.245, 0.150);
	return pow(pow(q.x, 2.5) + pow(q.y, 2.2), 0.42) - 1.0;
}

float3 Main(float2 Uv, float Time, float Shape, float Hurt, float Noir, float Focus, float Mask, float Wet, float Rush, float Grain)
{
	float2 u = float2(Uv.x, 1.0 - Uv.y);
	float2 d = (u - 0.5) * float2(Shape, 1.0);
	float r = length(d * float2(min(1.0, 1.78 / Shape), 1.0));
	float2 w = u;
	if (Wet > 0.01) // drops run down the eye
	{
		for (int k = 0; k < 2; k++)
		{
			float2 g = float2(u.x * Shape, u.y) * (5.0 + float(k) * 4.0);
			float2 i = floor(g);
			float n = frac(sin(dot(i, float2(41.3, 289.1))) * 43758.5);
			float l = frac(Time * 0.09 + n * 7.0);
			float2 c0 = g - i - 0.25 - 0.5 * float2(n, frac(n * 17.0) + 0.4 * (1.0 - l) - 0.2);
			float R = 0.13 * n * smoothstep(1.0, 0.55, l) * step(0.72, n);
			if (R > 0.004) { w -= c0 * (1.0 - smoothstep(R * 0.4, R, length(c0))) * 0.10 * Wet; }
		}
	}
	float2 a = (w - 0.5) * r * (Hurt * 0.012 + Rush * 0.006 + Wet * 0.002);
	float3 c = float3(Look(w + a).r, Look(w).g, Look(w - a).b);
	if (Focus > 0.01)
	{
		float3 s = float3(0.0, 0.0, 0.0);
		for (int i = 0; i < 8; i++) { float g = float(i) * 0.785; s += Look(w + float2(cos(g) / Shape, sin(g)) * 0.0115 * Focus); }
		c = lerp(c, s / 8.0, saturate(Focus) * smoothstep(0.22, 0.5, r));
	}
	if (Rush > 0.01)
	{
		float3 s = c;
		for (int i = 1; i < 7; i++) { s += Look(w - (w - 0.5) * float(i) * 0.012 * Rush); }
		c = lerp(c, s / 7.0, smoothstep(0.16, 0.6, r) * Rush);
	}
	float l = dot(c, float3(0.3, 0.59, 0.11));
	float Red = smoothstep(0.12, 0.4, c.r - max(c.g, c.b) * 1.35);
	float Film = pow(max(l, 0.0), 1.08) * 1.12;
	c = lerp(c, lerp(float3(Film, Film, Film), float3(c.r * 1.15, c.g * 0.35, c.b * 0.35), Red), Noir);
	c *= 1.0 - smoothstep(0.38, 1.05, r) * max(Noir * 0.5, Focus * 0.3);
	c = lerp(c, float3(0.32, 0.01, 0.015) * (0.4 + l), Hurt * smoothstep(0.12, 0.8, r));
	if (Mask > 0.001) // he pulls it down over his face: dark cloth, and then the two holes come close
	{
		float S = lerp(0.36, 2.7, smoothstep(0.45, 1.0, Mask));
		float y = lerp(1.7, 0.0, smoothstep(0.0, 0.34, Mask));
		float e = Hole(float2(d.x, d.y - y) / S);
		float x = smoothstep(-0.03, 0.05, e) * smoothstep(1.02, 0.86, Mask);
		float Lip = smoothstep(0.34, 0.0, e);
		float3 k = float3(0.030, 0.026, 0.024) * (0.45 + 0.55 * Chance(floor(float2(d.x, d.y - y) / S * 260.0), 0.0)) * (0.35 + Lip * 1.6) + float3(0.55, 0.42, 0.28) * Lip * Lip * 0.10;
		c = lerp(c, k, x * step(d.y - y, 1.35 * S));
		c *= 1.0 - 0.35 * smoothstep(-0.35, 0.0, e) * smoothstep(1.02, 0.8, Mask);
	}
	return pow(max(c, 0.0), float3(0.454545, 0.454545, 0.454545)) + (Chance(floor(u * float2(931.0, 617.0)), Time) - 0.5) * 0.030 * Grain * (1.0 - l * 0.5);
}
