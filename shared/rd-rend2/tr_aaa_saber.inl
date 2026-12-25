/*
========================================================================
RendSJE sabers. The game adds a lit blade as flat pictures (a halo sprite, a line for the core, the same again for its trail).
This path reads where the blades are from those, leaves the pictures out, and draws every blade as a solid, tapered rod
worked out per pixel: it keeps its shape from every side and end on, blurs along the arc it was swung through, and lights
the room along its whole length. Included by tr_aaa.cpp.
========================================================================
*/
struct bladeStyle_t
{
	const char* path;		// part of the game's core shader name for this film
	const char* sizes;		// the menu's sliders: cg_SFXSabers{Core,Glow}Size<this>
	float gameCore;			// what the game multiplies its core with for this film
	float radius, taper, tip;	// thickness, thickness left at the tip, length of the point (in radii)
	float soft, fringe;		// width of the edge (part of the radius), where the colour starts (part of the radius)
	float g1, i1, g2, i2;	// halo: tight reach and strength, wide reach and strength
	float flicker, noise, light;
	int zinney;				// 1 TCW, 2 TCW with rough edges, 3 Shadow Lord: outlines and swing strokes from Zinney's saber pack
};
static const bladeStyle_t s_styles[] = {
	//  path                    sizes     game   radius taper tip   soft  fringe  g1    i1    g2    i2    flick  noise light
	{ "/sabers/",               "",       1.0f,  1.00f, 1.00f, 4.0f, 0.10f, 0.80f, 1.10f, 1.50f, 5.0f, 0.34f, 0.015f, 0.0f, 1.00f },	// 0 BetterSabers: also JKA
	{ "sabers_ep1",             "EP1",    1.4f,  1.00f, 0.94f, 2.0f, 0.16f, 0.74f, 1.15f, 1.35f, 4.4f, 0.30f, 0.020f, 0.0f, 1.00f },	// 1 The Phantom Menace: even, crisp, tight halo
	{ "sabers_ep2",             "EP2",    1.3f,  0.92f, 0.92f, 2.2f, 0.30f, 0.62f, 1.60f, 1.25f, 5.6f, 0.36f, 0.025f, 0.0f, 1.05f },	// 2 Attack of the Clones: softer, wider halo
	{ "sabers_ep3",             "EP3",    0.85f, 1.06f, 0.88f, 6.5f, 0.12f, 0.78f, 1.20f, 1.70f, 5.0f, 0.42f, 0.015f, 0.0f, 1.10f },	// 3 Revenge of the Sith: thick, long point, strong colour
	{ "SFX_Sabers/saber_blade", "SFX",    1.15f, 0.72f, 0.55f, 1.6f, 0.40f, 0.52f, 1.70f, 0.85f, 6.5f, 0.24f, 0.110f, 0.0f, 0.70f },	// 4 A New Hope: thin towards the tip, pale, shimmering
	{ "sabers_ot",              "OT",     0.5f,  0.84f, 0.72f, 1.8f, 0.30f, 0.60f, 1.50f, 1.15f, 5.6f, 0.30f, 0.060f, 0.0f, 0.85f },	// 5 The Empire Strikes Back
	{ "sabers_rotj",            "ROTJ",   0.7f,  0.80f, 0.70f, 2.2f, 0.18f, 0.70f, 1.15f, 1.35f, 4.4f, 0.28f, 0.030f, 0.0f, 0.90f },	// 6 Return of the Jedi: slim and clean
	{ "sabers_tfa",             "TFA",    1.0f,  1.12f, 1.00f, 1.3f, 0.24f, 0.70f, 1.90f, 1.30f, 9.0f, 0.46f, 0.020f, 0.0f, 1.45f },	// 7 The Force Awakens: thick round rod that really lights the set
	{ "-",                      "TFA",    1.0f,  0.90f, 1.00f, 1.3f, 0.34f, 0.60f, 2.20f, 1.05f, 8.0f, 0.36f, 0.015f, 0.0f, 1.25f },	// 8 The Last Jedi: slimmer, softer
	{ "-",                      "TFA",    1.0f,  1.00f, 0.97f, 3.2f, 0.16f, 0.76f, 1.50f, 1.50f, 7.5f, 0.42f, 0.015f, 0.0f, 1.35f },	// 9 The Rise of Skywalker: crisp again, a short point
	{ "-",                      "",       1.0f,  1.00f, 1.00f, 4.0f, 0.10f, 0.80f, 1.10f, 1.50f, 5.0f, 0.34f, 0.015f, 0.0f, 1.00f },	// 10 BetterSabers
	{ "sabers_tcw",             "CW",     0.85f, 1.20f, 1.00f, 2.0f, 0.06f, 0.95f, 1.90f, 1.05f, 4.2f, 0.42f, 0.000f, 0.0f, 1.10f, 1 },	// 11 The Clone Wars (Zinney)
	{ "sabers_maul",            "Maul",   0.85f, 1.20f, 1.00f, 2.0f, 0.06f, 0.95f, 2.10f, 1.10f, 4.6f, 0.44f, 0.040f, 0.0f, 1.15f, 3 },	// 12 Maul: Shadow Lord (Zinney)
	{ "-",                      "CW",     0.85f, 1.20f, 1.00f, 2.0f, 0.06f, 0.95f, 1.90f, 1.05f, 4.2f, 0.42f, 0.020f, 0.0f, 1.10f, 2 },	// 13 The Clone Wars with rough edges (Zinney)
	{ "sabers_rebels",          "Rebels", 0.85f, 0.78f, 0.45f, 3.0f, 0.10f, 0.90f, 1.30f, 1.20f, 4.0f, 0.36f, 0.010f, 0.0f, 0.95f },	// 14 Rebels: slim, running to a point
};
static const int NUM_STYLES = static_cast<int>(sizeof(s_styles) / sizeof(s_styles[0]));
static const bladeStyle_t s_kylo = { "unstable", "USB", 1.0f, 1.02f, 0.92f, 2.6f, 0.34f, 0.55f, 1.90f, 1.45f, 8.0f, 0.46f, 0.10f, 1.0f, 1.35f };

struct blade_t
{
	vec3_t base, dir; float len;
	vec3_t wasBase, wasDir; bool swept;	// where it was when the shutter opened
	vec3_t color; bool dark, nearHack;
	vec3_t edge;			// the way a flat blade's edge points
	const bladeStyle_t* st; float radius, glow, power;
	int track;
};
struct bladeTrack_t { int seen; const shader_t* sh; vec3_t color; float radius; vec3_t edge; int n; struct { int time; vec3_t base, dir; float len; } h[16]; };
struct clash_t { vec3_t at, color; float power; int start, seen, spat; };
struct spark_t { vec3_t from, vel; int born; float life; };

static const int MAX_BLADES_RMD = 8;
static blade_t		s_blade[MAX_BLADES_RMD];
static int			s_blades;
static bladeTrack_t	s_track[16];
static clash_t		s_clash[4];
static spark_t		s_spark[48];
static int			s_nextSpark, s_sparksAlive;

// SerenityJediEngine names its blade pictures differently from Movie Duels (gfx/effects/Ep3Sabers/saber_core, not
// .../sabers_ep3/..._line), so no blade was found with cg_SFXSabers 2 and up. The row in s_styles, 0 = not one of these.
static int SjeStyle(const char* n)
{
	static const struct { const char* path; int style; } names[] = {
		{ "effects/Ep1Sabers/", 1 }, { "effects/Ep2Sabers/", 2 }, { "effects/Ep3Sabers/", 3 }, { "effects/sabers/saber_blade", 4 },
		{ "effects/sabers/saber_end", 4 }, { "effects/OTsabers/", 5 }, { "effects/TFASabers/", 7 } };
	for (const auto& k : names) if (Q_stristr(n, k.path)) return k.style;
	return 0;
}
static bool CoreShader(const shader_t* sh)
{
	const char* n = sh->name;
	if (Q_stristr(n, "solidcore") || Q_stristr(n, "saber_end") || Q_stristr(n, "Trail") || Q_stristr(n, "Blur")) return false;
	if (Q_stristr(n, "saber_blade_rgb")) return false;	// SJE MP: a second layer over the same blade
	if (Q_stristr(n, "effects/sabers/black_blade") || (SjeStyle(n) && (Q_stristr(n, "saber_core") || Q_stristr(n, "saberCore") || Q_stristr(n, "saber_blade") || Q_stristr(n, "/blade")))) return true;
	return (Q_stristr(n, "effects/sabers") && (Q_stristr(n, "_line") || Q_stristr(n, "Core"))) || Q_stristr(n, "SFX_Sabers/saber_blade") || Q_stristr(n, "TFASabers/blade");
}
static bool SaberPicture(const shader_t* sh)
{
	const char* n = sh->name;
	return CoreShader(sh) || SjeStyle(n) || Q_stristr(n, "solidcore") || Q_stristr(n, "SFX_Sabers/") || Q_stristr(n, "effects/sabers_ot/ot_") || (Q_stristr(n, "effects/sabers") && (Q_stristr(n, "_glow") || Q_stristr(n, "Blur") || Q_stristr(n, "Trail")));
}

bool R_AAA_SaberPicture(const shader_t* sh) { return SaberPicture(sh) || Q_stristr(sh->name, "saber"); }

// the streaks the game paints behind a blade: the 3D blade is blurred along its swing instead
bool R_AAA_HidePoly(const shader_t* sh)
{
	return s_active && V(V_SABER3D) > 0.0f && !(tr.refdef.rdflags & RDF_NOWORLDMODEL) && (Q_stristr(sh->name, "SFX_Sabers/saber_trail") || Q_stristr(sh->name, "effects/sabers/saber_trail") || Q_stristr(sh->name, "TFASabers/trail") || (Q_stristr(sh->name, "effects/sabers") && Q_stristr(sh->name, "Blur")));
}

static void Hue(const char* name, const byte* rgba, vec3_t out, bool* dark)
{
	static const struct { const char* key; vec3_t c; } hue[] = {
		{ "red", { 1.0f, 0.012f, 0.010f } }, { "orange", { 1.0f, 0.20f, 0.010f } }, { "yellow", { 1.0f, 0.60f, 0.04f } }, { "green", { 0.030f, 1.0f, 0.045f } },
		{ "blue", { 0.020f, 0.22f, 1.0f } }, { "purple", { 0.42f, 0.030f, 1.0f } } };
	*dark = false;
	const char* file = COM_SkipPath(const_cast<char*>(name));
	if (Q_stristr(file, "black")) { *dark = true; VectorSet(out, 0.75f, 0.85f, 1.0f); return; }
	for (const auto& h : hue) if (Q_stristr(file, h.key)) { VectorCopy(h.c, out); return; }
	const float top = Q_max(1.0f, static_cast<float>(Q_max(rgba[0], Q_max(rgba[1], rgba[2]))));
	for (int i = 0; i < 3; i++) out[i] = powf(rgba[i] / top, 2.4f);
}

static void SegmentGap(const blade_t& a, const blade_t& b, float* gap, vec3_t at)
{
	vec3_t r; VectorSubtract(a.base, b.base, r);
	const float ab = DotProduct(a.dir, b.dir), c = DotProduct(a.dir, r), f = DotProduct(b.dir, r), den = 1.0f - ab * ab;
	float s = den > 1e-4f ? Com_Clamp(0.0f, a.len, (ab * f - c) / den) : 0.0f, t = Com_Clamp(0.0f, b.len, ab * s + f);
	s = Com_Clamp(0.0f, a.len, ab * t - c);
	vec3_t p, q; VectorMA(a.base, s, a.dir, p); VectorMA(b.base, t, b.dir, q);
	*gap = Distance(p, q);
	VectorAdd(p, q, at); VectorScale(at, 0.5f, at);
}

static float R_AAA_ClashPower(const clash_t& k, int now);
static dlight_t* NewLight(trRefdef_t* rd)
{
	if (rd->num_dlights >= MAX_DLIGHTS || r_numdlights >= MAX_DLIGHTS) return nullptr;
	r_numdlights++;
	dlight_t* d = &rd->dlights[rd->num_dlights++];
	memset(d, 0, sizeof(*d));
	return d;
}

// a spark flies, falls and cools. pts: the streak it leaves while the shutter is open
static bool SparkAt(const spark_t& k, const int now, vec3_t* pts, float* heat)
{
	const float t = (now - k.born) * 0.001f;
	if (k.life <= 0.0f || t < 0.0f || t > k.life) return false;
	for (int e = 0; e < 2; e++)
	{
		const float a = Q_max(0.0f, t - e * 0.018f), slow = (1.0f - expf(-a * 2.2f)) / 2.2f;
		VectorMA(k.from, slow, k.vel, pts[e]);
		pts[e][2] -= 190.0f * a * a;
	}
	*heat = 1.0f - t / k.life;
	return true;
}

static void Spit(const vec3_t at, const int now, const int n, const float speed)
{
	for (int i = 0; i < n; i++)
	{
		spark_t& k = s_spark[s_nextSpark++ % 48];
		VectorCopy(at, k.from);
		const float a = randoms() * 6.2832f, z = crandoms() * 0.8f + 0.25f, r = sqrtf(Q_max(0.05f, 1.0f - Q_min(z * z, 0.95f))), v = speed * (0.35f + 0.9f * randoms() * randoms());
		VectorSet(k.vel, cosf(a) * r * v, sinf(a) * r * v, z * v);
		k.born = now - (rand() & 7); k.life = 0.22f + 0.5f * randoms();
	}
}

// front end, once the scene's things are known: find the blades
void R_AAA_Sabers(trRefdef_t* rd)
{
	for (int i = 0; i < rd->num_entities; i++) rd->entities[i].rmdHidden = 0;
	if (rd->rdflags & RDF_NOWORLDMODEL) return;
	if (s_cubemapPass) { s_blades = 0; return; }
	if (rd->rdflags & RDF_SKYBOXPORTAL) return;
	s_blades = 0;
	if (!s_active || V(V_SABER3D) <= 0.0f) return;

	const int now = rd->time, frame = backEndData->realFrameNumber;
	const int force = static_cast<int>(V(V_SABERSTYLE));
	const trRefEntity_t* glow = nullptr;
	vec3_t lastEnds[2] = {}; float lastRadius = -1.0f; const shader_t* lastCore = nullptr;
	for (int i = 0; i < rd->num_entities; i++)
	{
		trRefEntity_t* ent = &rd->entities[i];
		const refEntity_t& e = ent->e;
		if (e.reType != RT_LINE && e.reType != RT_SABER_GLOW && e.reType != RT_SPRITE) continue;
		if ((e.renderfx & RF_THIRD_PERSON)) continue;	// seen in mirrors only
		const shader_t* sh = R_GetShaderByHandle(e.customShader);
		if (e.reType == RT_SPRITE)
		{	// SJE's original trilogy blade: its glow is a row of round sprites from the hilt to the tip, the first one is at the hilt
			if (!Q_stristr(sh->name, "effects/OTsabers/")) continue;
			ent->rmdHidden = 1;
			if (!glow) glow = ent;
			continue;
		}
		if (!SaberPicture(sh)) continue;
		if (e.reType == RT_SABER_GLOW)
		{
			if (e.saberLength > 0.0f) { glow = ent; ent->rmdHidden = 2; }	// drawn after all when no core follows
			continue;
		}
		ent->rmdHidden = 1;
		if (glow) const_cast<trRefEntity_t*>(glow)->rmdHidden = 1;
		if (!CoreShader(sh)) continue;
		// the trail and the fan between come from the same call: same shader and the very same random thickness
		// (SJE MP adds a wider white line over an RGB blade: same shader, same two ends)
		if (sh == lastCore && (e.radius == lastRadius || (Distance(e.origin, lastEnds[0]) < 0.01f && Distance(e.oldorigin, lastEnds[1]) < 0.01f))) { glow = nullptr; continue; }
		lastCore = sh; lastRadius = e.radius; VectorCopy(e.origin, lastEnds[0]); VectorCopy(e.oldorigin, lastEnds[1]);
		if (s_blades >= MAX_BLADES_RMD)
		{	// no room for it: this one keeps the pictures of the game instead of disappearing
			ent->rmdHidden = 0;
			if (glow) const_cast<trRefEntity_t*>(glow)->rmdHidden = 0;
			glow = nullptr;
			continue;
		}

		blade_t& b = s_blade[s_blades];
		VectorSubtract(e.origin, e.oldorigin, b.dir);
		b.len = VectorNormalize(b.dir);
		if (glow && Distance(glow->e.origin, e.oldorigin) < 1.5f)
		{
			b.len -= Distance(glow->e.origin, e.oldorigin);
			VectorCopy(glow->e.origin, b.base);
		}
		else
			VectorCopy(e.oldorigin, b.base);
		if (b.len < 0.5f) { glow = nullptr; continue; }
		b.nearHack = (e.renderfx & RF_DEPTHHACK) != 0;

		// which film
		b.st = &s_styles[0];
		if (Q_stristr(sh->name, "unstable")) b.st = &s_kylo;
		else for (int k = 1; k < NUM_STYLES; k++) if (Q_stristr(sh->name, s_styles[k].path)) { b.st = &s_styles[k]; break; }
		const int sje = SjeStyle(sh->name);
		if (sje && b.st != &s_kylo) b.st = &s_styles[sje];
		const float gameCore = !sje ? b.st->gameCore : sje == 4 || sje == 5 ? 1.0f : 1.6f;	// SJE: matched by eye to its own blades (cg_SFXSabers 2 to 8)
		const char* sizes = b.st->sizes;
		if (force > 0 && b.st != &s_kylo) b.st = &s_styles[Q_min(force, NUM_STYLES - 1)];
		char cv[64];
		Com_sprintf(cv, sizeof(cv), "cg_SFXSabersGlowSize%s", sizes);
		b.glow = ri.Cvar_VariableValue(cv); if (b.glow <= 0.0f) b.glow = 1.0f;
		b.glow = Com_Clamp(0.1f, 3.0f, b.glow);
		b.radius = Com_Clamp(0.12f, 3.0f, e.radius / gameCore * 0.60f) * b.st->radius * Com_Clamp(0.1f, 4.0f, V(V_SABERWIDTH));
		const trRefEntity_t* hueFrom = glow ? glow : ent;
		Hue(R_GetShaderByHandle(hueFrom->e.customShader)->name, hueFrom->e.shaderRGBA, b.color, &b.dark);

		// the same blade in the frames before
		int best = -1; float bestD = 110.0f;
		for (int t = 0; t < 16; t++)
		{
			const bladeTrack_t& k = s_track[t];
			if (!k.n || k.seen >= frame || k.seen < frame - 3 || k.sh != sh) continue;
			const float d = Distance(k.h[0].base, b.base) + 0.35f * b.len * Distance(k.h[0].dir, b.dir) + 40.0f * Distance(k.color, b.color);
			if (d < bestD) { bestD = d; best = t; }
		}
		if (best < 0)
		{
			for (int t = 0; t < 16; t++) if (best < 0 || s_track[t].seen < s_track[best].seen) best = t;
			memset(&s_track[best], 0, sizeof(bladeTrack_t));
			s_track[best].radius = b.radius;
		}
		bladeTrack_t& k = s_track[best];
		k.seen = frame; k.sh = sh; VectorCopy(b.color, k.color);
		if (k.n && now < k.h[0].time) k.n = 0;	// a new game
		if (!k.n || now > k.h[0].time)
		{
			for (int j = 15; j > 0; j--) k.h[j] = k.h[j - 1];
			k.h[0].time = now; VectorCopy(b.base, k.h[0].base); VectorCopy(b.dir, k.h[0].dir); k.h[0].len = b.len;
			if (k.n < 16) k.n++;
			k.radius += (b.radius - k.radius) * 0.15f;	// the game jitters the thickness every frame
		}
		b.radius = k.radius;
		b.track = best;

		// where it was when the shutter opened (film: 1/48 s)
		const float shutter = (b.st->zinney ? 62.0f : 20.8f) * Com_Clamp(0.0f, 4.0f, V(V_SABERBLUR)), when = now - shutter;
		b.swept = false;
		VectorCopy(b.base, b.wasBase); VectorCopy(b.dir, b.wasDir);
		for (int j = 1; j < k.n && shutter > 0.0f; j++)
		{
			if (k.h[j - 1].time - k.h[j].time > 120) break;
			const float f = Com_Clamp(0.0f, 1.0f, (k.h[j - 1].time - when) / Q_max(1, k.h[j - 1].time - k.h[j].time));
			for (int a = 0; a < 3; a++)
			{
				b.wasBase[a] = k.h[j - 1].base[a] + (k.h[j].base[a] - k.h[j - 1].base[a]) * f;
				b.wasDir[a] = k.h[j - 1].dir[a] + (k.h[j].dir[a] - k.h[j - 1].dir[a]) * f;
			}
			VectorNormalize(b.wasDir);
			b.swept = true;
			if (k.h[j].time <= when) break;
		}
		if (Distance(b.wasBase, b.base) + b.len * Distance(b.wasDir, b.dir) < 0.15f || DotProduct(b.wasDir, b.dir) < (b.st->zinney ? -0.8f : -0.2f))
			b.swept = false;

		{	// the game does not say how a blade is turned: its edge leads the swing, and stays that way when it rests
			vec3_t want, tip, old; VectorMA(b.base, b.len * 0.7f, b.dir, tip); VectorMA(b.wasBase, b.len * 0.7f, b.wasDir, old); VectorSubtract(tip, old, want);
			VectorMA(want, -DotProduct(want, b.dir), b.dir, want);
			const float sp = VectorNormalize(want);
			if (VectorLength(k.edge) < 0.5f) { vec3_t eye; VectorSubtract(rd->vieworg, b.base, eye); CrossProduct(b.dir, eye, k.edge); VectorNormalize(k.edge); if (k.edge[2] > 0.0f) VectorScale(k.edge, -1.0f, k.edge); }
			if (sp > 2.0f) for (int a = 0; a < 3; a++) k.edge[a] += ((DotProduct(want, k.edge) < 0.0f ? -want[a] : want[a]) - k.edge[a]) * Q_min(0.35f, sp * 0.03f);
			VectorMA(k.edge, -DotProduct(k.edge, b.dir), b.dir, k.edge);
			if (VectorNormalize(k.edge) < 0.05f) { VectorSet(k.edge, b.dir[1], -b.dir[0], 0.01f); VectorNormalize(k.edge); }
			VectorCopy(k.edge, b.edge);
		}
		const float t = now * 0.001f + best * 3.7f;
		const float wave = 0.5f * sinf(t * 71.0f) + 0.3f * sinf(t * 113.0f + 1.0f) + 0.2f * sinf(t * 173.0f + 2.0f);
		b.power = 1.0f + b.st->flicker * wave;
		s_blades++;
		glow = nullptr;
	}
	for (int i = 0; i < rd->num_entities; i++) if (rd->entities[i].rmdHidden == 2) rd->entities[i].rmdHidden = 0;

	// the game's own light for these blades (one round light in the middle): out
	int keep = 0;
	for (int i = 0; i < rd->num_dlights; i++)
	{
		const dlight_t d = rd->dlights[i];
		bool mine = false;
		for (int a = 0; a < s_blades && !mine; a++)
		{
			vec3_t p; VectorMA(s_blade[a].base, 0.5f * s_blade[a].len, s_blade[a].dir, p);
			mine = Distance(p, d.origin) < 4.0f;
			vec3_t sum = {};
			for (int c = a; c < s_blades && !mine; c++)
			{
				VectorMA(s_blade[c].base, s_blade[c].len, s_blade[c].dir, p); VectorAdd(sum, p, sum);
				VectorScale(sum, 1.0f / (c - a + 1), p);
				mine = c > a && Distance(p, d.origin) < 4.0f;
			}
		}
		if (!mine) rd->dlights[keep++] = d;
	}
	rd->num_dlights = keep;

	const float reach = Com_Clamp(60.0f, 1200.0f, V(V_SABERREACH));
	if (r_dynamiclight->integer)
		for (int i = 0; i < s_blades; i++)
		{
			blade_t& b = s_blade[i];
			dlight_t* d = NewLight(rd);
			if (!d) break;
			VectorMA(b.base, 0.5f * b.len, b.dir, d->origin);
			for (int j = 0; j < 3; j++) d->color[j] = b.color[j] * 0.92f + 0.08f;	// the white core lights as well
			d->radius = reach;
			d->blade = i + 1;
		}

	// fresh cuts in the walls glow: the two brightest light what is around them
	vec3_t hotAt[2] = {}; float hot[2] = {};
	for (int i = 0; i < rd->numPolys; i++)
	{
		const srfPoly_t& p = rd->polys[i];
		if (p.numVerts < 3 || R_GetShaderByHandle(p.hShader)->aaaKind != 4) continue;
		vec3_t c = {}; float h = 0.0f;
		for (int v = 0; v < p.numVerts; v++) { VectorAdd(c, p.verts[v].xyz, c); h = Q_max(h, p.verts[v].modulate[0] / 255.0f); }
		VectorScale(c, 1.0f / p.numVerts, c);
		int slot = -1;
		for (int k = 0; k < 2; k++) if (hot[k] > 0.0f && Distance(hotAt[k], c) < 36.0f) slot = k;
		if (slot < 0) slot = hot[0] <= hot[1] ? 0 : 1;
		if (h > hot[slot]) { hot[slot] = h; VectorCopy(c, hotAt[slot]); }
	}
	for (int k = 0; k < 2; k++)
		if (hot[k] > 0.08f && r_dynamiclight->integer)
			if (dlight_t* d = NewLight(rd))
			{
				vec3_t eye; VectorSubtract(rd->vieworg, hotAt[k], eye); VectorNormalize(eye);
				VectorMA(hotAt[k], 7.0f, eye, d->origin);
				VectorSet(d->color, 0.9f * hot[k] * hot[k], 0.30f * hot[k] * hot[k], 0.06f * hot[k] * hot[k]);
				d->radius = 120.0f;
			}

	// blades that meet: a flash
	const float clash = Q_max(0.0f, V(V_CLASH));
	for (int a = 0; a < s_blades && clash > 0.0f; a++)
		for (int c = a + 1; c < s_blades; c++)
		{
			float gap; vec3_t at;
			if (s_blade[a].len < 8.0f || s_blade[c].len < 8.0f) continue;
			SegmentGap(s_blade[a], s_blade[c], &gap, at);
			if (gap > 2.6f + s_blade[a].radius + s_blade[c].radius) continue;
			if (Distance(at, s_blade[a].base) < 2.5f || Distance(at, s_blade[c].base) < 2.5f) continue;
			int slot = -1;
			for (int j = 0; j < 4; j++) if (s_clash[j].power > 0.0f && now >= s_clash[j].seen && now - s_clash[j].seen < 150 && Distance(s_clash[j].at, at) < 24.0f) slot = j;
			if (slot < 0)
			{
				for (int j = 0; j < 4; j++) if (slot < 0 || s_clash[j].seen < s_clash[slot].seen) slot = j;
				s_clash[slot].start = s_clash[slot].spat = now;
				Spit(at, now, 11, 260.0f);
			}
			clash_t& k = s_clash[slot];
			VectorCopy(at, k.at);
			k.seen = now; k.power = clash;
			if (now - k.spat > 70) { k.spat = now; Spit(at, now, 1 + (rand() & 1), 170.0f); }
			// the halo: warm in the films, the two blades mixed where they really light the air
			const bool warm = s_blade[a].st >= &s_styles[1] && s_blade[a].st <= &s_styles[6];
			vec3_t mixed; VectorAdd(s_blade[a].color, s_blade[c].color, mixed);
			const float top = Q_max(mixed[0], Q_max(mixed[1], mixed[2])), share = warm ? 0.25f : 0.75f;
			static const vec3_t fire = { 1.0f, 0.50f, 0.20f };
			for (int j = 0; j < 3; j++) k.color[j] = fire[j] * (1.0f - share) + mixed[j] / Q_max(top, 0.1f) * share;
		}
	s_sparksAlive = 0;
	for (auto& k : s_spark) { vec3_t p[2]; float h; if (SparkAt(k, now, p, &h)) s_sparksAlive++; else if (now < k.born || now - k.born > 2000) k.life = 0.0f; }
	for (auto& k : s_clash)
	{
		const float f = k.power > 0.0f ? R_AAA_ClashPower(k, now) : 0.0f;
		if (f <= 0.01f) { if (now < k.seen || now - k.seen > 1000) k.power = 0.0f; continue; }
		if (dlight_t* d = NewLight(rd))
		{
			VectorCopy(k.at, d->origin);
			for (int j = 0; j < 3; j++) d->color[j] = (0.55f + 0.45f * k.color[j]) * f * 1.1f;
			d->radius = 340.0f;
		}
	}
}

// the first hit is a flash of a tenth of a second, blades pressed together keep spitting
static float R_AAA_ClashPower(const clash_t& k, const int now)
{
	if (now < k.start) return 0.0f;
	const float since = (now - k.start) * 0.001f, gone = Q_max(0, now - k.seen - 17) * 0.001f;
	const float flash = expf(-since * 13.0f), hiss = 0.30f + 0.24f * sinf(now * 0.083f) * sinf(now * 0.129f + 1.3f);
	return k.power * (flash + hiss * (1.0f - flash)) * expf(-gone * 16.0f);
}

// which lights get a shadow map: the blades nearest the camera. true = decided here
bool R_AAA_PickShadows(trRefdef_t* rd)
{
	if (!s_active) return false;
	const int maxN = static_cast<int>(Com_Clamp(0.0f, 8.0f, V(V_SABERSHADOWS)));
	if (V(V_SABER3D) <= 0.0f)
	{	// the game's pictures: their lights are not marked as blades. The shadow maps stay as they are until the next
		// restart, so a switch to 0 has to stop them here, or six views for each of four lights go on being drawn
		if (ri.Cvar_VariableIntegerValue("r_dlightMode") >= 2) return false;	// his own choice for every light
		for (int i = 0; i < rd->num_dlights; i++)
		{
			const float a = Distance(rd->vieworg, rd->dlights[i].origin) - rd->dlights[i].radius;
			int nearer = 0;
			for (int j = 0; j < rd->num_dlights; j++)
			{
				const float o = Distance(rd->vieworg, rd->dlights[j].origin) - rd->dlights[j].radius;
				nearer += o < a || (o == a && j < i);
			}
			rd->dlights[i].noShadow = nearer >= maxN;
		}
		return true;
	}
	for (int i = 0; i < rd->num_dlights; i++)
	{
		const dlight_t& d = rd->dlights[i];
		int nearer = 0;
		if (d.blade)
			for (int j = 0; j < rd->num_dlights; j++)
				if (rd->dlights[j].blade && j != i) { const float a = Distance(rd->vieworg, rd->dlights[j].origin), b = Distance(rd->vieworg, d.origin); nearer += a < b || (a == b && j < i); }
		rd->dlights[i].noShadow = !d.blade || nearer >= maxN;
	}
	return true;
}

// one blade, a scissored full screen draw. t0 depth, m0 inverse view projection
// p0 eye, units per pixel at distance 1   p1 base, radius   p2 direction, length   p3 p4 the same when the shutter opened, p3.w swept
// p5 colour, brightness   p6 taper, tip length, soft edge, where the colour starts   p7 halo   p8 noise, time, over everything, halo strength   p9 lens: focus, max radius px, strength, dark
static const char* const fsSaber = R"(
uniform vec4 p5, p6, p7, p8, p9, p10;	// p10: outline frame + 1, swing stroke (1 lord 2 tcw 3 rough)
float gSide = 1.0;
float N1(float x) { float i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f); return mix(fract(sin(i * 127.1) * 43758.5453), fract(sin((i + 1.0) * 127.1) * 43758.5453), f); }
float Rad(float s)
{
	float L = p2.w, x = L - s;
	if (x <= 0.0 || s < 0.0) return 0.0;
	if (p10.x > 0.5)
	{	// drawn by hand, frame by frame
		float a = texelFetch(t1, ivec2(int(p10.x) - 1, int(s / L * 255.0)), 0).r * 0.0; vec2 e = texture(t1, vec2((p10.x - 0.5) / 16.0, s / L * 0.996 + 0.002)).rg;
		return p1.w * 2.008 * (gSide > 0.0 ? e.g : e.r);
	}
	float r = p1.w * mix(1.0, p6.x, s / L), t = min(x / p6.y, 1.0);
	r *= mix(sqrt(max(1.0 - (1.0 - t) * (1.0 - t), 0.0)), t * (2.0 - t), clamp((p6.y / p1.w - 1.5) * 0.3, 0.0, 0.65));	// round, or drawn out to a point
	if (p8.x > 0.0) r *= 1.0 + p8.x * 0.55 * (N1(s * 0.75 - p8.y * 46.0) * 0.6 + N1(s * 2.3 + p8.y * 71.0) * 0.4 - 0.42);
	return r;
}
// ray against the axis: s along the blade (not cut at its ends), t along the ray, x signed distance
void Line(vec3 b, vec3 d, vec3 rd, out float s, out float t, out float x)
{
	vec3 w = b - p0.xyz, c = cross(rd, d); float a = dot(rd, d), den = max(dot(c, c), 1e-7);
	s = (a * dot(w, rd) - dot(w, d)) / den;
	t = dot(w, rd) + s * a;
	x = dot(w, c) / sqrt(den);
}
vec2 Halo(float h) { h = max(h, 0.0); float w = h / p7.z; return vec2(p7.y * exp(-h / p7.x), p7.w / (1.0 + w * w * w + w) * (1.0 - smoothstep(3.0, 6.0, w))); }
// distance of the ray from the part of the axis that is there
float Near(vec3 b, vec3 d, vec3 rd, out float t)
{
	float s, x; Line(b, d, rd, s, t, x);
	s = clamp(s, 0.0, p2.w - p1.w * 0.5); vec3 q = b + d * s - p0.xyz; t = max(dot(q, rd), 0.0);
	return length(q - rd * t);
}
void main()
{
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); vec3 rd = normalize(q.xyz / q.w - p0.xyz);
	vec3 b = p1.xyz, d = p2.xyz; float R = p1.w, L = p2.w;
	float s1, t1, x1; Line(b, d, rd, s1, t1, x1);
	float s0 = s1, t0_ = t1, x0 = x1, u = 1.0; vec3 bu = b, du = d;
	if (p3.w > 0.5)
	{
		Line(p3.xyz, p4.xyz, rd, s0, t0_, x0);
		u = clamp(x0 / (abs(x0 - x1) < 1e-4 ? 1e-4 : x0 - x1), 0.0, 1.0);
		// the blade turns while it moves: close in on the moment it passes this ray
		float ua = 0.0, ub = 1.0, xa = x0, xb = x1;
		for (int i = 0; i < 3 && xa * xb < 0.0; i++)
		{
			u = clamp(ua + (ub - ua) * xa / (xa - xb), 0.0, 1.0); float si, ti, xi; Line(mix(p3.xyz, b, u), normalize(mix(p4.xyz, d, u)), rd, si, ti, xi);
			if (xi * xa > 0.0) { ua = u; xa = xi; } else { ub = u; xb = xi; }
		}
		bu = mix(p3.xyz, b, u); du = normalize(mix(p4.xyz, d, u));
	}
	// a drawn style keeps its blade sharp and paints a stroke behind it
	float stroke = 0.0, strokeGlow = 0.0; bool drawn = p10.y > 0.5;
	if (drawn)
	{
		if (p3.w > 0.5)
		{
			float sg, tg, xg; Line(bu, du, rd, sg, tg, xg);
			if (x0 * x1 < 0.0 && tg > 0.0 && sg > 0.0 && sg < L)
			{
				vec2 a = vec2(1.0 - u, sg / L); vec3 m = texture(t2, a).rgb, gm = texture(t3, a).rgb; int c = int(p10.y) - 1;
				stroke = smoothstep(0.42, 0.58, m[c]); strokeGlow = gm[c];
			}
		}
	}
	// the light a swing leaves behind: thin, in the blade's colour, brightest at the blade and gone where the shutter opened.
	// the blade itself is only drawn where it is now, so it keeps its width however fast it moves and however slow the game runs
	float trail = 0.0;
	if (!drawn && p3.w > 0.5 && x0 * x1 < 0.0)
	{
		float sg, tg, xg; Line(bu, du, rd, sg, tg, xg);
		if (tg > 1.0) trail = u * u * smoothstep(0.0, 2.0 * R, abs(x0)) * smoothstep(0.0, 0.35 * L, sg) * smoothstep(L, L - min(5.0 * R, 0.3 * L), sg);
	}
	s0 = s1; t0_ = t1; x0 = x1; bu = b; du = d;
	gSide = x1;
	float s, t, x; Line(bu, du, rd, s, t, x);
	float tn, hn = Near(bu, du, rd, tn);
	if (tn < 1.0) discard;
	float px = p0.w * max(tn, 1.0), lens = p9.z > 0.0 ? min(max(abs(tn - p9.x) - 10.0, 0.0) / tn * p9.z, 1.0) * p9.y * px : 0.0;
	float soft = max(px * 0.75, p6.z * R) + lens;

	// core: the share of the open shutter the rod covers this ray
	float r = Rad(s), cov = 0.0, hot = 0.0;
	if (t > 0.0)
	{
		float e = max(r, 0.0), end = clamp(s / max(px, 0.15) + 0.5, 0.0, 1.0);
		float lo = min(x0, x1) - soft, hi = max(x0, x1) + soft;
		if (r > 0.0) cov = clamp((min(hi, e) - max(lo, -e)) / (hi - lo), 0.0, 1.0) * end;
		if (e < px * 0.5) cov *= 1.0;
	}
	// seen along its axis: the thickest slice
	if (!drawn)
	{
		float sb = L - min(p6.y, L * 0.5); vec3 v = b + d * sb - p0.xyz; float tb = dot(v, rd);
		if (tb > 0.0) { float rb = Rad(sb), hb = length(v - rd * tb); float c = clamp((rb - hb) / soft * 0.5 + 0.5, 0.0, 1.0); if (c > cov) cov = c; }
	}
	hot = 1.0 - smoothstep(p6.w, 1.05, hn / max(r, 0.05));

	vec2 g = Halo(hn - R); float k = p8.x > 0.0 ? 0.75 + 0.5 * N1(s * 0.4 - p8.y * 33.0) : 1.0;
	g.x = max(g.x, trail * p7.y * 0.22);
	if (drawn) { g.x = max(g.x, strokeGlow * p7.y * 0.9); g.y = max(g.y, strokeGlow * p7.w); }
	g *= k * p8.w;

	// what stands in front
	ivec2 ip = ivec2(gl_FragCoord.xy), hi2 = textureSize(t0, 0) - 1; float vc = 0.0, vg = 0.0;
	if (p8.z > 0.5) vc = vg = 1.0;
	else for (int i = 0; i < 5; i++)
	{
		float z = texelFetch(t0, clamp(ip + ivec2(i == 1 ? 1 : i == 2 ? -1 : 0, i == 3 ? 1 : i == 4 ? -1 : 0), ivec2(0), hi2), 0).r;
		float w = i == 0 ? 0.36 : 0.16;
		if (z < 0.3) continue;
		vec4 a = m0 * vec4(uv * 2.0 - 1.0, min(z, 0.999999) * 2.0 - 1.0, 1.0); float dist = z >= 0.999999 ? 1e6 : length(a.xyz / a.w - p0.xyz);
		vc += w * smoothstep(-0.7, 0.5, dist - tn); vg += w * smoothstep(-4.0 - hn, 3.0, dist - tn);
	}
	hot *= sqrt(clamp(cov, 0.0, 1.0));
	if (drawn) { if (stroke > cov) hot = 1.0; cov = max(cov, stroke * 0.92); }
	vec3 white = mix(vec3(1.0), p5.rgb, 0.10), deep = pow(p5.rgb, vec3(1.7));
	vec3 core = p9.w > 0.5 ? mix(vec3(1.6, 1.8, 2.1), vec3(0.0), hot) : mix(p5.rgb * 1.35 + 0.05, white, hot) * p5.w;
	cov *= vc;
	float over = p9.w > 0.5 ? 1.0 : min(cov * 1.5, 1.0);	// the rod hides what is behind it
	over = min(over, cov > 0.0 ? 1.0 : 0.0);
	o = vec4(core * min(cov * (drawn ? 1.0 : 1.5), 1.0) + ((p5.rgb + 0.01) * g.x + (deep + 0.004) * g.y) * (vg * (1.0 - 0.8 * cov)), p9.w > 0.5 ? cov : over);
}
)";

// where two blades meet. p0 eye p1 place, size  p2 colour, strength  p3 screen place, aspect, time
static const char* const fsClash = R"(
void main()
{
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); vec3 rd = normalize(q.xyz / q.w - p0.xyz), v = p1.xyz - p0.xyz; float t = dot(v, rd);
	if (t < 1.0) discard;
	float h = length(v - rd * t);
	float z = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r, vis = 1.0;
	if (z >= 0.3 && z < 0.999999) { vec4 a = m0 * vec4(uv * 2.0 - 1.0, z * 2.0 - 1.0, 1.0); vis = smoothstep(-14.0, 2.0, length(a.xyz / a.w - p0.xyz) - t); }
	float S = p1.w, core = 9.0 * exp(-h * h / (S * S * 0.40));	// a round ball of light that swallows both blades
	float halo = 1.15 * exp(-h / (S * 1.15)) + 0.20 / (1.0 + h * h / (S * S * 9.0)) * max(1.0 - h / 70.0, 0.0);
	vec2 e = (uv - p3.xy) * vec2(p3.z, 1.0);	// the lens: a faint blue line across
	float line = exp(-abs(e.y) * 260.0) * exp(-abs(e.x) * 5.0) * 0.16 * p3.w;
	o = vec4((vec3(core) + p2.rgb * halo + vec3(0.25, 0.45, 1.0) * line) * p2.w * vis, 0.0);
}
)";

// a spark: p1 head, thickness  p2 tail, heat
static const char* const fsSpark = R"(
void main()
{
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); vec3 rd = normalize(q.xyz / q.w - p0.xyz);
	vec3 a = p1.xyz - p0.xyz, ab = p2.xyz - p1.xyz; float L = max(length(ab), 1e-3); vec3 d = ab / L;
	float k = dot(rd, d), s = clamp((k * dot(a, rd) - dot(a, d)) / max(1.0 - k * k, 1e-4), 0.0, L); vec3 v = a + d * s; float t = dot(v, rd);
	if (t < 1.0) discard;
	float h = length(v - rd * t), w = max(p1.w, p0.w * t * 0.6), z = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r;
	if (z >= 0.3 && z < 0.999999) { vec4 b = m0 * vec4(uv * 2.0 - 1.0, z * 2.0 - 1.0, 1.0); if (length(b.xyz / b.w - p0.xyz) < t - 0.5) discard; }
	float c = exp(-h * h / (w * w)) * (p1.w / w) * (1.0 - 0.6 * s / L), g = 0.05 * exp(-h / 0.35);
	vec3 col = mix(vec3(1.0, 0.16, 0.02), vec3(1.0, 0.80, 0.52), smoothstep(0.05, 0.75, p2.w));
	o = vec4(col * (c * 14.0 + g) * p2.w, 0.0);
}
)";

// the Darksaber, walked to through its distance field. p0 eye, pixel  p1 base, half width  p2 direction, length  p3 p4 when the shutter opened
// p5 edge direction, brightness  p6 time, over everything, halo
static const char* const fsDark = R"(
uniform vec4 p5, p6;
float H1(float x) { float i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f); return mix(fract(sin(i * 91.7) * 43758.5453), fract(sin((i + 1.0) * 91.7) * 43758.5453), f); }
float H2(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); vec4 h = fract(sin(vec4(dot(i, vec2(127.1, 311.7)), dot(i + vec2(1.0, 0.0), vec2(127.1, 311.7)), dot(i + vec2(0.0, 1.0), vec2(127.1, 311.7)), dot(i + 1.0, vec2(127.1, 311.7)))) * 43758.5453); return mix(mix(h.x, h.y, f.x), mix(h.z, h.w, f.x), f.y); }
float Side(vec2 q, vec2 a, vec2 b) { vec2 d = normalize(b - a); return dot(q - a, vec2(-d.y, d.x)); }	// > 0 left of a to b
// outline in the plane of the blade: s along, y towards the back. the edge runs straight, the back falls to the point over the last third
float Shape(vec2 q)
{
	float L = p2.w, W = p1.w; vec2 tip = vec2(L, -0.62 * W);
	float d = max(q.y - W, max(-q.y - W, -q.x));
	d = max(d, Side(q, vec2(0.58 * L, W), vec2(0.84 * L, 0.42 * W)));
	d = max(d, Side(q, vec2(0.84 * L, 0.42 * W), tip));
	d = max(d, -Side(q, vec2(0.88 * L, -W), tip));
	return max(d, Side(q, vec2(0.0, 0.62 * W), vec2(W * 0.9, W * 1.02)));	// the notch above the hilt
}
// nearest pass of the ray: distance, place on the blade, how far
float March(vec3 b, vec3 dir, vec3 rd, out vec3 P, out float T)
{
	vec3 e = normalize(p5.xyz - dir * dot(p5.xyz, dir)), f = cross(dir, e), ro = p0.xyz - b;
	vec3 O = vec3(dot(ro, dir), -dot(ro, e), dot(ro, f)), D = vec3(dot(rd, dir), -dot(rd, e), dot(rd, f));
	float k = dot(D.yz, D.yz), tc = k > 1e-5 ? -dot(O.yz, D.yz) / k : 0.0, h = 16.0 / sqrt(max(k, 0.02)), t = max(tc - h, 0.0), te = tc + h, best = 1e9; P = O; T = t;
	for (int i = 0; i < 40 && t < te; i++)
	{
		vec3 X = O + D * t; float s = Shape(X.xy), th = 0.24 * p1.w * clamp(-s / (0.6 * p1.w), 0.15, 1.0);	// thin towards the edges
		vec2 w = vec2(s, abs(X.z) - th); float dist = min(max(w.x, w.y), 0.0) + length(max(w, 0.0));
		if (dist < best) { best = dist; T = t; P = X; }
		if (dist < 0.008) break;
		t += max(dist * 0.85, 0.015);
	}
	return best;
}
void main()
{
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); vec3 rd = normalize(q.xyz / q.w - p0.xyz), P; float T;
	float best = March(p1.xyz, p2.xyz, rd, P, T), px = p0.w * max(T, 1.0), solid = clamp(1.0 - (best - 0.012) / max(px, 0.02), 0.0, 1.0);
	float s = P.x, a = H1(s * 0.9 - p6.x * 23.0) * 0.6 + H1(s * 2.7 + p6.x * 41.0) * 0.4, inside = -Shape(P.xy);
	// the outline: a hard white line, a little of it runs into the black
	float line = 0.10 + 0.07 * a, rim = best > 0.02 ? exp(-max(best - 0.05, 0.0) / max(0.13 + 0.10 * a, px * 0.6)) : smoothstep(line + max(px, 0.05), line * 0.4, inside);
	float vein = abs(H2(vec2(s * 1.7 + floor(p6.x * 14.0) * 3.1, P.y * 3.2)) - 0.5);
	rim = max(rim, solid * smoothstep(0.045, 0.0, vein) * exp(-inside / 0.22) * step(0.45, H1(s * 0.35 + floor(p6.x * 14.0) * 1.7)) * 0.8);
	float halo = (0.55 * exp(-max(best, 0.0) / 0.9) + 0.16 / (1.0 + best * best * 0.10) * smoothstep(15.0, 7.0, best)) * (0.85 + 0.3 * a);
	// a swing leaves only light behind, the blade itself stays solid
	float trail = 0.0;
	if (p3.w > 0.5)
	{
		const int M = 8; float n = Noise(gl_FragCoord.xy); vec3 X; float t;
		for (int j = 0; j < M; j++) { float u = (float(j) + n) / float(M), b = March(mix(p3.xyz, p1.xyz, u), normalize(mix(p4.xyz, p2.xyz, u)), rd, X, t); trail += (exp(-max(b, 0.0) / 0.35) * (b < 0.02 ? smoothstep(0.7, 0.1, -Shape(X.xy)) : 1.0)) * u; }
		trail /= float(M);
	}
	float vis = 1.0;
	if (p6.y < 0.5)
	{
		float z = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r; if (z < 0.3) discard;
		if (z < 0.999999) { vec4 c = m0 * vec4(uv * 2.0 - 1.0, z * 2.0 - 1.0, 1.0); vis = smoothstep(-0.8, 0.5, length(c.xyz / c.w - p0.xyz) - T); }
	}
	vec3 light = vec3(0.94, 0.97, 1.0) * rim * p5.w * 0.8 + vec3(0.72, 0.84, 1.0) * (halo * p6.z + trail * 1.1) * (1.0 - solid);
	o = vec4(light * vis, max(solid, clamp(rim, 0.0, 1.0)) * vis);
}
)";
