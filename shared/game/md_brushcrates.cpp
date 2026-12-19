// The map's own crates of brushes - see md_brushcrates.h
#include "md_brushcrates.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
	// the map file (RBSP 1, as Jedi Academy's)
	constexpr int BSP_LUMPS = 18;
	constexpr int LUMP_SHADERS = 1, LUMP_PLANES = 2, LUMP_MODELS = 7, LUMP_BRUSHES = 8, LUMP_BRUSHSIDES = 9, LUMP_DRAWVERTS = 10,
		LUMP_DRAWINDEXES = 11, LUMP_SURFACES = 13;
	constexpr int SHADER_SIZE = 72, PLANE_SIZE = 16, MODEL_SIZE = 40, BRUSH_SIZE = 12, SIDE_SIZE = 12, VERT_SIZE = 80,
		SURFACE_SIZE = 148;
	constexpr int CONTENTS_SOLID = 1;

	constexpr float HALF_LEAST = 2.0f, HALF_MOST = 128.0f; // (units: half a side of one)
	constexpr float ON_FACE = 1.5f; // (units: a point of a surface lies on a side so near it - a side a little aslant too)
	// A side that leans this much (the z of its normal) still stands: a crate the mapper turned by hand is no exact box -
	// t1_sour's two by Chewie (brushes 1974, 1975) have one side 0.4 degrees aslant (DH 2026-12-12, jp_kiste1: not taken)
	constexpr float STAND_TILT = 0.02f;
	constexpr float SIDE_ALIGN = 0.998f; // (and the sides of one box meet so near a right angle: 3.6 degrees)

	struct Face
	{
		int shader; // in s_shaders
		float st[6]; // s = st[0] u + st[1] v + st[2], t = st[3] u + st[4] v + st[5] (u, v: along the side, from its corner)
	};

	struct Crate
	{
		mdCrate_t pub;
		Face faces[6]; // +x -x +y -y +z -z (its own axes)
	};

	std::string s_map;
	std::vector<Crate> s_crates;
	std::vector<std::string> s_shaders; // the textures the crates' sides have

	struct Map
	{
		const unsigned char* data = nullptr;
		int size = 0;
		int ofs[BSP_LUMPS] = {}, len[BSP_LUMPS] = {};

		bool Read(const unsigned char* d, const int n)
		{
			data = d;
			size = n;
			if (n < 8 + BSP_LUMPS * 8 || memcmp(d, "RBSP", 4) != 0)
			{
				return false;
			}
			for (int i = 0; i < BSP_LUMPS; i++)
			{
				memcpy(&ofs[i], d + 8 + i * 8, 4);
				memcpy(&len[i], d + 12 + i * 8, 4);
				if (ofs[i] < 0 || len[i] < 0 || ofs[i] + len[i] > n)
				{
					return false;
				}
			}
			return true;
		}
		int Count(const int lump, const int item) const { return len[lump] / item; }
		int Int(const int lump, const int item, const int i, const int at) const
		{
			int v;
			memcpy(&v, data + ofs[lump] + item * i + at, 4);
			return v;
		}
		float Float(const int lump, const int item, const int i, const int at) const
		{
			float v;
			memcpy(&v, data + ofs[lump] + item * i + at, 4);
			return v;
		}
		std::string ShaderName(const int i) const
		{
			if (i < 0 || i >= Count(LUMP_SHADERS, SHADER_SIZE))
			{
				return std::string();
			}
			char name[65] = {};
			memcpy(name, data + ofs[LUMP_SHADERS] + SHADER_SIZE * i, 64);
			for (char* c = name; *c; c++)
			{
				*c = *c >= 'A' && *c <= 'Z' ? static_cast<char>(*c + 'a' - 'A') : *c;
			}
			return name;
		}
	};

	bool IsCrateTexture(const std::string& name)
	{
		return name.find("crate") != std::string::npos || name.find("cargo") != std::string::npos;
	}

	bool IsSystemTexture(const std::string& name)
	{
		return name.compare(0, 16, "textures/system/") == 0 || name.compare(0, 16, "textures/common/") == 0;
	}

	// a crate's own axes in the world
	void Axes(const mdCrate_t& c, float x[3], float y[3])
	{
		const float a = c.yaw * 3.14159265358979f / 180.0f;
		x[0] = cosf(a);
		x[1] = sinf(a);
		x[2] = 0.0f;
		y[0] = -x[1];
		y[1] = x[0];
		y[2] = 0.0f;
	}

	// a point of the world in a crate's own axes, from its middle
	void ToLocal(const mdCrate_t& c, const float* p, float out[3])
	{
		float x[3], y[3];
		Axes(c, x, y);
		const float d[3] = { p[0] - c.origin[0], p[1] - c.origin[1], p[2] - c.origin[2] };
		out[0] = d[0] * x[0] + d[1] * x[1];
		out[1] = d[0] * y[0] + d[1] * y[1];
		out[2] = d[2];
	}

	// a side of the box (0 +x, 1 -x, 2 +y, 3 -y, 4 +z, 5 -z) in its own axes: its normal, the way along it to the right and
	// up as one sees it from outside (upright for those that stand; from above +y is up), its corner left below and its size
	void FaceFrame(const mdCrate_t& c, const int f, float n[3], float right[3], float up[3], float corner[3], float* w,
		float* h)
	{
		static const float axes[6][3] = { { 1, 0, 0 },{ -1, 0, 0 },{ 0, 1, 0 },{ 0, -1, 0 },{ 0, 0, 1 },{ 0, 0, -1 } };
		for (int k = 0; k < 3; k++)
		{
			n[k] = axes[f][k];
		}
		if (f < 4)
		{
			// right = up x normal (up the z axis)
			right[0] = -n[1];
			right[1] = n[0];
			right[2] = 0.0f;
			up[0] = up[1] = 0.0f;
			up[2] = 1.0f;
		}
		else
		{
			right[0] = f == 4 ? 1.0f : -1.0f;
			right[1] = right[2] = 0.0f;
			up[0] = up[2] = 0.0f;
			up[1] = 1.0f;
		}
		float hr = 0.0f, hu = 0.0f, hn = 0.0f;
		for (int k = 0; k < 3; k++)
		{
			hr += fabsf(right[k]) * c.half[k];
			hu += fabsf(up[k]) * c.half[k];
			hn += fabsf(n[k]) * c.half[k];
		}
		for (int k = 0; k < 3; k++)
		{
			corner[k] = n[k] * hn - right[k] * hr - up[k] * hu;
		}
		*w = 2.0f * hr;
		*h = 2.0f * hu;
	}

	// where a point (its own axes) is on a side: u, v from its corner, and how far off the side's plane
	void OnFace(const mdCrate_t& c, const int f, const float* local, float* u, float* v, float* off)
	{
		float n[3], r[3], up[3], corner[3], w, h;
		FaceFrame(c, f, n, r, up, corner, &w, &h);
		const float d[3] = { local[0] - corner[0], local[1] - corner[1], local[2] - corner[2] };
		*u = d[0] * r[0] + d[1] * r[1] + d[2] * r[2];
		*v = d[0] * up[0] + d[1] * up[1] + d[2] * up[2];
		*off = d[0] * n[0] + d[1] * n[1] + d[2] * n[2];
	}

	bool InFace(const mdCrate_t& c, const int f, const float* local)
	{
		float n[3], r[3], up[3], corner[3], w, h, u, v, off;
		FaceFrame(c, f, n, r, up, corner, &w, &h);
		OnFace(c, f, local, &u, &v, &off);
		return fabsf(off) <= ON_FACE && u >= -ON_FACE && u <= w + ON_FACE && v >= -ON_FACE && v <= h + ON_FACE;
	}

	// the texture's place on a side from the points of its surface that lie on it: qfalse, none (three not in a line)
	bool FitFace(const Map& m, const mdCrate_t& c, const int f, const int surface, float st[6])
	{
		const int first_vert = m.Int(LUMP_SURFACES, SURFACE_SIZE, surface, 12);
		const int num_verts = m.Int(LUMP_SURFACES, SURFACE_SIZE, surface, 16);
		const int verts = m.Count(LUMP_DRAWVERTS, VERT_SIZE);
		if (first_vert < 0 || num_verts <= 0 || first_vert + num_verts > verts)
		{
			return false;
		}
		struct P
		{
			float u, v, s, t;
		};
		std::vector<P> on;
		for (int i = first_vert; i < first_vert + num_verts; i++)
		{
			const float p[3] = { m.Float(LUMP_DRAWVERTS, VERT_SIZE, i, 0), m.Float(LUMP_DRAWVERTS, VERT_SIZE, i, 4),
				m.Float(LUMP_DRAWVERTS, VERT_SIZE, i, 8) };
			float local[3];
			ToLocal(c, p, local);
			if (!InFace(c, f, local))
			{
				continue;
			}
			P q{};
			float off;
			OnFace(c, f, local, &q.u, &q.v, &off);
			q.s = m.Float(LUMP_DRAWVERTS, VERT_SIZE, i, 12);
			q.t = m.Float(LUMP_DRAWVERTS, VERT_SIZE, i, 16);
			on.push_back(q);
		}
		if (on.size() < 3)
		{
			return false;
		}
		// three far apart: the first, the one furthest from it, the one furthest off the line of those two
		size_t b = 0, c3 = 0;
		float best = 0.0f;
		for (size_t i = 1; i < on.size(); i++)
		{
			const float d = (on[i].u - on[0].u) * (on[i].u - on[0].u) + (on[i].v - on[0].v) * (on[i].v - on[0].v);
			if (d > best)
			{
				best = d;
				b = i;
			}
		}
		best = 0.0f;
		for (size_t i = 1; i < on.size(); i++)
		{
			const float a = fabsf((on[b].u - on[0].u) * (on[i].v - on[0].v) - (on[b].v - on[0].v) * (on[i].u - on[0].u));
			if (a > best)
			{
				best = a;
				c3 = i;
			}
		}
		if (best < 1.0f) // (twice the area of the three: in a line)
		{
			return false;
		}
		const P& p0 = on[0];
		const P& p1 = on[b];
		const P& p2 = on[c3];
		// s = a u + b v + c through the three (Cramer)
		const float det = p0.u * (p1.v - p2.v) - p0.v * (p1.u - p2.u) + (p1.u * p2.v - p2.u * p1.v);
		if (fabsf(det) < 1.0e-6f)
		{
			return false;
		}
		for (int k = 0; k < 2; k++)
		{
			const float y0 = k ? p0.t : p0.s, y1 = k ? p1.t : p1.s, y2 = k ? p2.t : p2.s;
			const float a = (y0 * (p1.v - p2.v) - p0.v * (y1 - y2) + (y1 * p2.v - y2 * p1.v)) / det;
			const float bb = (p0.u * (y1 - y2) - y0 * (p1.u - p2.u) + (p1.u * y2 - p2.u * y1)) / det;
			const float cc = (p0.u * (p1.v * y2 - p2.v * y1) - p0.v * (p1.u * y2 - p2.u * y1) + y0 * (p1.u * p2.v - p2.u * p1.v)) / det;
			st[k * 3 + 0] = a;
			st[k * 3 + 1] = bb;
			st[k * 3 + 2] = cc;
		}
		return true;
	}

	int ShaderIndex(const std::string& name)
	{
		for (size_t i = 0; i < s_shaders.size(); i++)
		{
			if (s_shaders[i] == name)
			{
				return static_cast<int>(i);
			}
		}
		s_shaders.push_back(name);
		return static_cast<int>(s_shaders.size()) - 1;
	}

	// one brush of the world: a crate? (its box, sides, surfaces into 'out')
	bool ReadCrate(const Map& m, const int brush, Crate& out, int side_surface[6], std::string side_shader[6])
	{
		const int first_side = m.Int(LUMP_BRUSHES, BRUSH_SIZE, brush, 0);
		const int num_sides = m.Int(LUMP_BRUSHES, BRUSH_SIZE, brush, 4);
		const int brush_shader = m.Int(LUMP_BRUSHES, BRUSH_SIZE, brush, 8);
		const int sides = m.Count(LUMP_BRUSHSIDES, SIDE_SIZE);
		const int planes = m.Count(LUMP_PLANES, PLANE_SIZE);
		if (first_side < 0 || num_sides < 6 || first_side + num_sides > sides || brush_shader < 0
			|| brush_shader >= m.Count(LUMP_SHADERS, SHADER_SIZE))
		{
			return false;
		}
		if (!(m.Int(LUMP_SHADERS, SHADER_SIZE, brush_shader, 68) & CONTENTS_SOLID))
		{
			return false;
		}
		// its own sides (not the bevels the compiler added to a turned brush, "noshader")
		struct Side
		{
			float n[3] = {}, d = 0.0f;
			int surface = 0;
			std::string shader;
		};
		std::vector<Side> own;
		int crate_sides = 0;
		for (int s = first_side; s < first_side + num_sides; s++)
		{
			const int plane = m.Int(LUMP_BRUSHSIDES, SIDE_SIZE, s, 0);
			const std::string shader = m.ShaderName(m.Int(LUMP_BRUSHSIDES, SIDE_SIZE, s, 4));
			if (shader == "noshader" || shader.empty())
			{
				continue;
			}
			if (plane < 0 || plane >= planes)
			{
				return false;
			}
			if (IsCrateTexture(shader))
			{
				crate_sides++;
			}
			else if (!IsSystemTexture(shader))
			{
				return false; // (a side of something else)
			}
			Side side;
			for (int k = 0; k < 3; k++)
			{
				side.n[k] = m.Float(LUMP_PLANES, PLANE_SIZE, plane, k * 4);
			}
			side.d = m.Float(LUMP_PLANES, PLANE_SIZE, plane, 12);
			side.surface = m.Int(LUMP_BRUSHSIDES, SIDE_SIZE, s, 8);
			side.shader = shader;
			own.push_back(side);
		}
		if (own.size() != 6 || crate_sides < 2)
		{
			return false;
		}
		// upright: one side up, one down, four standing; the x axis the standing one most along the world's x
		int top = -1, bottom = -1, x_side = -1;
		float flat[6][2] = {}; // (the standing sides' normals level, as long as one)
		for (int i = 0; i < 6; i++)
		{
			if (own[i].n[2] > 0.999f)
			{
				top = i;
				continue;
			}
			if (own[i].n[2] < -0.999f)
			{
				bottom = i;
				continue;
			}
			if (fabsf(own[i].n[2]) > STAND_TILT)
			{
				return false;
			}
			const float level = sqrtf(own[i].n[0] * own[i].n[0] + own[i].n[1] * own[i].n[1]);
			flat[i][0] = own[i].n[0] / level;
			flat[i][1] = own[i].n[1] / level;
			if (x_side < 0 || flat[i][0] > flat[x_side][0])
			{
				x_side = i;
			}
		}
		if (top < 0 || bottom < 0 || x_side < 0)
		{
			return false;
		}
		const float x[3] = { flat[x_side][0], flat[x_side][1], 0.0f };
		const float y[3] = { -x[1], x[0], 0.0f };
		// the sides of the box in its own order: +x -x +y -y +z -z
		int order[6] = { x_side, -1, -1, -1, top, bottom };
		for (int i = 0; i < 6; i++)
		{
			if (i == top || i == bottom || i == x_side)
			{
				continue;
			}
			const float dx = flat[i][0] * x[0] + flat[i][1] * x[1];
			const float dy = flat[i][0] * y[0] + flat[i][1] * y[1];
			const int slot = dx < -SIDE_ALIGN ? 1 : dy > SIDE_ALIGN ? 2 : dy < -SIDE_ALIGN ? 3 : -1;
			if (slot < 0 || order[slot] >= 0)
			{
				return false; // (not a box)
			}
			order[slot] = i;
		}
		mdCrate_t& c = out.pub;
		memset(&c, 0, sizeof c);
		c.brush = brush;
		c.yaw = atan2f(x[1], x[0]) * 180.0f / 3.14159265358979f;
		// its box in its own axes: round its corners (each where three of its sides meet, in all six) - a brush a little
		// aslant has no two sides of a pair at the same way from its middle
		float low[3] = { 1.0e9f, 1.0e9f, 1.0e9f }, high[3] = { -1.0e9f, -1.0e9f, -1.0e9f };
		int corners = 0;
		for (int i = 0; i < 6; i++)
		{
			for (int j = i + 1; j < 6; j++)
			{
				for (int k = j + 1; k < 6; k++)
				{
					const float* a = own[i].n;
					const float* b = own[j].n;
					const float* e = own[k].n;
					const float det = a[0] * (b[1] * e[2] - b[2] * e[1]) - a[1] * (b[0] * e[2] - b[2] * e[0])
						+ a[2] * (b[0] * e[1] - b[1] * e[0]);
					if (fabsf(det) < 1.0e-4f)
					{
						continue; // (two of them alike: they meet in no point)
					}
					// (Cramer: the point on all three planes)
					const float da = own[i].d, db = own[j].d, de = own[k].d;
					float p[3];
					p[0] = (da * (b[1] * e[2] - b[2] * e[1]) - a[1] * (db * e[2] - b[2] * de) + a[2] * (db * e[1] - b[1] * de)) / det;
					p[1] = (a[0] * (db * e[2] - b[2] * de) - da * (b[0] * e[2] - b[2] * e[0]) + a[2] * (b[0] * de - db * e[0])) / det;
					p[2] = (a[0] * (b[1] * de - db * e[1]) - a[1] * (b[0] * de - db * e[0]) + da * (b[0] * e[1] - b[1] * e[0])) / det;
					bool inside = true;
					for (int s = 0; s < 6 && inside; s++)
					{
						inside = own[s].n[0] * p[0] + own[s].n[1] * p[1] + own[s].n[2] * p[2] <= own[s].d + 0.1f;
					}
					if (!inside)
					{
						continue;
					}
					const float local[3] = { p[0] * x[0] + p[1] * x[1], p[0] * y[0] + p[1] * y[1], p[2] };
					for (int q = 0; q < 3; q++)
					{
						low[q] = local[q] < low[q] ? local[q] : low[q];
						high[q] = local[q] > high[q] ? local[q] : high[q];
					}
					corners++;
				}
			}
		}
		if (corners < 8)
		{
			return false;
		}
		float middle[3];
		for (int k = 0; k < 3; k++)
		{
			middle[k] = 0.5f * (low[k] + high[k]);
			c.half[k] = 0.5f * (high[k] - low[k]);
			if (c.half[k] < HALF_LEAST || c.half[k] > HALF_MOST)
			{
				return false;
			}
		}
		for (int k = 0; k < 3; k++)
		{
			c.origin[k] = middle[0] * x[k] + middle[1] * y[k];
		}
		c.origin[2] = middle[2];
		// the box round it in the world
		const float ex = fabsf(x[0]) * c.half[0] + fabsf(y[0]) * c.half[1];
		const float ey = fabsf(x[1]) * c.half[0] + fabsf(y[1]) * c.half[1];
		c.mins[0] = c.origin[0] - ex;
		c.maxs[0] = c.origin[0] + ex;
		c.mins[1] = c.origin[1] - ey;
		c.maxs[1] = c.origin[1] + ey;
		c.mins[2] = c.origin[2] - c.half[2];
		c.maxs[2] = c.origin[2] + c.half[2];
		for (int f = 0; f < 6; f++)
		{
			side_surface[f] = own[order[f]].surface;
			side_shader[f] = own[order[f]].shader;
		}
		return true;
	}

	// how often its texture is on a side along its width (u) and height (v)
	void Repeats(const Crate& c, const int f, float* ru, float* rv)
	{
		float n[3], r[3], up[3], corner[3], w, h;
		FaceFrame(c.pub, f, n, r, up, corner, &w, &h);
		const float* st = c.faces[f].st;
		*ru = sqrtf(st[0] * st[0] + st[3] * st[3]) * w;
		*rv = sqrtf(st[1] * st[1] + st[4] * st[4]) * h;
	}

	// Several crates in one brush (DH 2026-12-12, asked whether a tall one is to fly as one block or as the crates it shows:
	// "2 kisten"): the mapper built a stack of two as one brush 128 high, the texture of one crate twice on each side
	// (t1_sour: 31 of them; two side by side, 128 x 64, the texture twice along; a 2 x 2 x 1 block of four too). Along
	// each of its axes: how many crates its sides show - the sides' texture that many times along it, a whole number
	// (most of the sides that have a texture there say so; one the mapper stretched, or that lies against a wall, may
	// not). 1: one along it.
	constexpr float REPEAT_SLACK = 0.1f; // (t1_sour's: 2.00, a few 2.03 on a crate turned by hand)
	constexpr float PIECE_LEAST = 24.0f; // (units: a crate's side at least)
	constexpr int PIECES_MOST = 8;

	int AlongAxis(const Crate& c, const bool real[6], const int axis, int votes_for[6])
	{
		// the sides along the axis: x - the side ones facing y (u), the level ones (u); y - those facing x (u), the level
		// ones (v); z - the four standing ones (v)
		struct Along
		{
			int face;
			bool v;
		};
		static const Along along[3][4] = {
			{ { 2, false },{ 3, false },{ 4, false },{ 5, false } },
			{ { 0, false },{ 1, false },{ 4, true },{ 5, true } },
			{ { 0, true },{ 1, true },{ 2, true },{ 3, true } },
		};
		int count[PIECES_MOST + 1] = {};
		int valid = 0;
		for (int i = 0; i < 6; i++)
		{
			votes_for[i] = 0;
		}
		for (const Along& a : along[axis])
		{
			if (!real[a.face])
			{
				continue;
			}
			float ru, rv;
			Repeats(c, a.face, &ru, &rv);
			const float r = a.v ? rv : ru;
			if (r < 0.25f || r > 8.0f)
			{
				continue; // (the texture lies edge on to the side: stretched to a line, it says nothing)
			}
			valid++;
			const int k = static_cast<int>(lrintf(r));
			if (k >= 1 && k <= PIECES_MOST && fabsf(r - static_cast<float>(k)) <= REPEAT_SLACK)
			{
				count[k]++;
				votes_for[a.face] = k;
			}
		}
		int best = 1;
		for (int k = 2; k <= PIECES_MOST; k++)
		{
			if (count[k] > count[best])
			{
				best = k;
			}
		}
		if (best < 2 || count[best] < 2 || 2 * count[best] <= valid || 2.0f * c.pub.half[axis] / static_cast<float>(best) < PIECE_LEAST)
		{
			return 1;
		}
		return best;
	}

	// the box round a crate in the world (its middle, half sizes, yaw set)
	void WorldBox(mdCrate_t& c)
	{
		float x[3], y[3];
		Axes(c, x, y);
		const float ex = fabsf(x[0]) * c.half[0] + fabsf(y[0]) * c.half[1];
		const float ey = fabsf(x[1]) * c.half[0] + fabsf(y[1]) * c.half[1];
		c.mins[0] = c.origin[0] - ex;
		c.maxs[0] = c.origin[0] + ex;
		c.mins[1] = c.origin[1] - ey;
		c.maxs[1] = c.origin[1] + ey;
		c.mins[2] = c.origin[2] - c.half[2];
		c.maxs[2] = c.origin[2] + c.half[2];
	}

	// a crate as the crates it shows: each a crate of its own (the same brush, the same surfaces of the world, the same
	// group - they go together), its texture on each side where it is on the whole one there; those between them have the
	// whole one's sides' (a lid on top of the lower one, its underside under the upper one). Into 'out', the one alone if it
	// shows one
	void Pieces(const Crate& whole, const bool real[6], std::vector<Crate>& out)
	{
		int k[3];
		int votes[3][6];
		for (int a = 0; a < 3; a++)
		{
			k[a] = AlongAxis(whole, real, a, votes[a]);
		}
		if (k[0] * k[1] * k[2] <= 1 || k[0] * k[1] * k[2] > PIECES_MOST)
		{
			out.push_back(whole);
			return;
		}
		// a standing side that shows other than the rest along the up axis (stretched by the mapper): the side opposite's
		// texture, if that one shows as the rest (each crate of the stack a whole picture of a crate there)
		Crate base = whole;
		if (k[2] > 1)
		{
			for (int f = 0; f < 4; f++)
			{
				if (real[f] && votes[2][f] != k[2] && votes[2][f ^ 1] == k[2])
				{
					memcpy(base.faces[f].st, whole.faces[f ^ 1].st, sizeof base.faces[f].st);
				}
			}
		}
		float x[3], y[3];
		Axes(whole.pub, x, y);
		for (int iz = 0; iz < k[2]; iz++)
		{
			for (int iy = 0; iy < k[1]; iy++)
			{
				for (int ix = 0; ix < k[0]; ix++)
				{
					Crate p = base;
					const int i[3] = { ix, iy, iz };
					float off[3];
					for (int a = 0; a < 3; a++)
					{
						p.pub.half[a] = whole.pub.half[a] / static_cast<float>(k[a]);
						off[a] = -whole.pub.half[a] + p.pub.half[a] * static_cast<float>(2 * i[a] + 1);
					}
					for (int a = 0; a < 3; a++)
					{
						p.pub.origin[a] = whole.pub.origin[a] + off[0] * x[a] + off[1] * y[a];
					}
					p.pub.origin[2] = whole.pub.origin[2] + off[2];
					WorldBox(p.pub);
					// each side's texture where it lies on the whole one's side (or plane): its corner moved along that
					for (int f = 0; f < 6; f++)
					{
						float n[3], r[3], up[3], corner_whole[3], corner[3], w, h;
						FaceFrame(whole.pub, f, n, r, up, corner_whole, &w, &h);
						FaceFrame(p.pub, f, n, r, up, corner, &w, &h);
						float du = 0.0f, dv = 0.0f;
						for (int a = 0; a < 3; a++)
						{
							const float d = corner[a] + off[a] - corner_whole[a];
							du += d * r[a];
							dv += d * up[a];
						}
						float* st = p.faces[f].st;
						st[2] += st[0] * du + st[1] * dv;
						st[5] += st[3] * du + st[4] * dv;
					}
					out.push_back(p);
				}
			}
		}
	}

	int Root(std::vector<int>& parent, int i)
	{
		while (parent[i] != i)
		{
			parent[i] = parent[parent[i]];
			i = parent[i];
		}
		return i;
	}

	void Load(const Map& m)
	{
		const int surfaces = m.Count(LUMP_SURFACES, SURFACE_SIZE);
		const int indexes = m.Count(LUMP_DRAWINDEXES, 4);
		const int verts = m.Count(LUMP_DRAWVERTS, VERT_SIZE);
		if (m.Count(LUMP_MODELS, MODEL_SIZE) < 1)
		{
			return;
		}
		const int first_brush = m.Int(LUMP_MODELS, MODEL_SIZE, 0, 32);
		const int num_brushes = m.Int(LUMP_MODELS, MODEL_SIZE, 0, 36);
		const int brushes = m.Count(LUMP_BRUSHES, BRUSH_SIZE);
		// a surface with triangles in it?
		auto drawn = [&](const int s)
			{
				return s >= 0 && s < surfaces && m.Int(LUMP_SURFACES, SURFACE_SIZE, s, 24) > 0;
			};
		std::vector<int> surface_crate(surfaces > 0 ? surfaces : 1, -1); // the crate a surface is of (-2: of something else too)
		struct Found
		{
			Crate crate;
			int surface[6];
			std::string shader[6];
		};
		std::vector<Found> found;
		std::vector<int> brush_crate(brushes > 0 ? brushes : 1, -1);
		for (int b = first_brush; b < first_brush + num_brushes && b < brushes; b++)
		{
			Found f{};
			if (b < 0 || !ReadCrate(m, b, f.crate, f.surface, f.shader))
			{
				continue;
			}
			brush_crate[b] = static_cast<int>(found.size());
			found.push_back(f);
		}
		if (found.empty())
		{
			return;
		}
		// which surfaces the crates' sides have, and whether any other brush of the map names one of them
		std::vector<int> parent(found.size());
		for (size_t i = 0; i < found.size(); i++)
		{
			parent[i] = static_cast<int>(i);
		}
		std::vector<char> bad(found.size(), 0);
		const int all_sides = m.Count(LUMP_BRUSHSIDES, SIDE_SIZE);
		for (int b = 0; b < brushes; b++)
		{
			const int first_side = m.Int(LUMP_BRUSHES, BRUSH_SIZE, b, 0);
			const int num_sides = m.Int(LUMP_BRUSHES, BRUSH_SIZE, b, 4);
			for (int s = first_side; s >= 0 && s < first_side + num_sides && s < all_sides; s++)
			{
				const int surface = m.Int(LUMP_BRUSHSIDES, SIDE_SIZE, s, 8);
				if (!drawn(surface))
				{
					continue;
				}
				const int crate = brush_crate[b];
				int& owner = surface_crate[surface];
				if (crate < 0)
				{
					owner = -2;
				}
				else if (owner == -1)
				{
					owner = crate;
				}
				else if (owner >= 0 && owner != crate)
				{
					parent[Root(parent, owner)] = Root(parent, crate); // (one surface of two crates: a group)
				}
			}
		}
		// each surface of a crate: every triangle on a side of a crate of its group (else something else was joined in)
		for (int s = 0; s < surfaces; s++)
		{
			const int owner = surface_crate[s];
			if (owner == -1)
			{
				continue;
			}
			if (owner == -2)
			{
				continue; // (marked below: its crates)
			}
			const int group = Root(parent, owner);
			const int first_vert = m.Int(LUMP_SURFACES, SURFACE_SIZE, s, 12);
			const int first_index = m.Int(LUMP_SURFACES, SURFACE_SIZE, s, 20);
			const int num_indexes = m.Int(LUMP_SURFACES, SURFACE_SIZE, s, 24);
			bool ok = first_index >= 0 && first_index + num_indexes <= indexes;
			for (int t = 0; ok && t + 2 < num_indexes; t += 3)
			{
				float mid[3] = {};
				for (int k = 0; k < 3; k++)
				{
					const int v = first_vert + m.Int(LUMP_DRAWINDEXES, 4, first_index + t + k, 0);
					if (v < 0 || v >= verts)
					{
						ok = false;
						break;
					}
					for (int j = 0; j < 3; j++)
					{
						mid[j] += m.Float(LUMP_DRAWVERTS, VERT_SIZE, v, j * 4) / 3.0f;
					}
				}
				bool on_one = false;
				for (size_t i = 0; ok && !on_one && i < found.size(); i++)
				{
					if (Root(parent, static_cast<int>(i)) != group)
					{
						continue;
					}
					float local[3];
					ToLocal(found[i].crate.pub, mid, local);
					for (int f = 0; f < 6 && !on_one; f++)
					{
						on_one = InFace(found[i].crate.pub, f, local);
					}
				}
				ok = ok && on_one;
			}
			if (!ok)
			{
				bad[group] = 1;
			}
		}
		// a surface another brush names: its crates are none
		for (size_t i = 0; i < found.size(); i++)
		{
			for (int f = 0; f < 6; f++)
			{
				if (drawn(found[i].surface[f]) && surface_crate[found[i].surface[f]] == -2)
				{
					bad[Root(parent, static_cast<int>(i))] = 1;
				}
			}
		}
		// the crates: numbered as they come, their groups by the first of each
		std::vector<int> number(found.size(), -1);
		for (size_t i = 0; i < found.size() && s_crates.size() < MDC_MOST; i++)
		{
			const int group = Root(parent, static_cast<int>(i));
			if (bad[group])
			{
				continue;
			}
			Found& f = found[i];
			Crate c = f.crate;
			number[i] = static_cast<int>(s_crates.size());
			c.pub.group = number[i];
			for (size_t j = 0; j < i; j++)
			{
				if (number[j] >= 0 && Root(parent, static_cast<int>(j)) == group)
				{
					c.pub.group = s_crates[number[j]].pub.group;
					break;
				}
			}
			c.pub.numSurfaces = 0;
			bool fitted[6] = {};
			bool real[6] = {}; // (a side with its own surface and a crate's texture on it)
			for (int k = 0; k < 6; k++)
			{
				const int s = f.surface[k];
				if (drawn(s))
				{
					bool have = false;
					for (int j = 0; j < c.pub.numSurfaces; j++)
					{
						have = have || c.pub.surfaces[j] == s;
					}
					if (!have && c.pub.numSurfaces < MDC_MOST_SURFACES)
					{
						c.pub.surfaces[c.pub.numSurfaces++] = s;
					}
					fitted[k] = FitFace(m, c.pub, k, s, c.faces[k].st);
				}
				c.faces[k].shader = -1;
				if (!IsSystemTexture(f.shader[k]))
				{
					c.faces[k].shader = ShaderIndex(f.shader[k]);
				}
				real[k] = fitted[k] && c.faces[k].shader >= 0;
			}
			// a side without a surface (it stood on it, another crate stood against it): the texture of the side opposite as one
			// sees it from outside - else of another standing side, of the other level one, of any
			for (int k = 0; k < 6; k++)
			{
				if (fitted[k])
				{
					continue;
				}
				int from = fitted[k ^ 1] ? k ^ 1 : -1;
				for (int j = 0; j < 6 && from < 0; j++)
				{
					if (fitted[j] && (j < 4) == (k < 4))
					{
						from = j;
					}
				}
				for (int j = 0; j < 6 && from < 0; j++)
				{
					if (fitted[j])
					{
						from = j;
					}
				}
				if (from >= 0)
				{
					memcpy(c.faces[k].st, c.faces[from].st, sizeof c.faces[k].st);
					if (c.faces[k].shader < 0)
					{
						c.faces[k].shader = c.faces[from].shader;
					}
				}
				else
				{
					const float plain[6] = { 1.0f / 64.0f, 0.0f, 0.0f, 0.0f, -1.0f / 64.0f, 0.0f };
					memcpy(c.faces[k].st, plain, sizeof plain);
				}
			}
			int shader = -1;
			for (int k = 0; k < 6 && shader < 0; k++)
			{
				shader = c.faces[k].shader;
			}
			if (shader < 0)
			{
				number[i] = -1;
				continue; // (no texture of a crate on it at all)
			}
			for (int k = 0; k < 6; k++)
			{
				if (c.faces[k].shader < 0)
				{
					c.faces[k].shader = shader;
				}
			}
			// (a block that shows several crates: they, one after the other - the first one's number is the group's)
			std::vector<Crate> pieces;
			Pieces(c, real, pieces);
			if (s_crates.size() + pieces.size() > MDC_MOST)
			{
				pieces.assign(1, c);
			}
			for (const Crate& p : pieces)
			{
				s_crates.push_back(p);
			}
		}
	}

	void Put(std::vector<unsigned char>& out, const void* data, const size_t size)
	{
		const unsigned char* p = static_cast<const unsigned char*>(data);
		out.insert(out.end(), p, p + size);
	}
	void PutInt(std::vector<unsigned char>& out, const int v) { Put(out, &v, 4); }
	void PutFloat(std::vector<unsigned char>& out, const float v) { Put(out, &v, 4); }
	void PutName(std::vector<unsigned char>& out, const char* name, const size_t size)
	{
		std::vector<char> buf(size, 0);
		const size_t len = strlen(name);
		memcpy(buf.data(), name, len < size - 1 ? len : size - 1);
		Put(out, buf.data(), size);
	}
	void SetInt(std::vector<unsigned char>& out, const size_t at, const int v) { memcpy(out.data() + at, &v, 4); }

	// an md3 normal: (azimuth << 8) | angle from up, each 0 .. 255 round the circle
	short PackNormal(const float* n)
	{
		const float two_pi = 6.28318530717959f;
		float polar = acosf(n[2] > 1.0f ? 1.0f : n[2] < -1.0f ? -1.0f : n[2]);
		float azimuth = atan2f(n[1], n[0]);
		if (azimuth < 0.0f)
		{
			azimuth += two_pi;
		}
		const int lat = static_cast<int>(azimuth * 256.0f / two_pi + 0.5f) & 255;
		const int lng = static_cast<int>(polar * 256.0f / two_pi + 0.5f) & 255;
		return static_cast<short>(lat << 8 | lng);
	}
}

extern "C" {
	int MDC_Load(const char* map, const mdcReadFile_t read_file, const mdcFreeFile_t free_file)
	{
		if (!map || !read_file || !free_file)
		{
			return 0;
		}
		if (s_map == map)
		{
			return static_cast<int>(s_crates.size());
		}
		MDC_Clear();
		s_map = map;
		char path[256];
		snprintf(path, sizeof path, "maps/%s.bsp", map);
		void* buffer = nullptr;
		const long size = read_file(path, &buffer);
		if (!buffer || size <= 0)
		{
			return 0;
		}
		Map m;
		if (m.Read(static_cast<const unsigned char*>(buffer), static_cast<int>(size)))
		{
			Load(m);
		}
		free_file(buffer);
		return static_cast<int>(s_crates.size());
	}

	void MDC_Clear(void)
	{
		s_map.clear();
		s_crates.clear();
		s_shaders.clear();
	}

	int MDC_Count(void)
	{
		return static_cast<int>(s_crates.size());
	}

	const char* MDC_Map(void)
	{
		return s_map.c_str();
	}

	const mdCrate_t* MDC_Crate(const int crate)
	{
		return crate >= 0 && crate < static_cast<int>(s_crates.size()) ? &s_crates[crate].pub : nullptr;
	}

	int MDC_Touch(const int a, const int b)
	{
		const mdCrate_t* p = MDC_Crate(a);
		const mdCrate_t* q = MDC_Crate(b);
		if (!p || !q || a == b)
		{
			return 0;
		}
		for (int k = 0; k < 3; k++)
		{
			if (p->mins[k] > q->maxs[k] + 1.0f || q->mins[k] > p->maxs[k] + 1.0f)
			{
				return 0;
			}
		}
		return 1;
	}

	void MDC_ModelName(const int crate, char* name, const int size)
	{
		if (!name || size <= 0)
		{
			return;
		}
		// (the map's name in it: a renderer keeps a model it has read by its name, from map to map)
		snprintf(name, static_cast<size_t>(size), "models/md_crates/%s/%d.md3", s_map.c_str(), crate);
	}

	int MDC_Model(const int crate, unsigned char* out, const int most)
	{
		if (crate < 0 || crate >= static_cast<int>(s_crates.size()) || !out)
		{
			return 0;
		}
		const Crate& c = s_crates[crate];
		// one surface for each texture
		std::vector<int> textures;
		for (const Face& f : c.faces)
		{
			bool have = false;
			for (const int t : textures)
			{
				have = have || t == f.shader;
			}
			if (!have)
			{
				textures.push_back(f.shader);
			}
		}
		std::vector<unsigned char> md3;
		// the header
		Put(md3, "IDP3", 4);
		PutInt(md3, 15);
		PutName(md3, "md_crate", 64);
		PutInt(md3, 0); // flags
		PutInt(md3, 1); // frames
		PutInt(md3, 0); // tags
		PutInt(md3, static_cast<int>(textures.size()));
		PutInt(md3, 0); // skins
		const size_t ofs_frames = md3.size();
		PutInt(md3, 0);
		const size_t ofs_tags = md3.size();
		PutInt(md3, 0);
		const size_t ofs_surfaces = md3.size();
		PutInt(md3, 0);
		const size_t ofs_end = md3.size();
		PutInt(md3, 0);
		// its one frame
		SetInt(md3, ofs_frames, static_cast<int>(md3.size()));
		for (int k = 0; k < 3; k++)
		{
			PutFloat(md3, -c.pub.half[k]);
		}
		for (int k = 0; k < 3; k++)
		{
			PutFloat(md3, c.pub.half[k]);
		}
		for (int k = 0; k < 3; k++)
		{
			PutFloat(md3, 0.0f);
		}
		PutFloat(md3, sqrtf(c.pub.half[0] * c.pub.half[0] + c.pub.half[1] * c.pub.half[1] + c.pub.half[2] * c.pub.half[2]));
		PutName(md3, "md_crate", 16);
		SetInt(md3, ofs_tags, static_cast<int>(md3.size()));
		SetInt(md3, ofs_surfaces, static_cast<int>(md3.size()));
		for (size_t t = 0; t < textures.size(); t++)
		{
			std::vector<int> faces;
			for (int f = 0; f < 6; f++)
			{
				if (c.faces[f].shader == textures[t])
				{
					faces.push_back(f);
				}
			}
			const size_t start = md3.size();
			const int num_verts = static_cast<int>(faces.size()) * 4;
			const int num_tris = static_cast<int>(faces.size()) * 2;
			Put(md3, "IDP3", 4);
			char name[32];
			snprintf(name, sizeof name, "crate%d", static_cast<int>(t));
			PutName(md3, name, 64);
			PutInt(md3, 0); // flags
			PutInt(md3, 1); // frames
			PutInt(md3, 1); // shaders
			PutInt(md3, num_verts);
			PutInt(md3, num_tris);
			const size_t at_tris = md3.size();
			PutInt(md3, 0);
			const size_t at_shaders = md3.size();
			PutInt(md3, 0);
			const size_t at_st = md3.size();
			PutInt(md3, 0);
			const size_t at_xyz = md3.size();
			PutInt(md3, 0);
			const size_t at_end = md3.size();
			PutInt(md3, 0);
			SetInt(md3, at_shaders, static_cast<int>(md3.size() - start));
			PutName(md3, s_shaders[textures[t]].c_str(), 64);
			PutInt(md3, 0);
			// two triangles a side, turned as the map's are: (b - a) x (c - a) against the side's normal
			SetInt(md3, at_tris, static_cast<int>(md3.size() - start));
			for (int i = 0; i < static_cast<int>(faces.size()); i++)
			{
				const int v = i * 4;
				const int tris[6] = { v, v + 2, v + 1, v, v + 3, v + 2 };
				for (const int x : tris)
				{
					PutInt(md3, x);
				}
			}
			SetInt(md3, at_st, static_cast<int>(md3.size() - start));
			for (const int f : faces)
			{
				float n[3], r[3], up[3], corner[3], w, h;
				FaceFrame(c.pub, f, n, r, up, corner, &w, &h);
				const float uv[4][2] = { { 0.0f, 0.0f },{ w, 0.0f },{ w, h },{ 0.0f, h } };
				const float* st = c.faces[f].st;
				for (const auto& p : uv)
				{
					PutFloat(md3, st[0] * p[0] + st[1] * p[1] + st[2]);
					PutFloat(md3, st[3] * p[0] + st[4] * p[1] + st[5]);
				}
			}
			SetInt(md3, at_xyz, static_cast<int>(md3.size() - start));
			for (const int f : faces)
			{
				float n[3], r[3], up[3], corner[3], w, h;
				FaceFrame(c.pub, f, n, r, up, corner, &w, &h);
				const float uv[4][2] = { { 0.0f, 0.0f },{ w, 0.0f },{ w, h },{ 0.0f, h } };
				const short normal = PackNormal(n);
				for (const auto& p : uv)
				{
					for (int k = 0; k < 3; k++)
					{
						const float x = corner[k] + r[k] * p[0] + up[k] * p[1];
						const short xyz = static_cast<short>(lrintf(x * 64.0f));
						Put(md3, &xyz, 2);
					}
					Put(md3, &normal, 2);
				}
			}
			SetInt(md3, at_end, static_cast<int>(md3.size() - start));
		}
		SetInt(md3, ofs_end, static_cast<int>(md3.size()));
		if (static_cast<int>(md3.size()) > most)
		{
			return 0;
		}
		memcpy(out, md3.data(), md3.size());
		return static_cast<int>(md3.size());
	}
} // extern "C"