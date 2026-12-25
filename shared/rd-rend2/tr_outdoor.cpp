/*
RendSJE, open worlds: one sun for a whole landscape. rendmd/<map>/outdoor.cfg switches it on.
The map's vertices carry what the sun does not decide: colour slot 1 = light of the lamps (shared exponent), slot 2 = how much
sky the point sees. Sun, sky and haze are set here, so the time of day can change while the map runs (rmd_time).
  prefix <textures/map/>             shaders lit this way    ground <name>   boulder <name>
  map <x> <y> <size>                 corner and width of the pictures macro (sky, horizon to the sunset, normal), splat (sand, rock, pan, town), wash
  town <x> <y> <size> <radius>       middle and width of the fine picture, how far its dust reaches
  wind <x> <y> <speed> <gusts 0-1>   the air that moves cloth out of doors: direction, units a second, how unsteady
  windzone <x> <y> <full> <reach> <times>   streets are calmer, a ridge is not: full to the first radius, gone at the second
  bare <x> <y> <radius>              a place with a flat horizon: no mountains painted there
  time <name> yaw pitch  sun rgb  sky rgb  zenith rgb  horizon rgb  haze rgb  density height  disc exposure  lamps stars moon    (angles to the sun; per unit; street lamps 0-1; the disc is a moon)
*/
#include "tr_local.h"
#include "tr_aaa.h"
#ifndef SP_GAME
#include "ghoul2/G2.h"
#include "ghoul2/g2_local.h"
#endif
#include "rmd_rides.h"
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cmath>

struct time_t_ { char name[16]; float yaw, pitch; vec3_t sun, sky, zenith, horizon, haze; float density, height, disc, exposure, lamps, stars, moon, pano; };
static struct { bool on; char prefix[64], ground[32], boulder[32]; vec3_t map; vec4_t town; vec3_t bare; vec4_t bad; int times; time_t_ time[4]; } s_o;
static vec4_t s_wind; struct windzone_t { float x, y, a, b, k; }; static std::vector<windzone_t> s_windZones;
static cvar_t* rmd_time, * rmd_lod, * rmd_shadowFar;
static GLuint s_tex[6], s_sky[6];	// stars, moon, a painted sky for each time of day
static std::vector<float> s_range;		// by surface, 0 = always
struct lod_t { float cls, box[2][4], hide; };	// box: middle xy, half, distance. shown from the first distance to its box on, up to the second to its box; 0 = no such end
// hide: the building (from 1) whose rooms this face sticks into; it is not drawn while the camera is in them
static std::vector<lod_t> s_lod;
struct inside_t { uint32_t n[3], off; };	// half metres of a room's box, a bit for each that is really inside
static std::vector<inside_t> s_inside; static std::vector<byte> s_insideBits; static std::vector<int> s_roomHouse; static int s_eyeHouse, s_eyeFrame;
struct room_t { vec3_t mid; vec3_t ax[3]; vec3_t light; float sky; };
static std::vector<room_t> s_rooms;
static std::vector<std::vector<int>> s_roomGrid; static int s_gridN; static vec3_t s_gridLo; static float s_gridStep;
struct lamp_t { vec3_t at; float out; vec3_t c; float pad; };
static std::vector<lamp_t> s_lamps; static std::vector<std::vector<int>> s_lampGrid;	// squares as the rooms'
static std::vector<byte> s_macro; static int s_macroSize;	// sky on the processor, for characters

bool R_OUT() { return s_o.on && R_AAA(); }	// an open world with the RendSJE look
bool R_OUT_Map() { return s_o.on; }				// an open world in any look: ranges, small vertices, wide shadows, people. Plain rend2 can show it as well
int R_SunMode() { return R_OUT_Map() ? 2 : r_sunlightMode->integer; }

static int TimeNow() { return Com_Clampi(0, Q_max(0, s_o.times - 1), rmd_time ? rmd_time->integer : 0); }
static const time_t_& Now() { return s_o.time[TimeNow()]; }

void R_OUT_Load(const char* map)
{
	memset(&s_o, 0, sizeof(s_o)); VectorSet4(s_wind, 0.0f, 0.0f, 0.0f, 0.0f); s_windZones.clear();
	s_range.clear(); s_lod.clear(); s_inside.clear(); s_insideBits.clear(); s_rooms.clear(); s_roomGrid.clear(); s_macro.clear(); s_lamps.clear(); s_lampGrid.clear();
	rmd_time = RMD_Cvar("rmd_time", "0", CVAR_ARCHIVE);
	rmd_lod = RMD_Cvar("rmd_lod", "1", CVAR_ARCHIVE);
	rmd_shadowFar = RMD_Cvar("rmd_shadowFar", "13000", CVAR_ARCHIVE | CVAR_LATCH);
	void* buf = nullptr;
	if (ri.FS_ReadFile(va("rendmd/%s/outdoor.cfg", map), &buf) <= 0 || !buf)
		return;
	const char* p = static_cast<const char*>(buf);
	RMD_BeginParse();
	for (;;)
	{
		const char* t = COM_ParseExt(&p, qtrue);
		if (!t[0]) break;
		char key[32]; Q_strncpyz(key, t, sizeof(key));
		char arg[32][64] = {}; int n = 0;
		while ((t = COM_ParseExt(&p, qfalse))[0]) if (n < 32) Q_strncpyz(arg[n++], t, 64);
		auto f = [&](int i) { return static_cast<float>(atof(arg[i])); };
		if (!Q_stricmp(key, "prefix")) Q_strncpyz(s_o.prefix, arg[0], 64);
		else if (!Q_stricmp(key, "ground")) Q_strncpyz(s_o.ground, arg[0], 32);
		else if (!Q_stricmp(key, "boulder")) Q_strncpyz(s_o.boulder, arg[0], 32);
		else if (!Q_stricmp(key, "map")) VectorSet(s_o.map, f(0), f(1), f(2));
		else if (!Q_stricmp(key, "town")) VectorSet4(s_o.town, f(0), f(1), f(2), f(3));
		else if (!Q_stricmp(key, "wind")) { VectorSet4(s_wind, f(0), f(1), f(2), f(3)); }
		else if (!Q_stricmp(key, "windzone") && n >= 5) s_windZones.push_back({ f(0), f(1), f(2), f(3), f(4) });
		else if (!Q_stricmp(key, "bare")) VectorSet(s_o.bare, f(0), f(1), f(2));
		else if (!Q_stricmp(key, "badlands")) VectorSet4(s_o.bad, f(0), f(1), f(2), f(3));	// middle, reach, x of the river: dark hills west of it, pale ones east
		else if (!Q_stricmp(key, "time") && s_o.times < 4 && n >= 22)
		{
			time_t_& q = s_o.time[s_o.times++];
			Q_strncpyz(q.name, arg[0], sizeof(q.name)); q.yaw = DEG2RAD(f(1)); q.pitch = DEG2RAD(f(2));
			for (int i = 0; i < 3; i++) { q.sun[i] = f(3 + i); q.sky[i] = f(6 + i); q.zenith[i] = f(9 + i); q.horizon[i] = f(12 + i); q.haze[i] = f(15 + i); }
			q.density = f(18); q.height = f(19); q.disc = f(20); q.exposure = f(21); q.lamps = f(22); q.stars = f(23); q.moon = f(24); q.pano = f(25);
		}
	}
	RMD_EndParse();
	ri.FS_FreeFile(buf);
	s_o.on = s_o.times > 0 && s_o.map[2] > 0.0f;
	if (s_o.on) ri.Printf(PRINT_ALL, REND_LOOK_NAME ": open world, %d times of day, now %s (rmd_time)\n", s_o.times, Now().name);
}

int R_OUT_ShaderKind(const char* name)
{	// 6 ground, 7 stone, 10 the glass of the street lamps, 8 the rest of the world
	const size_t l = strlen(s_o.prefix);
	if (!s_o.on || !l || Q_stricmpn(name, s_o.prefix, l)) return 0;
	if (!Q_stricmp(name + l, "rmd_lampglow")) return 10;
	if (!Q_stricmp(name + l, "drift")) return 11;	// sand at the walls: ground with a shape of its own
	return !Q_stricmp(name + l, s_o.ground) ? 6 : !Q_stricmp(name + l, s_o.boulder) ? 7 : 8;	// 8 becomes 9 when it is not plaster, brick or stone (tr_shade.cpp)
}

float R_OUT_ShadowFar(const float usual) { return s_o.on ? Com_Clamp(3000.0f, 40000.0f, rmd_shadowFar->value) : usual; }
bool R_OUT_Splits(const int level, float* n, float* f)
{
	if (!R_OUT_Map()) return false;
	const float w = R_OUT_ShadowFar(0.0f), at[4] = { 4.0f, w * 0.065f, w * 0.27f, w };
	*n = at[level]; *f = at[level + 1];
	return true;
}

static void SunDir(vec3_t d) { const time_t_& t = Now(); VectorSet(d, cosf(t.yaw) * cosf(t.pitch), sinf(t.yaw) * cosf(t.pitch), sinf(t.pitch)); }
void R_OUT_Sun(vec4_t dir) { if (R_OUT()) SunDir(dir); }
GLuint R_OUT_SkyPicture(const int which) { return which == 2 ? s_sky[2 + (&Now() - s_o.time)] : s_sky[which & 1]; }
static float s_mood;	// stops darker or lighter in the room the camera is in, taken over slowly
float R_OUT_Exposure() { return R_OUT() ? Now().exposure * (1.0f - Com_Clamp(0.0f, 1.0f, fabsf(s_mood) * 2.0f)) + s_mood : 0.0f; }

// ---------------------------------------------------------------- surfaces
void R_OUT_Surface(const int index, const int count, const float* lodbounds)
{	// lodbounds: range, class, mark, then the two boxes of the levels of detail
	if (!s_o.on) return;
	if (s_range.size() != static_cast<size_t>(count)) { s_range.assign(count, 0.0f); s_lod.assign(count, lod_t{}); }
	if (lodbounds[2] != 52301.0f) return;
	s_range[index] = lodbounds[0]; s_lod[index].cls = lodbounds[1];
	memcpy(s_lod[index].box, lodbounds + 3, sizeof(s_lod[index].box)); s_lod[index].hide = lodbounds[11];
}

// the eye gets used to a dim room more than the camera does
static float DimRoom(const float* c) { return 1.0f + 1.6f * expf(-(c[0] + c[1] + c[2]) * 4.0f); }

bool R_OUT_Vertex(const byte (*color)[4], float* out, uint32_t* night)
{
	if (!R_OUT()) return false;	// plain rend2: the finished colour in slot 0
	uint32_t v; memcpy(&v, color[1], 4);
	const float d = ldexpf(1.0f, static_cast<int>(v >> 27) - 24);
	out[0] = (v & 511) * d; out[1] = (v >> 9 & 511) * d; out[2] = (v >> 18 & 511) * d;
	const float up = DimRoom(out); VectorScale(out, up, out);
	out[3] = color[2][0] / 255.0f;
	if (night)
	{	// light of the lamps outside: a half float in the file, its root in the first part of the light direction
		const int hf = color[2][2] | color[2][3] << 8;
		const float l = hf ? ldexpf(1.0f + (hf & 1023) / 1024.0f, (hf >> 10) - 15) : 0.0f;
		// and how high over the ground it is, 12 m each way
		vec3_t v = { 2.0f * powf(Com_Clamp(0.0f, 1.0f, l / 6.0f), 0.45f) - 1.0f, Com_Clamp(-1.0f, 1.0f, ((color[3][0] | color[3][1] << 8) - 2048) / 1200.0f), 0.0f };
		*night = R_VboPackNormal(v);
	}
	return true;
}

static float BoxWay(const float* b)
{
	const float x = Q_max(0.0f, fabsf(tr.refdef.vieworg[0] - b[0]) - b[2]), y = Q_max(0.0f, fabsf(tr.refdef.vieworg[1] - b[1]) - b[2]);
	return x * x + y * y;
}

static float Square2(const float a) { return a * a; }
static int HouseOf(const vec3_t p)
{	// the building in whose rooms a point is
	if (s_roomGrid.empty() || s_inside.empty()) return 0;
	const int x = static_cast<int>((p[0] - s_o.map[0]) / s_gridStep), y = static_cast<int>((p[1] - s_o.map[1]) / s_gridStep);
	if (x < 0 || y < 0 || x >= s_gridN || y >= s_gridN) return 0;
	for (const int i : s_roomGrid[y * s_gridN + x])
	{
		const room_t& r = s_rooms[i]; const inside_t& b = s_inside[i]; if (!b.n[0]) continue;
		vec3_t d; VectorSubtract(p, r.mid, d); int c[3]; bool in = true;
		for (int j = 0; j < 3; j++) { const float u = DotProduct(d, r.ax[j]) * 0.5f + 0.5f; if (u < 0.0f || u >= 1.0f) { in = false; break; } c[j] = Q_min(static_cast<int>(u * b.n[j]), static_cast<int>(b.n[j]) - 1); }
		if (!in) continue;
		const size_t k = c[0] + b.n[0] * (c[1] + static_cast<size_t>(b.n[1]) * c[2]);
		if (s_insideBits[b.off + k / 8] >> (k & 7) & 1) return s_roomHouse[i];
	}
	return 0;
}

bool R_OUT_Far(const int index, const vec3_t bounds[2])
{
	if (!s_o.on || index >= static_cast<int>(s_range.size())) return false;
	const float k = Com_Clamp(0.25f, 4.0f, rmd_lod->value);
	const lod_t& l = s_lod[index];
	const bool shadow = (tr.viewParms.flags & VPF_DEPTHSHADOW) != 0;
	if (l.hide > 0.0f && !shadow)
	{
		if (s_eyeFrame != tr.frameCount) { s_eyeFrame = tr.frameCount; s_eyeHouse = HouseOf(tr.refdef.vieworg); }
		if (s_eyeHouse == static_cast<int>(l.hide)) return true;
	}
	const int level = shadow && (tr.viewParms.flags & VPF_SHADOWCASCADES) ? (tr.viewParms.targetFbo == tr.sunShadowFbo[0] ? 0 : tr.viewParms.targetFbo == tr.sunShadowFbo[1] ? 1 : 2) : -1;
	const bool plain = level > 0 && (l.cls == 0.0f || l.cls == 2.0f);	// houses throw their simple shape's shadow, but for the nearest metres
	if (l.box[0][3] > 0.0f && !plain && BoxWay(l.box[0]) < l.box[0][3] * l.box[0][3] * k * k) return true;	// the finer one is shown
	if (l.box[1][3] > 0.0f && (plain || BoxWay(l.box[1]) >= l.box[1][3] * l.box[1][3] * k * k)) return true;
	if (level >= 0)
	{	// 1 rooms, 3 things in rooms, 4 plants, 7 ground and the thin sand at the walls (which has a range)
		const int c = static_cast<int>(l.cls);
		if ((c == 7 && s_range[index] > 0.0f) || (c == 3 && level > 0) || ((c == 1 || c == 4) && level > 1)) return true;
		if (level > 1 && c != 7 && s_range[index] > 0.0f && s_range[index] < 3400.0f) return true;	// smaller than a dot of the widest map
	}
	if (s_range[index] <= 0.0f && !shadow) return false;
	float d = 0.0f;
	for (int i = 0; i < 3; i++)
	{
		const float e = Q_max(0.0f, Q_max(bounds[0][i] - tr.refdef.vieworg[i], tr.refdef.vieworg[i] - bounds[1][i]));
		d += e * e;
	}
	float r = s_range[index] > 0.0f ? s_range[index] * k : 1e9f;
	if (shadow) r = Q_min(r, R_OUT_ShadowFar(0.0f) * 1.3f);
	return d > r * r;
}

// the wind on a body, for its cloth: gusts that travel over the land, a little to the left and right, calm in the streets and less at night
bool R_OUT_Wind(const vec3_t p, const int ms, vec3_t wind, float* gust)
{
	if (!s_o.on || s_wind[2] <= 0.0f) return false;
	const float l = 1.0f / Q_max(0.001f, sqrtf(s_wind[0] * s_wind[0] + s_wind[1] * s_wind[1])), dx = s_wind[0] * l, dy = s_wind[1] * l;
	const double t = ms * 0.001; const double way = (p[0] * dx + p[1] * dy) / 1500.0, side = (p[1] * dx - p[0] * dy) / 5200.0;
	const float a = static_cast<float>(sin(t * 0.46 - way) + 0.6 * sin(t * 1.07 - way * 1.9 + side) + 0.45 * sin(t * 0.17 + side * 1.7)) / 2.05f;	// -1 to 1
	const float g = 0.5f + 0.5f * a, turn = 0.42f * static_cast<float>(sin(t * 0.23 + side * 2.0) * 0.7 + sin(t * 0.61 - way) * 0.3);
	float k = (1.0f - 0.75f * s_wind[3]) + 1.1f * s_wind[3] * g * g * (3.0f - 2.0f * g);
	for (const windzone_t& z : s_windZones)
	{
		const float d = sqrtf(Square2(p[0] - z.x) + Square2(p[1] - z.y));
		if (d < z.b) { const float w = 1.0f - Com_Clamp(0.0f, 1.0f, (d - z.a) / Q_max(1.0f, z.b - z.a)); k *= 1.0f + (z.k - 1.0f) * w * w * (3.0f - 2.0f * w); }
	}
	if (Now().stars > 0.5f) k *= 0.7f;
	const float c = cosf(turn), q = sinf(turn), v = s_wind[2] * k;
	VectorSet(wind, (dx * c - dy * q) * v, (dy * c + dx * q) * v, 0.0f);
	*gust = Com_Clamp(0.0f, 1.0f, s_wind[3]);
	return true;
}
bool R_OUT_Inside(const vec3_t p)
{
	if (HouseOf(p)) return true;
	for (size_t i = 0; i < s_inside.size(); i++) if (!s_inside[i].n[0])
	{	// a room of our own making is its whole box
		const room_t& r = s_rooms[i]; vec3_t d; VectorSubtract(p, r.mid, d);
		if (fabsf(DotProduct(d, r.ax[0])) < 1.0f && fabsf(DotProduct(d, r.ax[1])) < 1.0f && fabsf(DotProduct(d, r.ax[2])) < 1.0f) return true;
	}
	return false;
}

// the widest sun shadows lie round the camera, not in front of it, and are drawn anew every few frames only: turning costs nothing
static struct { const void* world; GLuint pic; float width; vec3_t mid, sun; matrix_t mvp; int frame; } s_wide;
bool R_OUT_WideKept(const vec3_t eye, const vec3_t sun, float* mvp)
{
	const int since = tr.frameCount - s_wide.frame;
	if (s_wide.world != tr.world || s_wide.pic != tr.sunShadowArrayImage->texnum || s_wide.width != R_OUT_ShadowFar(0.0f) || since < 0 || since >= 5
		|| DistanceSquared(eye, s_wide.mid) > s_wide.width * s_wide.width * 0.0009f || DotProduct(sun, s_wide.sun) < 0.999999f) return false;
	memcpy(mvp, s_wide.mvp, sizeof(matrix_t));
	return true;
}
void R_OUT_WideDrawn(const vec3_t eye, const vec3_t sun, const float* mvp)
{
	s_wide.world = tr.world; s_wide.pic = tr.sunShadowArrayImage->texnum; s_wide.width = R_OUT_ShadowFar(0.0f); s_wide.frame = tr.frameCount;
	VectorCopy(eye, s_wide.mid); VectorCopy(sun, s_wide.sun); memcpy(s_wide.mvp, mvp, sizeof(matrix_t));
}

// ---------------------------------------------------------------- pictures
static GLuint Tex2D(const GLenum target, const int w, const int h, const int layers, const GLenum fmt, const GLenum pf, const std::vector<const byte*>& px, const bool wrap)
{
	GLuint t; qglGenTextures(1, &t); qglBindTexture(target, t);
	qglPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	if (layers)
	{
		qglTexImage3D(target, 0, fmt, w, h, layers, 0, pf, GL_UNSIGNED_BYTE, nullptr);
		for (int i = 0; i < layers; i++) if (px[i]) qglTexSubImage3D(target, 0, 0, 0, i, w, h, 1, pf, GL_UNSIGNED_BYTE, px[i]);
	}
	else qglTexImage2D(target, 0, fmt, w, h, 0, pf, GL_UNSIGNED_BYTE, px[0]);
	qglPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	qglTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
	qglTexParameteri(target, GL_TEXTURE_MAX_LEVEL, 12);
	qglGenerateMipmap(target);
	qglTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	qglTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	qglTexParameteri(target, GL_TEXTURE_WRAP_S, wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE);
	qglTexParameteri(target, GL_TEXTURE_WRAP_T, wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE);
	if (wrap && glConfig.maxTextureFilterAnisotropy > 0) qglTexParameteri(target, GL_TEXTURE_MAX_ANISOTROPY_EXT, Q_min(8, static_cast<int>(glConfig.maxTextureFilterAnisotropy)));
	return t;
}

// the walls and things of an open world come packed (BC1 / BC3 with their mips): a quarter to an eighth of the memory, and quick to load
image_t* R_OUT_Picture(const char* name, const imgType_t type, const int flags)
{
	const size_t l = strlen(s_o.prefix);
	if (!R_OUT() || !l || Q_stricmpn(name, s_o.prefix, l) || !qglCompressedTexImage2D)
		return nullptr;
	char path[MAX_QPATH + 8]; COM_StripExtension(name, path, sizeof(path)); Q_strcat(path, sizeof(path), ".dds");
	void* buf = nullptr;
	const int len = ri.FS_ReadFile(path, &buf);
	if (len < 128 + 8 || !buf) { if (buf) ri.FS_FreeFile(buf); return nullptr; }
	const byte* b = static_cast<const byte*>(buf); const uint32_t* d = static_cast<const uint32_t*>(buf);
	int h = d[3], w = d[4], n = Q_max(1, static_cast<int>(d[7])); const bool five = d[21] == 0x35545844;	// "DXT5", else "DXT1"
	image_t* image = nullptr;
	if (d[0] == 0x20534444 && w > 0 && h > 0 && w <= 8192 && h <= 8192 && (five || d[21] == 0x31545844))
	{
		static byte dot[16 * 4]; memset(dot, 128, sizeof(dot));
		image = R_CreateImage(name, dot, 4, 4, type, flags | IMGFLAG_MUTABLE, 0);
		qglDeleteTextures(1, &image->texnum); qglGenTextures(1, &image->texnum);
		GL_SelectTexture(0); qglBindTexture(GL_TEXTURE_2D, image->texnum); glState.currenttextures[0] = image->texnum;
		const GLenum fmt = flags & IMGFLAG_SRGB ? five ? GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT : GL_COMPRESSED_SRGB_S3TC_DXT1_EXT : five ? GL_COMPRESSED_RGBA_S3TC_DXT5_EXT : GL_COMPRESSED_RGB_S3TC_DXT1_EXT;
		int at = 128, level = 0, skip = flags & IMGFLAG_PICMIP ? Com_Clampi(0, 6, r_picmip->integer) : 0;
		for (int i = 0; i < n; i++, w = Q_max(1, w / 2), h = Q_max(1, h / 2))
		{
			const int size = ((w + 3) / 4) * ((h + 3) / 4) * (five ? 16 : 8);
			if (at + size > len) break;
			if (skip > 0 && i + 1 < n) skip--;
			else { if (!level) { image->width = image->uploadWidth = w; image->height = image->uploadHeight = h; } qglCompressedTexImage2D(GL_TEXTURE_2D, level++, fmt, w, h, 0, size, b + at); }
			at += size;
		}
		image->internalFormat = fmt;
		const GLint wrap = flags & IMGFLAG_CLAMPTOEDGE ? GL_CLAMP_TO_EDGE : GL_REPEAT;
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, Q_max(0, level - 1));
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap); qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		if (glConfig.maxTextureFilterAnisotropy > 0) qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, Com_Clampi(1, static_cast<int>(glConfig.maxTextureFilterAnisotropy), Q_max(8, r_ext_texture_filter_anisotropic->integer)));
	}
	ri.FS_FreeFile(buf);
	return image;
}

void R_OUT_Shutdown(const bool lost)
{
	if (!lost && s_tex[0]) qglDeleteTextures(6, s_tex);
	if (!lost) qglDeleteTextures(6, s_sky);
	memset(s_tex, 0, sizeof(s_tex)); memset(s_sky, 0, sizeof(s_sky));
	s_rooms.clear(); s_inside.clear(); s_insideBits.clear(); s_roomGrid.clear(); s_macro.clear(); s_range.clear(); s_lod.clear(); s_lamps.clear(); s_lampGrid.clear();
}

void R_OUT_LoadPlaces(const char* map);
static void LoadActors(const char* map); static void LoadRides(const char* map);
static void LoadRooms(const char* map)
{	// where the rooms are, whose they are and how light
	void* buf = nullptr;
	const int len = ri.FS_ReadFile(va("rendmd/%s/rooms.bin", map), &buf);
	if (len > 8 && buf)
	{
		const int n = static_cast<int*>(buf)[1]; const float* f = static_cast<const float*>(buf) + 2;
		if (len >= 8 + n * 64)
		{
			s_rooms.resize(n); memcpy(s_rooms.data(), f, static_cast<size_t>(n) * 64);
			if (len >= 12 + n * 84)
			{
				const byte* q = static_cast<const byte*>(buf) + 8 + n * 64; uint32_t bits; memcpy(&bits, q + n * 20, 4);
				if (static_cast<size_t>(len) >= 12 + static_cast<size_t>(n) * 84 + bits)
				{
					s_roomHouse.resize(n); memcpy(s_roomHouse.data(), q, n * 4); s_inside.resize(n); memcpy(s_inside.data(), q + n * 4, n * 16);
					s_insideBits.assign(q + n * 20 + 4, q + n * 20 + 4 + bits);
				}
			}
			s_gridN = 256; s_gridStep = s_o.map[2] / s_gridN; s_roomGrid.resize(static_cast<size_t>(s_gridN) * s_gridN);
			for (int i = 0; i < n; i++)
			{	// a room reaches into the squares round its middle
				const int x = static_cast<int>((s_rooms[i].mid[0] - s_o.map[0]) / s_gridStep), y = static_cast<int>((s_rooms[i].mid[1] - s_o.map[1]) / s_gridStep);
				for (int b = y - 1; b <= y + 1; b++) for (int a = x - 1; a <= x + 1; a++)
					if (a >= 0 && b >= 0 && a < s_gridN && b < s_gridN) s_roomGrid[b * s_gridN + a].push_back(i);
			}
		}
		ri.FS_FreeFile(buf);
	}
}

void R_OUT_LoadWorld(const char* map)
{
	if (!s_o.on) return;
	R_OUT_LoadPlaces(map);
	LoadActors(map); LoadRides(map);
	if (!R_AAA()) { LoadRooms(map); return; }	// plain rend2: no pictures of the ground, the map's own textures and colours
	auto pic = [&](const char* name, int& w, int& h) { byte* p = nullptr; R_LoadImage(va("rendmd/%s/%s", map, name), &p, &w, &h); if (!p) ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": rendmd/%s/%s is missing\n", map, name); return p; };
	if (s_tex[0]) { qglDeleteTextures(6, s_tex); memset(s_tex, 0, sizeof(s_tex)); }
	qglDeleteTextures(6, s_sky); memset(s_sky, 0, sizeof(s_sky));
	GL_SelectTexture(0);
	static const char* const layer[5] = { "sand", "clay", "gravel", "rock", "plaster" };
	for (int k = 0; k < 2; k++)
	{	// colour with height in alpha; normal, roughness, hollows
		std::vector<const byte*> px; int w = 0, h = 0, W = 1024;
		for (const char* l : layer) { byte* p = pic(va("%s_%s", l, k ? "n" : "a"), w, h); if (p && (w != W || h != W)) { Z_Free(p); p = nullptr; } px.push_back(p); }
		s_tex[k] = Tex2D(GL_TEXTURE_2D_ARRAY, W, W, 5, k ? GL_RGBA8 : GL_SRGB8_ALPHA8, GL_RGBA, px, true);
		for (const byte* p : px) if (p) Z_Free(const_cast<byte*>(p));
	}
	static const char* const name[4] = { "macro", "splat", "wash", "town" };
	for (int k = 0; k < 4; k++)
	{
		int w = 0, h = 0;
		if (k == 2)
		{	// grey, as it is: a picture of this size would need four times the room
			void* raw = nullptr; const int n = ri.FS_ReadFile(va("rendmd/%s/wash.raw", map), &raw);
			if (n > 0 && raw)
			{
				w = static_cast<int>(sqrtf(static_cast<float>(n)) + 0.5f);
				if (w * w == n) s_tex[2 + k] = Tex2D(GL_TEXTURE_2D, w, w, 0, GL_R8, GL_RED, { static_cast<byte*>(raw) }, false);
				ri.FS_FreeFile(raw);
			}
			else ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": rendmd/%s/wash.raw is missing\n", map);
			continue;
		}
		byte* p = pic(name[k], w, h);
		if (!p) continue;
		if (k == 0)
		{
			s_macroSize = w / 4; s_macro.resize(static_cast<size_t>(s_macroSize) * s_macroSize);
			for (int y = 0; y < s_macroSize; y++) for (int x = 0; x < s_macroSize; x++) s_macro[y * s_macroSize + x] = p[((y * 4 + 2) * w + x * 4 + 2) * 4];
		}
		s_tex[2 + k] = Tex2D(GL_TEXTURE_2D, w, h, 0, GL_RGBA8, GL_RGBA, { p }, false);
		Z_Free(p);
	}
	for (int k = 0; k < 2 && s_o.times > 0; k++)
	{	// the night: stars of the upper half as an equal area disc, the moon as light and slopes
		int w = 0, h = 0; byte* p = pic(k ? "moon" : "stars", w, h);
		if (!p) break;
		s_sky[k] = Tex2D(GL_TEXTURE_2D, w, h, 0, k ? GL_RGBA8 : GL_SRGB8_ALPHA8, GL_RGBA, { p }, false);
		Z_Free(p);
	}
	for (int k = 0; k < s_o.times; k++) if (s_o.time[k].pano > 0.0f)
	{	// all the way round, horizon at the bottom, straight up at the top; the middle looks along +x
		int w = 0, h = 0; byte* p = pic(va("sky_%s", s_o.time[k].name), w, h);
		if (!p) { s_o.time[k].pano = 0.0f; continue; }
		s_sky[2 + k] = Tex2D(GL_TEXTURE_2D, w, h, 0, GL_SRGB8_ALPHA8, GL_RGBA, { p }, true);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		Z_Free(p);
	}
	qglBindTexture(GL_TEXTURE_2D, 0); glState.currenttextures[0] = 0; qglBindTexture(GL_TEXTURE_2D_ARRAY, 0);

	LoadRooms(map);
	void* buf = nullptr;
	if (ri.FS_ReadFile(va("rendmd/%s/lamps.bin", map), &buf) > 8 && buf)
	{
		const int n = static_cast<int*>(buf)[1];
		s_lamps.resize(n); memcpy(s_lamps.data(), static_cast<int*>(buf) + 2, static_cast<size_t>(n) * sizeof(lamp_t));
		s_gridN = 256; s_gridStep = s_o.map[2] / s_gridN; s_lampGrid.resize(static_cast<size_t>(s_gridN) * s_gridN);
		for (int i = 0; i < n; i++)
		{
			const float fx = (s_lamps[i].at[0] - s_o.map[0]) / s_gridStep, fy = (s_lamps[i].at[1] - s_o.map[1]) / s_gridStep;
			for (int b = static_cast<int>(fy - 0.4f); b <= static_cast<int>(fy + 0.4f); b++) for (int a = static_cast<int>(fx - 0.4f); a <= static_cast<int>(fx + 0.4f); a++)
				if (a >= 0 && b >= 0 && a < s_gridN && b < s_gridN) s_lampGrid[b * s_gridN + a].push_back(i);
		}
		ri.FS_FreeFile(buf);
	}
	ri.Printf(PRINT_ALL, REND_LOOK_NAME ": ground of the open world, %d rooms, %d lamps, GL error %x\n", static_cast<int>(s_rooms.size()), static_cast<int>(s_lamps.size()), qglGetError());
}

static void Bounce(const time_t_& t, vec3_t o)
{	// what the lit sand throws back
	static const float sand[3] = { 0.42f, 0.315f, 0.215f };
	for (int i = 0; i < 3; i++) o[i] = 1.25f * sand[i] * (t.sun[i] * Q_max(0.12f, sinf(t.pitch)) + t.sky[i]);
}

bool R_OUT_Entity(const vec3_t p, trRefEntity_t* ent)
{
	if (!R_OUT()) return false;
	const time_t_& t = Now();
	float sky = 1.0f; vec3_t lamp = {}; float best = 9.0f;
	const int gx = static_cast<int>((p[0] - s_o.map[0]) / Q_max(1.0f, s_gridStep)), gy = static_cast<int>((p[1] - s_o.map[1]) / Q_max(1.0f, s_gridStep));
	if (!s_roomGrid.empty() && gx >= 0 && gy >= 0 && gx < s_gridN && gy < s_gridN)
		for (const int i : s_roomGrid[gy * s_gridN + gx])
		{
			const room_t& r = s_rooms[i]; vec3_t d; VectorSubtract(p, r.mid, d);
			const float m = Q_max(fabsf(DotProduct(d, r.ax[0])), Q_max(fabsf(DotProduct(d, r.ax[1])), fabsf(DotProduct(d, r.ax[2]))));
			if (m <= 1.0f && m < best) { best = m; sky = r.sky; VectorScale(r.light, DimRoom(r.light), lamp); }
		}
	if (best > 1.0f && s_macroSize)
	{
		const int x = static_cast<int>((p[0] - s_o.map[0]) / s_o.map[2] * s_macroSize), y = static_cast<int>((p[1] - s_o.map[1]) / s_o.map[2] * s_macroSize);
		if (x >= 0 && y >= 0 && x < s_macroSize && y < s_macroSize) sky = 0.25f + 0.75f * s_macro[y * s_macroSize + x] / 255.0f;
	}
	vec3_t up, down; Bounce(t, down); VectorCopy(t.sky, up);
	VectorClear(ent->ambientLight);
	for (int f = 0; f < 6; f++)
	{
		const float u = f == 4 ? 1.0f : f == 5 ? 0.0f : 0.5f;
		for (int i = 0; i < 3; i++)
		{
			ent->ambientCube[f][i] = 255.0f * (sky * (up[i] * u + down[i] * (1.0f - u)) + lamp[i]);
			ent->ambientLight[i] += ent->ambientCube[f][i] / 6.0f;
		}
		ent->ambientCube[f][3] = 1.0f;
	}
	if (!s_lampGrid.empty() && gx >= 0 && gy >= 0 && gx < s_gridN && gy < s_gridN)
		for (const int i : s_lampGrid[gy * s_gridN + gx])
		{	// the lamps near by, from their side
			const lamp_t& l = s_lamps[i]; const bool in = best <= 1.0f;
			const float k = l.out > 0.5f ? in ? 0.0f : t.lamps : in ? 0.6f : 0.0f;
			if (k <= 0.0f) continue;
			vec3_t d; VectorSubtract(l.at, p, d); const float m = VectorNormalize(d) / 36.0f;
			if (m > 18.0f) continue;
			const float w = k * 255.0f * Com_Clamp(0.0f, 1.0f, (18.0f - m) / 8.0f) / Q_max(0.8f, m * m);
			for (int f = 0; f < 6; f++)
			{	// faces: +x -x +y -y +z -z
				const float q = Q_max(0.0f, f & 1 ? -d[f >> 1] : d[f >> 1]) + 0.12f;
				for (int c = 0; c < 3; c++) { ent->ambientCube[f][c] += w * q * l.c[c]; ent->ambientLight[c] += w * q * l.c[c] / 6.0f; }
			}
		}
	VectorScale(t.sun, 255.0f, ent->directedLight);
	SunDir(ent->lightDir);
	return true;
}

void R_OUT_Fill(vec4_t* o)
{
	memset(o, 0, sizeof(vec4_t) * 6);
	if (!R_OUT()) return;
	const time_t_& t = Now();
	VectorSet4(o[0], 1.0f, R_OUT_ShadowFar(0.0f), tanf(t.pitch), t.lamps);
	VectorCopy(t.sun, o[1]); VectorCopy(t.sky, o[2]); Bounce(t, o[3]);
	VectorSet4(o[4], s_o.map[0], s_o.map[1], 1.0f / s_o.map[2], s_o.map[2]);
	VectorSet4(o[5], s_o.town[0] - 0.5f * s_o.town[2], s_o.town[1] - 0.5f * s_o.town[2], s_o.town[2] > 0.0f ? 1.0f / s_o.town[2] : 0.0f, s_o.bad[3]);
	for (int i = 0; i < 3; i++) o[1 + i][3] = s_o.bad[i];
}

void RB_OUT_Bind()
{
	if (!R_OUT()) return;
	for (int i = 0; i < 6; i++)
	{
		qglActiveTexture(GL_TEXTURE0 + TB_OUTDOOR + i);
		qglBindTexture(i < 2 ? GL_TEXTURE_2D_ARRAY : GL_TEXTURE_2D, s_tex[i]);
	}
	qglActiveTexture(GL_TEXTURE0 + glState.currenttmu);
}

// what the sky and haze pass needs: 7 vectors
void R_OUT_Air(vec4_t* o, const vec3_t eye)
{
	const time_t_& t = Now(); vec3_t d; SunDir(d);
	VectorSet4(o[0], d[0], d[1], d[2], DEG2RAD(t.disc));
	VectorCopy(t.sun, o[1]); o[1][3] = t.density;
	VectorCopy(t.zenith, o[2]); o[2][3] = 1.0f / Q_max(1.0f, t.height);
	VectorCopy(t.horizon, o[3]);
	const float dx = eye[0] - s_o.town[0], dy = eye[1] - s_o.town[1];
	const float n = Com_Clamp(0.0f, 1.0f, 1.0f - (sqrtf(dx * dx + dy * dy) - s_o.town[3]) / Q_max(1.0f, s_o.town[3]));
	o[3][3] = s_o.town[3] > 0.0f ? n * n * (3.0f - 2.0f * n) : 0.0f;	// dust of the town
	VectorCopy(t.haze, o[4]);
	const float bx = eye[0] - s_o.bare[0], by = eye[1] - s_o.bare[1];
	const float b = s_o.bare[2] > 0.0f ? Com_Clamp(0.0f, 1.0f, (sqrtf(bx * bx + by * by) - s_o.bare[2]) / s_o.bare[2]) : 1.0f;
	o[4][3] = b;
	VectorSet4(o[5], t.stars, t.lamps, t.moon, t.pano);
}

// ---------------------------------------------------------------- places: rooms with live lights and air of their own
/* rendmd/<map>/places.cfg
  place <name> <reach> [stops]                            everything after it belongs to it, x y z in its own room
  at x y z yaw                                            where it stands (more than one: the same room built again)
  light x y z  radius  r g b  flicker speed               a lamp; flicker 0-1
  beam  x y z  dx dy dz  length  r0 r1  r g b  strength   a shaft of light
  steam x y z  radius height  r g b  strength speed       rising steam
  haze  x y z  radius height  r g b  strength speed       smoke that hangs in the room
  when <time names or all>                                what follows is there only then
*/
struct piece_t { int kind, when; vec3_t p, d; float r0, r1, len; vec3_t c; float strength, speed; };
struct place_t_ { char name[32]; float reach, mood; std::vector<piece_t> parts; std::vector<std::vector<float>> at; };
static std::vector<place_t_> s_places;

void R_OUT_LoadPlaces(const char* map)
{
	s_places.clear();
	void* buf = nullptr;
	if (ri.FS_ReadFile(va("rendmd/%s/places.cfg", map), &buf) <= 0 || !buf) return;
	const char* p = static_cast<const char*>(buf);
	int when = 15;
	RMD_BeginParse();
	for (;;)
	{
		const char* t = COM_ParseExt(&p, qtrue);
		if (!t[0]) break;
		char key[32]; Q_strncpyz(key, t, sizeof(key));
		if (!Q_stricmp(key, "when"))
		{
			when = 0;
			while ((t = COM_ParseExt(&p, qfalse))[0]) for (int i = 0; i < 4; i++) if (!Q_stricmp(t, "all") || (i < s_o.times && !Q_stricmp(t, s_o.time[i].name))) when |= 1 << i;
			continue;
		}
		float a[16] = {}; char first[32] = {}; int n = 0;
		while ((t = COM_ParseExt(&p, qfalse))[0]) if (n < 16) { if (!n) Q_strncpyz(first, t, sizeof(first)); a[n++] = static_cast<float>(atof(t)); }
		if (!Q_stricmp(key, "place")) { place_t_ q{}; Q_strncpyz(q.name, first, sizeof(q.name)); q.reach = a[1]; q.mood = a[2]; s_places.push_back(q); continue; }
		if (s_places.empty()) continue;
		place_t_& q = s_places.back();
		if (!Q_stricmp(key, "at")) { q.at.push_back({ a[0], a[1], a[2], DEG2RAD(a[3]) }); continue; }
		piece_t e{}; e.when = when; VectorSet(e.p, a[0], a[1], a[2]);
		if (!Q_stricmp(key, "light")) { e.kind = 0; e.r0 = a[3]; VectorSet(e.c, a[4], a[5], a[6]); e.strength = a[7]; e.speed = a[8]; }
		else if (!Q_stricmp(key, "beam")) { e.kind = 1; VectorSet(e.d, a[3], a[4], a[5]); VectorNormalize(e.d); e.len = a[6]; e.r0 = a[7]; e.r1 = a[8]; VectorSet(e.c, a[9], a[10], a[11]); e.strength = a[12]; }
		else if (!Q_stricmp(key, "steam") || !Q_stricmp(key, "haze")) { e.kind = !Q_stricmp(key, "steam") ? 2 : 3; VectorSet(e.d, 0, 0, 1); e.r0 = e.r1 = a[3]; e.len = a[4]; VectorSet(e.c, a[5], a[6], a[7]); e.strength = a[8]; e.speed = a[9]; }
		else continue;
		q.parts.push_back(e);
	}
	RMD_EndParse();
	ri.FS_FreeFile(buf);
}

// ---------------------------------------------------------------- people, droids and animals that live in the map
/* rendmd/<map>/actors.cfg
  model <name> <md3> <pictures a second> <size of the model> <seen from> [own light 0-1]
  actor <name> x y z yaw start [size]                      stands, sits, plays, dances
  walk  <name> start n  x y z  x y z ...                   goes round and round over n points
  speed <name> <units a second>                            of the walk
  glm   <name> <model.glm> <skin> <legs animation> <body animation or -> <weapon.glm or -> <size> <seen from> [stand-in <name>]
        a character of the game itself (its own skeleton and animations); the stand-in is used when the game has no such model
They are pictures only: nothing for the game to think about, so there can be many */
struct cast_t { char name[32]; char md3[MAX_QPATH]; qhandle_t h; float fps, size, far_, speed; int frames;
	bool glm; char weapon[MAX_QPATH]; qhandle_t skin; struct { int first, count, fps; } legs, body; };
struct actor_t { int cast; vec3_t at; float yaw, start, size; std::vector<float> way; float len; CGhoul2Info_v* g2; };
static std::vector<cast_t> s_cast; static std::vector<actor_t> s_actors;
static cvar_t* rmd_actors;

#ifdef SP_GAME
static void FreeActor(actor_t& a) { if (a.g2) { G2API_CleanGhoul2Models(*a.g2); operator delete(a.g2); a.g2 = nullptr; } }	// CleanGhoul2Models has run the destructor
#else
static void FreeActor(actor_t& a) { if (a.g2) G2API_CleanGhoul2Models(&a.g2); a.g2 = nullptr; }
#endif
void R_OUT_FreeActors() { for (actor_t& a : s_actors) FreeActor(a); s_actors.clear(); s_cast.clear(); }

static bool Exists(const char* file) { return ri.FS_ReadFile(file, nullptr) > 0; }
template <class T> static bool FindAnim(const char* glm, const char* name, T& to)
{	// the line of <name> in the animation.cfg beside the skeleton of this model
	const model_t* m = R_GetModelByHandle(RE_RegisterModel(glm));
	if (!m || m->type != MOD_MDXM || !m->data.glm || !name[0] || name[0] == '-') return false;
	char file[MAX_QPATH]; Q_strncpyz(file, m->data.glm->header->animName, sizeof(file));
	char* s = strrchr(file, '/'); if (!s) return false;
	s[0] = 0; Q_strcat(file, sizeof(file), "/animation.cfg");
	void* buf = nullptr; bool ok = false;
	if (ri.FS_ReadFile(file, &buf) <= 0 || !buf) return false;
	const size_t n = strlen(name);
	for (const char* p = static_cast<const char*>(buf); p && *p; p = strchr(p, '\n'), p = p ? p + 1 : p)
	{
		while (*p == ' ' || *p == '\t') p++;
		if (Q_stricmpn(p, name, n) || (p[n] != ' ' && p[n] != '\t')) continue;
		int loop; ok = sscanf(p + n, "%d %d %d %d", &to.first, &to.count, &loop, &to.fps) == 4 && to.count > 0; to.fps = abs(to.fps); break;
	}
	ri.FS_FreeFile(buf);
	return ok;
}
static bool Dress(actor_t& a, const cast_t& c, const int time)
{	// a character of the game is made when somebody comes near
#ifdef SP_GAME
	a.g2 = new (operator new(sizeof(CGhoul2Info_v))) CGhoul2Info_v;
	const int k = G2API_InitGhoul2Model(*a.g2, c.md3, c.h, c.skin, 0, 0, 0);
#else
	const int k = G2API_InitGhoul2Model(&a.g2, c.md3, c.h, c.skin, 0, 0, 0);
#endif
	if (k < 0) { FreeActor(a); return false; }
	CGhoul2Info_v& g = *a.g2;
#ifdef SP_GAME
	auto bolt = [&](const char* name) { return G2API_AddBolt(&g[0], name); };
	auto arm = [&]() { return G2API_InitGhoul2Model(g, c.weapon, 0, 0, 0, 0, 0); };
	auto attach = [&](int model, int to) { G2API_AttachG2Model(&g[model], &g[0], to, 0); };
	auto anim = [&](const char* bone, int first, int last, float speed, float at) { G2API_SetBoneAnim(&g[0], bone, first, last, BONE_ANIM_OVERRIDE_LOOP, speed, time, at, -1); };
	G2API_SetSkin(&g[0], c.skin, c.skin);
#else
	auto bolt = [&](const char* name) { return G2API_AddBolt(g, 0, name); };
	auto arm = [&]() { return G2API_InitGhoul2Model(&a.g2, c.weapon, 0, 0, 0, 0, 0); };
	auto attach = [&](int model, int to) { G2API_AttachG2Model(g, model, g, to, 0); };
	auto anim = [&](const char* bone, int first, int last, float speed, float at) { G2API_SetBoneAnim(g, 0, bone, first, last, BONE_ANIM_OVERRIDE_LOOP, speed, time, at, -1); };
	G2API_SetSkin(g, 0, c.skin, c.skin);
#endif
	auto play = [&](const char* bone, const auto& m) { if (m.count > 0) anim(bone, m.first, m.first + m.count, m.fps * 0.05f, m.first + a.start * 0.98f * (m.count - 1)); };
	play("model_root", c.legs); play("lower_lumbar", c.body);
	if (c.weapon[0])
	{
		const int hand = bolt("*r_hand"), w = hand >= 0 ? arm() : -1;
		if (w > 0) attach(w, hand);
		if (w <= 0) ri.Printf(PRINT_DEVELOPER, REND_LOOK_NAME ": %s has no hand for %s\n", c.name, c.weapon);
	}
	return true;
}

static void LoadActors(const char* map)
{
	R_OUT_FreeActors();
	rmd_actors = RMD_Cvar("rmd_actors", "1", CVAR_ARCHIVE);	// people, droids and animals of a map: 0 none, 1 = seen as far as the map says, 0.5 half that way
	void* buf = nullptr;
	if (ri.FS_ReadFile(va("rendmd/%s/actors.cfg", map), &buf) <= 0 || !buf) return;
	const char* p = static_cast<const char*>(buf);
	auto find = [](const char* n) { for (size_t i = 0; i < s_cast.size(); i++) if (!Q_stricmp(s_cast[i].name, n)) return static_cast<int>(i); return -1; };
	RMD_BeginParse();
	for (;;)
	{
		const char* t = COM_ParseExt(&p, qtrue);
		if (!t[0]) break;
		char key[32], name[32]; Q_strncpyz(key, t, sizeof(key)); Q_strncpyz(name, COM_ParseExt(&p, qfalse), sizeof(name));
		auto num = [&]() { return static_cast<float>(atof(COM_ParseExt(&p, qfalse))); };
		if (!Q_stricmp(key, "model"))
		{
			cast_t c{}; Q_strncpyz(c.name, name, sizeof(c.name)); Q_strncpyz(c.md3, COM_ParseExt(&p, qfalse), sizeof(c.md3));
			c.fps = num(); c.size = num(); c.far_ = num(); c.speed = 50.0f; if (c.size <= 0.0f) c.size = 1.0f;
			c.h = RE_RegisterModel(c.md3); const model_t* m = R_GetModelByHandle(c.h);
			c.frames = c.h && m && m->type == MOD_MESH && m->data.mdv[0] ? m->data.mdv[0]->numFrames : 0;
			if (!c.frames) ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": %s is missing\n", c.md3);
			s_cast.push_back(c);
		}
		else if (!Q_stricmp(key, "glm"))
		{
			cast_t c{}; c.glm = true; Q_strncpyz(c.name, name, sizeof(c.name)); Q_strncpyz(c.md3, COM_ParseExt(&p, qfalse), sizeof(c.md3));
			char skin[64], legs[64], body[64], arms[MAX_QPATH], other[32];
			Q_strncpyz(skin, COM_ParseExt(&p, qfalse), sizeof(skin)); Q_strncpyz(legs, COM_ParseExt(&p, qfalse), sizeof(legs)); Q_strncpyz(body, COM_ParseExt(&p, qfalse), sizeof(body)); Q_strncpyz(arms, COM_ParseExt(&p, qfalse), sizeof(arms));
			c.size = num(); c.far_ = num(); c.speed = 55.0f; if (c.size <= 0.0f) c.size = 1.0f;
			Q_strncpyz(other, COM_ParseExt(&p, qfalse), sizeof(other));
			if (Exists(c.md3) && FindAnim(c.md3, legs, c.legs))
			{
				char dir[MAX_QPATH]; Q_strncpyz(dir, c.md3, sizeof(dir)); if (char* s = strrchr(dir, '/')) *s = 0;
				c.h = RE_RegisterModel(c.md3); c.skin = RE_RegisterSkin(va("%s/model_%s.skin", dir, skin)); c.frames = 1;
				FindAnim(c.md3, body, c.body);
				if (arms[0] != '-' && Exists(arms)) Q_strncpyz(c.weapon, arms, sizeof(c.weapon));
			}
			else if (const int i = find(other); i >= 0) { c = s_cast[i]; Q_strncpyz(c.name, name, sizeof(c.name)); }
			else ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": %s is missing\n", c.md3);
			s_cast.push_back(c);
		}
		else if (!Q_stricmp(key, "speed")) { const int i = find(name); const float v = num(); if (i >= 0) s_cast[i].speed = v; }
		else if (!Q_stricmp(key, "actor"))
		{
			actor_t a{}; a.cast = find(name); for (int i = 0; i < 3; i++) a.at[i] = num();
			a.yaw = num(); a.start = num(); a.size = num(); if (a.size <= 0.0f) a.size = 1.0f;
			if (a.cast >= 0 && s_cast[a.cast].frames) s_actors.push_back(a);
		}
		else if (!Q_stricmp(key, "walk"))
		{
			actor_t a{}; a.cast = find(name); a.start = num(); a.size = 1.0f; const int n = Com_Clampi(0, 4096, static_cast<int>(num()));
			a.way.resize(n * 4 + 4);
			for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++) a.way[i * 4 + k] = num();
			if (n < 2) { SkipRestOfLine(&p); continue; }
			for (int k = 0; k < 3; k++) a.way[n * 4 + k] = a.way[k];
			for (int i = 0; i < n; i++) { a.way[i * 4 + 3] = a.len; a.len += Q_max(0.01f, Distance(&a.way[i * 4], &a.way[i * 4 + 4])); }
			a.way[n * 4 + 3] = a.len;
			if (a.cast >= 0 && s_cast[a.cast].frames) s_actors.push_back(a);
		}
		SkipRestOfLine(&p);
	}
	RMD_EndParse();
	ri.FS_FreeFile(buf);
	ri.Printf(PRINT_ALL, REND_LOOK_NAME ": %d people and animals in %d models\n", static_cast<int>(s_actors.size()), static_cast<int>(s_cast.size()));
}

// ---------------------------------------------------------------- ships, speeders and other things on their way: rides.cfg, see rmd_rides.h
struct ride_draw_t { ride_t r; qhandle_t h, glow; int frames; vec3_t last; float carry; bool known; };
static std::vector<ride_draw_t> s_rides;
static void LoadRides(const char* map)
{
	s_rides.clear();
	void* buf = nullptr;
	if (ri.FS_ReadFile(va("rendmd/%s/rides.cfg", map), &buf) <= 0 || !buf) return;
	for (ride_t& r : Rides_Read(static_cast<const char*>(buf)))
	{
		ride_draw_t d{}; d.h = RE_RegisterModel(r.model.c_str()); d.glow = r.glow.empty() ? 0 : RE_RegisterModel(r.glow.c_str());
		const model_t* m = R_GetModelByHandle(d.h); d.frames = d.h && m && m->type == MOD_MESH && m->data.mdv[0] ? m->data.mdv[0]->numFrames : 0;
		if (!d.frames) { ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": %s is missing\n", r.model.c_str()); continue; }
		d.r = std::move(r); s_rides.push_back(std::move(d));
	}
	ri.FS_FreeFile(buf);
	ri.Printf(PRINT_ALL, REND_LOOK_NAME ": %d ships and vehicles on their way\n", static_cast<int>(s_rides.size()));
}
static void AddRides(const refdef_t* fd, const float see)
{
	for (const ride_draw_t& d : s_rides)
	{
		float v[8]; Ride_At(d.r, fd->time * 0.001, v);
		if (DistanceSquared(v, fd->vieworg) > d.r.seen * d.r.seen * see * see) continue;
		refEntity_t e; memset(&e, 0, sizeof(e));
		e.reType = RT_MODEL; e.hModel = d.h; VectorCopy(v, e.origin); VectorCopy(v, e.oldorigin); VectorCopy(v, e.lightingOrigin); e.lightingOrigin[2] += 60.0f;
		const vec3_t ang = { v[4], v[3], v[5] }; AnglesToAxis(ang, e.axis);
		if (fabsf(d.r.size - 1.0f) > 0.001f) { for (int i = 0; i < 3; i++) VectorScale(e.axis[i], d.r.size, e.axis[i]); e.nonNormalizedAxes = qtrue; }
		const float f = Com_Clamp(0.0f, 1.0f, v[6]) * (d.frames - 1); e.oldframe = Q_min(d.frames - 1, static_cast<int>(f)); e.frame = Q_min(d.frames - 1, e.oldframe + 1); e.backlerp = 1.0f - (f - static_cast<int>(f));
		e.shaderRGBA[0] = e.shaderRGBA[1] = e.shaderRGBA[2] = e.shaderRGBA[3] = 255; e.renderfx = RF_LIGHTING_ORIGIN;
		RE_AddRefEntityToScene(&e);
		if (!d.glow || v[7] <= 0.02f) continue;
		e.hModel = d.glow; e.frame = e.oldframe = 0; e.backlerp = 0.0f; e.renderfx |= RF_NOSHADOW;
		const float flick = 0.94f + 0.06f * sinf(fd->time * 0.071f); e.shaderRGBA[0] = e.shaderRGBA[1] = e.shaderRGBA[2] = static_cast<byte>(255.0f * Com_Clamp(0.0f, 1.0f, v[7]) * flick);
		RE_AddRefEntityToScene(&e);
	}
}

static void OnWay(const actor_t& a, float s, vec3_t o)
{
	s -= a.len * floorf(s / a.len);
	int lo = 0, hi = static_cast<int>(a.way.size() / 4) - 1;
	while (hi - lo > 1) { const int m = (lo + hi) / 2; (a.way[m * 4 + 3] <= s ? lo : hi) = m; }
	const float* p = &a.way[lo * 4], * q = p + 4; const float f = Com_Clamp(0.0f, 1.0f, (s - p[3]) / Q_max(0.01f, q[3] - p[3]));
	for (int k = 0; k < 3; k++) o[k] = p[k] + (q[k] - p[k]) * f;
}

void R_OUT_Actors(const refdef_t* fd)
{
	if (!R_OUT_Map() || (s_actors.empty() && s_rides.empty()) || (fd->rdflags & (RDF_NOWORLDMODEL | RDF_SKYBOXPORTAL)) || rmd_actors->value <= 0.0f) return;
	const float see = Com_Clamp(0.1f, 4.0f, rmd_actors->value), t = fd->time * 0.001f;
	AddRides(fd, see);
	for (actor_t& a : s_actors)
	{
		const cast_t& c = s_cast[a.cast]; vec3_t at; float yaw = a.yaw;
		if (a.g2 && Distance(a.len > 0.0f ? &a.way[0] : a.at, fd->vieworg) > c.far_ * see + a.len + 1000.0f) FreeActor(a);
		VectorCopy(a.at, at);
		if (a.len > 0.0f)
		{	// the feet keep their place on the ground: pictures go with the way
			const float s = (t + a.start * 300.0f) * c.speed; vec3_t b, d;
			OnWay(a, s, at);
			if (DistanceSquared(at, fd->vieworg) > c.far_ * c.far_ * see * see) continue;
			OnWay(a, s - 14.0f, b); OnWay(a, s + 14.0f, d); VectorSubtract(d, b, d);
			yaw = RAD2DEG(atan2f(d[1], d[0]));
		}
		else if (DistanceSquared(at, fd->vieworg) > c.far_ * c.far_ * see * see) continue;
		refEntity_t e; memset(&e, 0, sizeof(e));
		e.reType = RT_MODEL; e.hModel = c.h; VectorCopy(at, e.origin); VectorCopy(at, e.oldorigin); VectorCopy(at, e.lightingOrigin); e.lightingOrigin[2] += 30.0f;
		const vec3_t ang = { 0.0f, yaw, 0.0f }; AnglesToAxis(ang, e.axis);
		const float k = c.size * a.size;
		if (c.glm)
		{
			if (!a.g2 && !Dress(a, c, fd->time)) continue;
			e.ghoul2 = a.g2; e.radius = 80.0f * k; e.origin[2] += 24.0f * k; VectorCopy(e.origin, e.oldorigin); VectorCopy(e.origin, e.lightingOrigin);
			if (fabsf(k - 1.0f) > 0.001f) VectorSet(e.modelScale, k, k, k);
			e.shaderRGBA[0] = e.shaderRGBA[1] = e.shaderRGBA[2] = e.shaderRGBA[3] = 255;
			RE_AddRefEntityToScene(&e);
			continue;
		}
		if (fabsf(k - 1.0f) > 0.001f) { for (int i = 0; i < 3; i++) VectorScale(e.axis[i], k, e.axis[i]); e.nonNormalizedAxes = qtrue; }
		float f = (t + a.start * 97.0f) * c.fps; f -= c.frames * floorf(f / c.frames);
		e.oldframe = Q_min(c.frames - 1, static_cast<int>(f)); e.frame = (e.oldframe + 1) % c.frames; e.backlerp = 1.0f - (f - static_cast<int>(f));
		e.shaderRGBA[0] = e.shaderRGBA[1] = e.shaderRGBA[2] = 205; e.shaderRGBA[3] = 255; e.renderfx = RF_LIGHTING_ORIGIN;
		RE_AddRefEntityToScene(&e);
	}
}

static const place_t_* PlaceAt(const vec3_t eye, const float** at)
{
	if (!R_OUT()) return nullptr;
	for (const place_t_& q : s_places) for (const auto& a : q.at)
		if (fabsf(eye[2] - a[2]) < 0.6f * q.reach && Distance(eye, a.data()) < q.reach) { *at = a.data(); return &q; }
	return nullptr;
}
static void ToWorld(const float* at, const vec3_t p, vec3_t o, const bool point)
{
	const float c = cosf(at[3]), s = sinf(at[3]);
	o[0] = c * p[0] - s * p[1]; o[1] = s * p[0] + c * p[1]; o[2] = p[2];
	if (point) VectorAdd(o, at, o);
}

int R_OUT_Lights(dlight_t* to, const int room, const vec3_t eye, const int time)
{
	const float* at; const place_t_* q = PlaceAt(eye, &at);
	static int last; const float step = Com_Clamp(0.0f, 0.25f, (time - last) * 0.001f); last = time;
	s_mood += ((q ? q->mood : 0.0f) - s_mood) * Q_min(1.0f, step * 2.5f);
	if (!q) return 0;
	int n = 0, k = 0;
	for (const piece_t& e : q->parts)
	{
		k++;
		if (e.kind || n >= room || !(e.when >> TimeNow() & 1)) continue;
		dlight_t* d = to + n++; memset(d, 0, sizeof(*d));
		ToWorld(at, e.p, d->origin, true);
		const float t = time * 0.001f * e.speed + k * 7.3f, w = 1.0f + e.strength * (0.5f * sinf(t * 6.1f) * sinf(t * 2.3f + 1.0f) + 0.5f * sinf(t * 13.7f + sinf(t * 5.0f) * 2.0f));
		VectorScale(e.c, w, d->color); d->radius = e.r0; d->additive = 1;
	}
	return n;
}

int R_OUT_Beams(vec4_t* to, const int room, const vec3_t eye)
{
	const float* at; const place_t_* q = PlaceAt(eye, &at);
	if (!q) return 0;
	int n = 0;
	for (const piece_t& e : q->parts)
	{
		if (!e.kind || n >= room || !(e.when >> TimeNow() & 1)) continue;
		vec4_t* o = to + n++ * 4; vec3_t p, d;
		ToWorld(at, e.p, p, true); ToWorld(at, e.d, d, false);
		VectorCopy(p, o[0]); o[0][3] = static_cast<float>(e.kind);
		VectorCopy(d, o[1]); o[1][3] = e.len;
		VectorScale(e.c, e.strength, o[2]); o[2][3] = e.speed;
		VectorSet4(o[3], e.r0, e.r1, 0.0f, 0.0f);
	}
	return n;
}

// ---------------------------------------------------------------- dust: the wind over the sand, whirlwinds, and what feet and engines throw up
struct puff_t { vec3_t at, vel; float r, grow, dense, life, age, seed; };
struct mover_t { vec3_t at; int time; float carry; };
static std::vector<puff_t> s_puffs;
static std::unordered_map<const void*, mover_t> s_movers;
static int s_dustTime; static float s_dustGround, s_dustOpen; static bool s_dustSeen;
static const float WIND[2] = { 0.80f, 0.60f };

static float Rnd() { static unsigned s = 9127; s = s * 1664525u + 1013904223u; return (s >> 8) * (1.0f / 16777216.0f); }
static void GroundTrace(trace_t* res, const vec3_t from, const vec3_t to)
{
#ifdef SP_GAME
	ri.SV_Trace(res, from, nullptr, nullptr, to, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
	ri.CM_BoxTrace(res, from, to, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, 0);
#endif
}
// the ground under a place; false where there is none near, or a roof above
static bool SandUnder(const vec3_t at, const float deep, float* z)
{
	trace_t tr_; vec3_t a, b; VectorCopy(at, a); VectorCopy(at, b); a[2] += 8.0f; b[2] -= deep;
	GroundTrace(&tr_, a, b);
	if (tr_.fraction >= 1.0f || tr_.startsolid) return false;
	*z = tr_.endpos[2];
	VectorCopy(at, b); b[2] += 2500.0f;
	GroundTrace(&tr_, a, b);
	return tr_.fraction >= 1.0f;
}
static void Puff(const vec3_t at, const vec3_t vel, const float r, const float grow, const float dense, const float life)
{
	if (s_puffs.size() >= 320) s_puffs.erase(s_puffs.begin());
	puff_t p; VectorCopy(at, p.at); VectorCopy(vel, p.vel); p.r = r; p.grow = grow; p.dense = dense; p.life = life; p.age = 0.0f; p.seed = Rnd() * 100.0f;
	s_puffs.push_back(p);
}
// what something that moves over the sand throws up
static void Trail(const void* who, const vec3_t org, const refdef_t* fd)
{
	mover_t& m = s_movers[who];
	vec3_t way; VectorSubtract(org, m.at, way); const float len = VectorLength(way), step = (fd->time - m.time) * 0.001f;
	const bool known = m.time && step > 0.0f && step < 0.5f && len < 4000.0f * step + 1.0f;
	m.time = fd->time; VectorCopy(org, m.at);
	if (!known) { m.carry = 0.0f; return; }
	const float speed = len / step; m.carry += len;
	const bool fast = speed > 330.0f; const float every = fast ? 46.0f : 52.0f;
	if (speed < 90.0f || m.carry < every) { if (speed < 90.0f) m.carry = Q_min(m.carry, every * 0.5f); return; }
	float ground; vec3_t at; VectorCopy(org, at);
	if (!SandUnder(at, fast ? 150.0f : 60.0f, &ground)) { m.carry = 0.0f; return; }
	vec3_t dir, side; VectorScale(way, 1.0f / Q_max(len, 0.01f), dir); VectorSet(side, -dir[1], dir[0], 0.0f);
	const float power = Com_Clamp(0.0f, 1.0f, (speed - 330.0f) / 900.0f);
	for (int n = Q_min(6, static_cast<int>(m.carry / every)); n > 0; n--)
	{
		m.carry -= every; vec3_t p, v; const float back = m.carry + Rnd() * 14.0f;
		if (!fast)
		{
			VectorMA(at, -back, dir, p); VectorMA(p, (Rnd() - 0.5f) * 14.0f, side, p); p[2] = ground + 3.0f;
			VectorSet(v, dir[0] * 12.0f + (Rnd() - 0.5f) * 16.0f, dir[1] * 12.0f + (Rnd() - 0.5f) * 16.0f, 10.0f + Rnd() * 10.0f);
			Puff(p, v, 5.0f + 4.0f * Rnd(), 11.0f, 0.10f + 0.12f * Com_Clamp(0.0f, 1.0f, (speed - 90.0f) / 200.0f), 1.3f + Rnd());
			continue;
		}
		for (int s = -1; s <= 1; s++)
		{	// a tall plume in the middle, two low wakes that roll outwards
			VectorMA(at, -back - 34.0f, dir, p); VectorMA(p, s * (24.0f + 10.0f * Rnd()), side, p); p[2] = ground + 7.0f;
			const float out = s * (70.0f + 110.0f * power), up = s ? 14.0f + 20.0f * Rnd() : 36.0f + (50.0f + 60.0f * Rnd()) * power;
			VectorSet(v, dir[0] * speed * 0.16f + side[0] * out + (Rnd() - 0.5f) * 40.0f, dir[1] * speed * 0.16f + side[1] * out + (Rnd() - 0.5f) * 40.0f, up);
			if (s && (n & 1)) continue;
			Puff(p, v, 17.0f + 12.0f * Rnd(), (s ? 46.0f : 66.0f) + 46.0f * power, (s ? 0.55f : 0.95f) + 0.55f * power, 3.0f + 2.4f * Rnd() + 1.6f * power);
		}
	}
}
static void RideDust(const refdef_t* fd, const float dt)
{
	for (ride_draw_t& d : s_rides)
	{
		const ride_t& r = d.r;
		if (r.dust.empty() || r.dust == "none") continue;
		float v[8]; Ride_At(r, fd->time * 0.001, v);
		if (DistanceSquared(v, fd->vieworg) > 9000.0f * 9000.0f) { d.known = false; continue; }
		if (r.dust == "speeder") { vec3_t o = { v[0], v[1], v[2] + 10.0f }; Trail(&d, o, fd); continue; }
		vec3_t way; VectorSubtract(v, d.last, way); VectorCopy(v, d.last);
		if (!d.known) { d.known = true; d.carry = 0.0f; continue; }
		const float yaw = DEG2RAD(v[3]), cy = cosf(yaw), sy = sinf(yaw);
		if (r.dust == "tracks")
		{	// heavy tracks: low clouds along both sides and behind
			const float speed = VectorLength(way) / Q_max(0.001f, dt); if (speed < 20.0f || speed > 3000.0f) continue;
			d.carry += dt * 9.0f * Com_Clamp(0.0f, 1.0f, speed / 250.0f);
			for (; d.carry >= 1.0f; d.carry -= 1.0f)
			{
				const float side = Rnd() < 0.5f ? -1.0f : 1.0f, along = r.width * (1.1f - 3.2f * Rnd()), out = side * r.width * (0.75f + 0.35f * Rnd());
				vec3_t p = { v[0] + cy * along - sy * out, v[1] + sy * along + cy * out, v[2] + 16.0f }, w = { -sy * side * 60.0f + cy * 20.0f, cy * side * 60.0f + sy * 20.0f, 26.0f + 40.0f * Rnd() };
				Puff(p, w, 40.0f + 36.0f * Rnd(), 72.0f, 1.05f, 4.5f + 2.5f * Rnd());
			}
		}
		else if (r.dust == "jets" && v[7] > 0.05f)
		{	// jets press the sand outwards in a ring, more the lower they are
			float ground; const vec3_t o = { v[0], v[1], v[2] + 40.0f };
			if (!SandUnder(o, 1100.0f, &ground)) continue;
			const float near_ = Com_Clamp(0.0f, 1.0f, 1.0f - (v[2] - ground) / 950.0f); d.carry += dt * 34.0f * near_ * v[7];
			for (; d.carry >= 1.0f; d.carry -= 1.0f)
			{
				const float a = Rnd() * 6.2832f, c = cosf(a), s = sinf(a), q = r.width * (0.4f + 0.7f * Rnd());
				vec3_t p = { v[0] + c * q, v[1] + s * q, ground + 12.0f }, w = { c * (260.0f + 260.0f * near_), s * (260.0f + 260.0f * near_), 20.0f + 60.0f * Rnd() };
				Puff(p, w, 34.0f + 30.0f * Rnd(), 110.0f, 0.95f * near_ + 0.2f, 3.0f + 2.6f * Rnd());
			}
		}
	}
}
void R_OUT_Dust(const refdef_t* fd, const trRefEntity_t* ents, const int count)
{
	if (!R_OUT() || (fd->rdflags & (RDF_NOWORLDMODEL | RDF_SKYBOXPORTAL)) || fd->time == s_dustTime) return;
	const int ms = fd->time - s_dustTime; s_dustTime = fd->time;
	if (ms < 0 || ms > 1000) { s_puffs.clear(); s_movers.clear(); return; }
	const float dt = ms * 0.001f;
	float z; const bool open = SandUnder(fd->vieworg, 6000.0f, &z);
	if (open) s_dustGround += (z - s_dustGround) * (fabsf(z - s_dustGround) > 200.0f ? 1.0f : Q_min(1.0f, dt * 6.0f));
	s_dustOpen += ((open ? 1.0f : 0.0f) - s_dustOpen) * Q_min(1.0f, dt * 2.0f);
	for (size_t i = 0; i < s_puffs.size();)
	{
		puff_t& p = s_puffs[i]; p.age += dt;
		if (p.age >= p.life) { s_puffs[i] = s_puffs.back(); s_puffs.pop_back(); continue; }
		const float slow = expf(-1.9f * dt);
		for (int k = 0; k < 2; k++) p.vel[k] = WIND[k] * 34.0f + (p.vel[k] - WIND[k] * 34.0f) * slow;
		p.vel[2] = 5.0f + (p.vel[2] - 5.0f) * slow;
		VectorMA(p.at, dt, p.vel, p.at); p.r += p.grow * dt; p.grow *= expf(-0.55f * dt);
		i++;
	}
	for (int i = 0; i < count; i++)
	{
		const refEntity_t& e = ents[i].e;
		if (e.reType != RT_MODEL || !e.ghoul2 || !static_cast<CGhoul2Info_v*>(e.ghoul2)->IsValid()) continue;
		if (DistanceSquared(e.origin, fd->vieworg) > 6000.0f * 6000.0f) continue;
		Trail(static_cast<CGhoul2Info_v*>(e.ghoul2), e.origin, fd);
	}
	RideDust(fd, dt);
	if (s_movers.size() > 512) for (auto it = s_movers.begin(); it != s_movers.end();) it = fd->time - it->second.time > 3000 ? s_movers.erase(it) : std::next(it);
}
// for the picture: p[0] = open air here, ground, wind strength, puffs  p[1] = whirlwinds; puffs as place and size, how dense (4 in one)
int R_OUT_DustLook(vec4_t* head, vec4_t* whirl, vec4_t* place, float* dense, const int room, const vec3_t eye)
{
	std::vector<std::pair<float, int>> order;
	for (int i = 0; i < static_cast<int>(s_puffs.size()); i++) order.emplace_back(Distance(s_puffs[i].at, eye) - s_puffs[i].r * 3.0f, i);
	const int n = Q_min(room, static_cast<int>(order.size()));
	std::partial_sort(order.begin(), order.begin() + n, order.end());
	for (int i = 0; i < n; i++)
	{
		const puff_t& p = s_puffs[order[i].second]; const float t = p.age / p.life;
		VectorCopy(p.at, place[i]); place[i][3] = p.r;
		dense[i] = p.dense * Com_Clamp(0.0f, 1.0f, p.age * 7.0f) * powf(1.0f - t, 1.6f) * Q_min(1.0f, 26.0f / p.r + 0.28f);
	}
	const float dx = eye[0] - s_o.town[0], dy = eye[1] - s_o.town[1], town = s_o.town[3] > 0.0f ? Com_Clamp(0.0f, 1.0f, (sqrtf(dx * dx + dy * dy) - s_o.town[3] * 0.45f) / (s_o.town[3] * 0.5f)) : 1.0f;
	const float when[3] = { 1.0f, 0.85f, 0.45f };
	VectorSet4(head[0], s_dustOpen, s_dustGround, (0.30f + 0.70f * town) * when[Com_Clampi(0, 2, TimeNow())], static_cast<float>(n));
	// whirlwinds: one in each square of 26000 units, wandering in its middle; the four nearest squares by day
	int k = 0; const float S = 26000.0f;
	if (TimeNow() < 2)
	{
		const int cx = static_cast<int>(floorf(eye[0] / S - 0.5f)), cy = static_cast<int>(floorf(eye[1] / S - 0.5f));
		for (int j = 0; j < 4; j++)
		{
			const int x = cx + (j & 1), y = cy + (j >> 1); const float h = fabsf(sinf(x * 127.1f + y * 311.7f) * 43758.5f), r = h - floorf(h), t = s_dustTime * 0.001f;
			vec3_t at; VectorSet(at, (x + 0.5f + 0.27f * sinf(t * 0.021f + r * 40.0f)) * S, (y + 0.5f + 0.27f * cosf(t * 0.017f + r * 70.0f)) * S, eye[2] + 9000.0f);
			const float tx = at[0] - s_o.town[0], ty = at[1] - s_o.town[1];
			if (tx * tx + ty * ty < s_o.town[3] * s_o.town[3] * 0.8f) continue;
			const float live = Com_Clamp(0.0f, 1.0f, sinf(t * 0.045f + r * 90.0f) * 2.0f + 0.9f);
			if (live <= 0.0f) continue;
			static struct { vec3_t at; int time; } known[4]; float& z = known[j].at[2];
			if (s_dustTime - known[j].time > 400 || s_dustTime < known[j].time || fabsf(known[j].at[0] - at[0]) > 900.0f || fabsf(known[j].at[1] - at[1]) > 900.0f)
			{
				trace_t g; vec3_t down; VectorCopy(at, down); down[2] -= 30000.0f;
				GroundTrace(&g, at, down);
				VectorCopy(at, known[j].at); known[j].time = s_dustTime; z = g.fraction < 1.0f ? g.endpos[2] : s_dustGround;
			}
			VectorSet4(whirl[k * 2], at[0], at[1], z, 46.0f + 70.0f * r); VectorSet4(whirl[k * 2 + 1], 2000.0f + 2600.0f * r, r * 60.0f, live, 0.0f); k++;
		}
	}
	head[1][3] = static_cast<float>(k);
	return n;
}
bool R_OUT_Day() { return R_OUT() && TimeNow() == 0; }
