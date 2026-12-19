// The map's models made closed: md_closedmodel.h.
#include "md_closedmodel.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <vector>

namespace
{
	// an md3 file
	constexpr int MD3_VERSION = 15;
	constexpr int HEADER_SIZE = 108; // ident, version, name[64], flags, frames, tags, surfaces, skins, 4 offsets
	constexpr int SURFACE_HEADER_SIZE = 108; // ident, name[64], flags, frames, shaders, verts, triangles, 5 offsets
	constexpr int SHADER_SIZE = 68;
	constexpr int SURFACES_MOST = 32; // in all, the new ones too (what every renderer takes)
	constexpr int CAP_VERTS_MOST = 1000; // in one new surface
	constexpr int LOOP_MOST = 1000; // points round one hole at most

	// which holes are closed, and how
	constexpr float FACING_DOWN = 0.9f; // its surface would face down: its normal's z under minus this
	constexpr float LEVEL_SLACK = 1.0f; // units: its edge's points apart in height at most (or 3 % of its width)
	constexpr float CAP_LEAST = 1.0f; // square units: smaller ones are left
	constexpr float TOP_UP = 0.95f; // a triangle of the model's top: its normal's z over this
	constexpr float TOP_LEAST = 0.2f; // a piece of the top whose box is smaller than this of a hole's does not cover it
	constexpr float TOP_FIT = 0.02f; // texture units: the top's texture lies on it as a plane (its mapping the cap takes)
	// when no point of it is off that plane's by more

	std::vector<unsigned char> s_out;

	bool StartsNoCase(const char* s, const char* start)
	{
		for (; *start; s++, start++)
		{
			if (!*s || tolower(static_cast<unsigned char>(*s)) != tolower(static_cast<unsigned char>(*start)))
			{
				return false;
			}
		}
		return true;
	}

	int GetInt(const unsigned char* p)
	{
		int v;
		memcpy(&v, p, 4);
		return v;
	}
	short GetShort(const unsigned char* p)
	{
		short v;
		memcpy(&v, p, 2);
		return v;
	}
	float GetFloat(const unsigned char* p)
	{
		float v;
		memcpy(&v, p, 4);
		return v;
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
		const float polar = acosf(n[2] > 1.0f ? 1.0f : n[2] < -1.0f ? -1.0f : n[2]);
		float azimuth = atan2f(n[1], n[0]);
		if (azimuth < 0.0f)
		{
			azimuth += two_pi;
		}
		const int lat = static_cast<int>(azimuth * 256.0f / two_pi + 0.5f) & 255;
		const int lng = static_cast<int>(polar * 256.0f / two_pi + 0.5f) & 255;
		return static_cast<short>(lat << 8 | lng);
	}
	void UnpackNormal(const short packed, float* n)
	{
		const float step = 6.28318530717959f / 256.0f;
		const float azimuth = static_cast<float>(packed >> 8 & 255) * step;
		const float polar = static_cast<float>(packed & 255) * step;
		n[0] = cosf(azimuth) * sinf(polar);
		n[1] = sinf(azimuth) * sinf(polar);
		n[2] = cosf(polar);
	}

	struct Surface
	{
		int at; // where it starts in the file
		int frames, verts, tris;
		int ofsTris, ofsShaders, ofsSt, ofsXyz, ofsEnd;
		char shader[64];
	};

	struct Corner // a place in the model (the points of all surfaces there are one)
	{
		float p[3];
		int surface, vert; // the first point there
	};

	struct Triangle
	{
		int surface;
		int vert[3]; // its surface's
		int corner[3];
	};

	struct Edge // one side of a triangle, the way the triangle goes round
	{
		int from, to; // corners
		int tri;
	};

	// a piece of the model's top and its texture there, a plane: s = a x + b y + c, t = d x + e y + f
	struct TopPiece
	{
		int surface; // (whose texture)
		float lo[2], hi[2]; // where it is (x, y)
		float area;
		float s[3], t[3];
	};

	const unsigned char* XyzOf(const unsigned char* in, const Surface& s, const int frame, const int vert)
	{
		return in + s.at + s.ofsXyz + (static_cast<size_t>(frame) * s.verts + vert) * 8;
	}

	// the least squares plane through (x, y) -> v
	bool FitPlane(const std::vector<float>& x, const std::vector<float>& y, const std::vector<float>& v, float* out)
	{
		double m[3][4] = {};
		for (size_t i = 0; i < x.size(); i++)
		{
			const double r[3] = { x[i], y[i], 1.0 };
			for (int a = 0; a < 3; a++)
			{
				for (int b = 0; b < 3; b++)
				{
					m[a][b] += r[a] * r[b];
				}
				m[a][3] += r[a] * v[i];
			}
		}
		for (int c = 0; c < 3; c++)
		{
			int best = c;
			for (int r = c + 1; r < 3; r++)
			{
				best = fabs(m[r][c]) > fabs(m[best][c]) ? r : best;
			}
			if (fabs(m[best][c]) < 1.0e-9)
			{
				return false;
			}
			for (int k = 0; k < 4; k++)
			{
				const double swap = m[c][k];
				m[c][k] = m[best][k];
				m[best][k] = swap;
			}
			for (int r = 0; r < 3; r++)
			{
				if (r != c)
				{
					const double f = m[r][c] / m[c][c];
					for (int k = c; k < 4; k++)
					{
						m[r][k] -= f * m[c][k];
					}
				}
			}
		}
		for (int c = 0; c < 3; c++)
		{
			out[c] = static_cast<float>(m[c][3] / m[c][c]);
		}
		return true;
	}

	// a hole's points (corners) made triangles, as they go round it seen from above (x, y); false: it cannot
	bool Triangulate(const std::vector<Corner>& corners, const std::vector<int>& loop, std::vector<int>& out)
	{
		const int n = static_cast<int>(loop.size());
		double area = 0.0;
		for (int i = 0; i < n; i++)
		{
			const float* a = corners[loop[i]].p;
			const float* b = corners[loop[(i + 1) % n]].p;
			area += static_cast<double>(a[0]) * b[1] - static_cast<double>(b[0]) * a[1];
		}
		const double turn = area > 0.0 ? 1.0 : -1.0;
		std::vector<int> left(loop);
		auto cross = [&](const int a, const int b, const int c)
			{
				const float* p = corners[a].p;
				const float* q = corners[b].p;
				const float* r = corners[c].p;
				return (static_cast<double>(q[0]) - p[0]) * (static_cast<double>(r[1]) - p[1])
					- (static_cast<double>(q[1]) - p[1]) * (static_cast<double>(r[0]) - p[0]);
			};
		while (left.size() > 3)
		{
			const int m = static_cast<int>(left.size());
			bool clipped = false;
			for (int k = 0; k < m && !clipped; k++)
			{
				const int a = left[(k + m - 1) % m], b = left[k], c = left[(k + 1) % m];
				const double corner_turn = cross(a, b, c) * turn;
				if (corner_turn < -1.0e-6)
				{
					continue; // (it turns in)
				}
				bool ear = true;
				if (corner_turn > 1.0e-6)
				{
					for (int j = 0; j < m && ear; j++)
					{
						const int q = left[j];
						if (q == a || q == b || q == c)
						{
							continue;
						}
						const float* pq = corners[q].p;
						const float* pa = corners[a].p;
						const float* pb = corners[b].p;
						const float* pc = corners[c].p;
						if (pq[0] == pa[0] && pq[1] == pa[1] || pq[0] == pb[0] && pq[1] == pb[1] || pq[0] == pc[0] && pq[1] == pc[1])
						{
							continue;
						}
						ear = !(cross(a, b, q) * turn >= 0.0 && cross(b, c, q) * turn >= 0.0 && cross(c, a, q) * turn >= 0.0);
					}
				}
				if (!ear)
				{
					continue;
				}
				out.push_back(a);
				out.push_back(b);
				out.push_back(c);
				left.erase(left.begin() + k);
				clipped = true;
			}
			if (!clipped)
			{
				return false;
			}
		}
		out.push_back(left[0]);
		out.push_back(left[1]);
		out.push_back(left[2]);
		return true;
	}

	struct Cap
	{
		int surface; // whose texture
		std::vector<int> points; // corners, as its triangles' corners go round
		std::vector<int> tris; // into 'points'
		float normal[3];
		bool mapped; // its texture that of a piece of the top (else one spot: 'st')
		float along[2][2]; // a point's x, y on that piece: x * along[0][0] + along[0][1], ...
		float s[3], t[3]; // its texture there
		float st[2];
	};
}

extern "C" {
	int MDM_ClosedName(const char* model, char* out, const int size)
	{
		const size_t dir = strlen(MDM_CLOSED_DIR);
		if (!model || !out || size <= 0)
		{
			return 0;
		}
		const size_t len = strlen(model);
		if (len < 12 || len + dir - 7 >= static_cast<size_t>(size) || !StartsNoCase(model, "models/")
			|| StartsNoCase(model, MDM_CLOSED_DIR) || !StartsNoCase(model + len - 4, ".md3"))
		{
			return 0;
		}
		snprintf(out, size, "%s%s", MDM_CLOSED_DIR, model + 7);
		for (char* c = out; *c; c++)
		{
			*c = *c == '\\' ? '/' : *c;
		}
		return 1;
	}

	int MDM_OpenName(const char* name, char* out, const int size)
	{
		const size_t dir = strlen(MDM_CLOSED_DIR);
		if (!name || !out || size <= 0 || !StartsNoCase(name, MDM_CLOSED_DIR) || strlen(name) - dir + 7 >= static_cast<size_t>(size))
		{
			return 0;
		}
		snprintf(out, size, "models/%s", name + dir);
		return 1;
	}

	int MDM_Close(const unsigned char* in, const int len, const unsigned char** out, int* caps)
	{
		if (caps)
		{
			*caps = 0;
		}
		if (!out)
		{
			return 0;
		}
		*out = in;
		if (!in || len < HEADER_SIZE || memcmp(in, "IDP3", 4) != 0 || GetInt(in + 4) != MD3_VERSION)
		{
			return len > 0 ? len : 0;
		}
		const int frames = GetInt(in + 76);
		const int num_surfaces = GetInt(in + 84);
		const int ofs_surfaces = GetInt(in + 100);
		const int ofs_end = GetInt(in + 104);
		if (frames < 1 || num_surfaces < 1 || num_surfaces >= SURFACES_MOST || ofs_surfaces < HEADER_SIZE || ofs_end > len)
		{
			return len;
		}

		// its surfaces, one after the other up to its end
		std::vector<Surface> surfaces;
		int at = ofs_surfaces;
		for (int i = 0; i < num_surfaces; i++)
		{
			if (at < 0 || at + SURFACE_HEADER_SIZE > ofs_end || memcmp(in + at, "IDP3", 4) != 0)
			{
				return len;
			}
			Surface s = {};
			s.at = at;
			s.frames = GetInt(in + at + 72);
			const int shaders = GetInt(in + at + 76);
			s.verts = GetInt(in + at + 80);
			s.tris = GetInt(in + at + 84);
			s.ofsTris = GetInt(in + at + 88);
			s.ofsShaders = GetInt(in + at + 92);
			s.ofsSt = GetInt(in + at + 96);
			s.ofsXyz = GetInt(in + at + 100);
			s.ofsEnd = GetInt(in + at + 104);
			if (s.frames != frames || s.verts < 0 || s.tris < 0 || shaders < 1 || s.ofsEnd <= 0 || at + s.ofsEnd > ofs_end
				|| s.ofsTris + static_cast<long long>(s.tris) * 12 > s.ofsEnd || s.ofsSt + static_cast<long long>(s.verts) * 8 > s.ofsEnd
				|| s.ofsXyz + static_cast<long long>(s.verts) * 8 * frames > s.ofsEnd || s.ofsShaders + SHADER_SIZE > s.ofsEnd)
			{
				return len;
			}
			memcpy(s.shader, in + at + s.ofsShaders, 64);
			s.shader[63] = 0;
			surfaces.push_back(s);
			at += s.ofsEnd;
		}
		if (at != ofs_end)
		{
			return len; // (something after them: not a model this writes on)
		}

		// the places of the model: points of all surfaces at the same place are one corner (their places are whole numbers)
		std::vector<Corner> corners;
		std::map<uint64_t, int> corner_at;
		std::vector<std::vector<int>> corner_of(surfaces.size());
		for (size_t s = 0; s < surfaces.size(); s++)
		{
			corner_of[s].resize(surfaces[s].verts);
			for (int v = 0; v < surfaces[s].verts; v++)
			{
				const unsigned char* xyz = XyzOf(in, surfaces[s], 0, v);
				const uint64_t key = static_cast<uint64_t>(static_cast<uint16_t>(GetShort(xyz))) << 32
					| static_cast<uint64_t>(static_cast<uint16_t>(GetShort(xyz + 2))) << 16 | static_cast<uint16_t>(GetShort(xyz + 4));
				const auto found = corner_at.find(key);
				if (found != corner_at.end())
				{
					corner_of[s][v] = found->second;
					continue;
				}
				Corner c = {};
				for (int k = 0; k < 3; k++)
				{
					c.p[k] = GetShort(xyz + 2 * k) / 64.0f;
				}
				c.surface = static_cast<int>(s);
				c.vert = v;
				corner_of[s][v] = static_cast<int>(corners.size());
				corner_at[key] = static_cast<int>(corners.size());
				corners.push_back(c);
			}
		}

		// the triangles, and which way round they go seen from outside (by the normals the model has)
		std::vector<Triangle> triangles;
		int along = 0, against = 0;
		for (size_t s = 0; s < surfaces.size(); s++)
		{
			const Surface& surf = surfaces[s];
			for (int t = 0; t < surf.tris; t++)
			{
				Triangle tri = {};
				tri.surface = static_cast<int>(s);
				bool ok = true;
				for (int k = 0; k < 3; k++)
				{
					tri.vert[k] = GetInt(in + surf.at + surf.ofsTris + t * 12 + k * 4);
					ok = ok && tri.vert[k] >= 0 && tri.vert[k] < surf.verts;
					tri.corner[k] = ok ? corner_of[s][tri.vert[k]] : -1;
				}
				if (!ok || tri.corner[0] == tri.corner[1] || tri.corner[1] == tri.corner[2] || tri.corner[0] == tri.corner[2])
				{
					continue;
				}
				const float* a = corners[tri.corner[0]].p;
				const float* b = corners[tri.corner[1]].p;
				const float* c = corners[tri.corner[2]].p;
				const float u[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
				const float w[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
				const float g[3] = { u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0] };
				float n[3] = {};
				for (int k = 0; k < 3; k++)
				{
					float vn[3];
					UnpackNormal(GetShort(XyzOf(in, surf, 0, tri.vert[k]) + 6), vn);
					n[0] += vn[0];
					n[1] += vn[1];
					n[2] += vn[2];
				}
				const float dot = g[0] * n[0] + g[1] * n[1] + g[2] * n[2];
				along += dot > 0.0f ? 1 : 0;
				against += dot < 0.0f ? 1 : 0;
				triangles.push_back(tri);
			}
		}
		if (along + against < 4 || (along > against ? against : along) * 10 >(along + against) * 3)
		{
			return len; // (its normals do not say which side is out)
		}
		const float outward = along > against ? 1.0f : -1.0f; // (b - a) x (c - a) times this points out

		// the sides of the triangles that have no other triangle going the other way along them: the edges of its holes
		std::map<uint64_t, int> sides;
		std::vector<Edge> edges;
		for (size_t t = 0; t < triangles.size(); t++)
		{
			for (int k = 0; k < 3; k++)
			{
				Edge e = { triangles[t].corner[k], triangles[t].corner[(k + 1) % 3], static_cast<int>(t) };
				sides[static_cast<uint64_t>(e.from) << 32 | static_cast<uint32_t>(e.to)] = static_cast<int>(edges.size());
				edges.push_back(e);
			}
		}
		// a hole's surface goes round it the other way: from each edge's end back to its start
		std::vector<Edge> rim;
		std::vector<std::vector<int>> leaving(corners.size());
		for (const Edge& e : edges)
		{
			if (sides.find(static_cast<uint64_t>(e.to) << 32 | static_cast<uint32_t>(e.from)) == sides.end())
			{
				leaving[e.to].push_back(static_cast<int>(rim.size()));
				rim.push_back({ e.to, e.from, e.tri });
			}
		}
		if (rim.empty())
		{
			return len;
		}

		// the pieces of the model's top: triangles facing up that hang together by their points (one texture's piece each);
		// those whose texture lies on them as a plane
		std::vector<TopPiece> tops;
		{
			std::vector<int> up; // triangles
			std::vector<float> up_area;
			for (size_t t = 0; t < triangles.size(); t++)
			{
				const float* a = corners[triangles[t].corner[0]].p;
				const float* b = corners[triangles[t].corner[1]].p;
				const float* c = corners[triangles[t].corner[2]].p;
				const float gx = (b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1]);
				const float gy = (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]);
				const float gz = ((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) * outward;
				const float length = sqrtf(gx * gx + gy * gy + gz * gz);
				if (length > 0.0f && gz >= TOP_UP * length)
				{
					up.push_back(static_cast<int>(t));
					up_area.push_back(0.5f * length);
				}
			}
			// (together: two that share a point of their surface - the same place and the same place in the texture)
			std::vector<int> group(up.size());
			for (size_t i = 0; i < up.size(); i++)
			{
				group[i] = static_cast<int>(i);
			}
			std::function<int(int)> root = [&](const int i) { return group[i] == i ? i : group[i] = root(group[i]); };
			std::map<uint64_t, int> first_at;
			for (size_t i = 0; i < up.size(); i++)
			{
				const Triangle& tri = triangles[up[i]];
				for (const int v : tri.vert)
				{
					const uint64_t key = static_cast<uint64_t>(tri.surface) << 32 | static_cast<uint32_t>(v);
					const auto had = first_at.find(key);
					if (had == first_at.end())
					{
						first_at[key] = static_cast<int>(i);
					}
					else
					{
						group[root(static_cast<int>(i))] = root(had->second);
					}
				}
			}
			std::map<int, std::vector<int>> pieces;
			for (size_t i = 0; i < up.size(); i++)
			{
				pieces[root(static_cast<int>(i))].push_back(static_cast<int>(i));
			}
			for (const auto& piece : pieces)
			{
				TopPiece top = {};
				top.surface = triangles[up[piece.second[0]]].surface;
				top.lo[0] = top.lo[1] = 1.0e9f;
				top.hi[0] = top.hi[1] = -1.0e9f;
				std::vector<float> xs, ys, ss, ts;
				std::map<int, char> taken;
				for (const int i : piece.second)
				{
					const Triangle& tri = triangles[up[i]];
					top.area += up_area[i];
					for (const int v : tri.vert)
					{
						if (taken[v])
						{
							continue;
						}
						taken[v] = 1;
						const float* p = corners[corner_of[tri.surface][v]].p;
						xs.push_back(p[0]);
						ys.push_back(p[1]);
						const unsigned char* st = in + surfaces[tri.surface].at + surfaces[tri.surface].ofsSt + v * 8;
						ss.push_back(GetFloat(st));
						ts.push_back(GetFloat(st + 4));
						for (int k = 0; k < 2; k++)
						{
							top.lo[k] = p[k] < top.lo[k] ? p[k] : top.lo[k];
							top.hi[k] = p[k] > top.hi[k] ? p[k] : top.hi[k];
						}
					}
				}
				if (xs.size() < 3 || top.hi[0] - top.lo[0] < 1.0f || top.hi[1] - top.lo[1] < 1.0f || !FitPlane(xs, ys, ss, top.s)
					|| !FitPlane(xs, ys, ts, top.t))
				{
					continue;
				}
				bool fits = true;
				for (size_t i = 0; i < xs.size() && fits; i++)
				{
					fits = fabsf(top.s[0] * xs[i] + top.s[1] * ys[i] + top.s[2] - ss[i]) <= TOP_FIT
						&& fabsf(top.t[0] * xs[i] + top.t[1] * ys[i] + top.t[2] - ts[i]) <= TOP_FIT;
				}
				if (fits)
				{
					tops.push_back(top);
				}
			}
		}

		// the holes: round their edges, those level and looking down made surfaces
		std::vector<Cap> found;
		std::vector<char> used(rim.size(), 0);
		for (size_t first = 0; first < rim.size(); first++)
		{
			if (used[first])
			{
				continue;
			}
			used[first] = 1;
			std::vector<int> loop(1, rim[first].from);
			std::vector<int> loop_edges(1, static_cast<int>(first));
			int now = rim[first].to;
			bool closed = true;
			while (now != rim[first].from)
			{
				int next = -1;
				for (const int e : leaving[now])
				{
					if (!used[e])
					{
						next = e;
						break;
					}
				}
				if (next < 0 || static_cast<int>(loop.size()) >= LOOP_MOST)
				{
					closed = false;
					break;
				}
				used[next] = 1;
				loop.push_back(now);
				loop_edges.push_back(next);
				now = rim[next].to;
			}
			if (!closed || loop.size() < 3)
			{
				continue;
			}
			std::vector<int> seen(loop);
			std::sort(seen.begin(), seen.end());
			if (std::adjacent_find(seen.begin(), seen.end()) != seen.end())
			{
				continue; // (it goes through a point twice)
			}
			// which way it faces (from the way round it goes), how level it is, how big
			float n[3] = {}, lo[3] = { 1.0e9f, 1.0e9f, 1.0e9f }, hi[3] = { -1.0e9f, -1.0e9f, -1.0e9f };
			for (size_t i = 0; i < loop.size(); i++)
			{
				const float* a = corners[loop[i]].p;
				const float* b = corners[loop[(i + 1) % loop.size()]].p;
				n[0] += (a[1] - b[1]) * (a[2] + b[2]);
				n[1] += (a[2] - b[2]) * (a[0] + b[0]);
				n[2] += (a[0] - b[0]) * (a[1] + b[1]);
				for (int k = 0; k < 3; k++)
				{
					lo[k] = a[k] < lo[k] ? a[k] : lo[k];
					hi[k] = a[k] > hi[k] ? a[k] : hi[k];
				}
			}
			// (Newell's sum is twice the area along (b - a) x (c - a) of a loop going round as a, b, c)
			for (float& k : n)
			{
				k *= outward;
			}
			const float twice_area = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
			const float width = sqrtf((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[1] - lo[1]) * (hi[1] - lo[1]));
			if (twice_area < 2.0f * CAP_LEAST || n[2] > -FACING_DOWN * twice_area
				|| hi[2] - lo[2] > (LEVEL_SLACK > 0.03f * width ? LEVEL_SLACK : 0.03f * width))
			{
				continue;
			}
			Cap cap = {};
			if (!Triangulate(corners, loop, cap.tris))
			{
				continue;
			}
			for (int& k : cap.tris)
			{
				k = static_cast<int>(std::find(loop.begin(), loop.end(), k) - loop.begin());
			}
			cap.points = loop;
			for (int k = 0; k < 3; k++)
			{
				cap.normal[k] = n[k] / twice_area;
			}
			// its texture: the biggest piece of the top that is no smaller than a fifth of it, stretched over it (a crate's lid
			// on its bottom); else that of the surface most of its edge is of, at one spot of the triangle by its edge
			int best = -1;
			const float cap_box = (hi[0] - lo[0]) * (hi[1] - lo[1]);
			for (size_t t = 0; t < tops.size(); t++)
			{
				const float top_box = (tops[t].hi[0] - tops[t].lo[0]) * (tops[t].hi[1] - tops[t].lo[1]);
				if (top_box >= TOP_LEAST * cap_box && (best < 0 || tops[t].area > tops[best].area))
				{
					best = static_cast<int>(t);
				}
			}
			if (best >= 0 && hi[0] - lo[0] >= 1.0f && hi[1] - lo[1] >= 1.0f)
			{
				const TopPiece& top = tops[best];
				cap.surface = top.surface;
				cap.mapped = true;
				for (int k = 0; k < 2; k++)
				{
					const float scale = (top.hi[k] - top.lo[k]) / (hi[k] - lo[k]);
					// (where a point of it lies on the piece: lo -> top.lo, hi -> top.hi)
					cap.along[k][0] = scale;
					cap.along[k][1] = top.lo[k] - lo[k] * scale;
				}
				memcpy(cap.s, top.s, sizeof cap.s);
				memcpy(cap.t, top.t, sizeof cap.t);
			}
			else
			{
				std::vector<int> count(surfaces.size(), 0);
				for (const int e : loop_edges)
				{
					count[triangles[rim[e].tri].surface]++;
				}
				cap.surface = static_cast<int>(std::max_element(count.begin(), count.end()) - count.begin());
				for (const int e : loop_edges)
				{
					const Triangle& tri = triangles[rim[e].tri];
					if (tri.surface != cap.surface)
					{
						continue;
					}
					for (const int v : tri.vert)
					{
						const unsigned char* st = in + surfaces[tri.surface].at + surfaces[tri.surface].ofsSt + v * 8;
						cap.st[0] += GetFloat(st) / 3.0f;
						cap.st[1] += GetFloat(st + 4) / 3.0f;
					}
					break;
				}
			}
			found.push_back(cap);
		}
		if (found.empty())
		{
			return len;
		}

		// the model with them: its surfaces, then one more for the caps of each texture (more if one has too many points)
		s_out.assign(in, in + ofs_end);
		int surfaces_now = num_surfaces;
		int closed_count = 0;
		std::vector<char> done(found.size(), 0);
		for (size_t c = 0; c < found.size() && surfaces_now < SURFACES_MOST; c++)
		{
			if (done[c])
			{
				continue;
			}
			const int texture = found[c].surface;
			std::vector<size_t> these;
			int verts = 0, tris = 0;
			for (size_t d = c; d < found.size(); d++)
			{
				const int adds = static_cast<int>(found[d].points.size());
				if (done[d] || found[d].surface != texture || verts + adds > CAP_VERTS_MOST)
				{
					continue;
				}
				done[d] = 1;
				these.push_back(d);
				verts += adds;
				tris += static_cast<int>(found[d].tris.size()) / 3;
			}
			const size_t start = s_out.size();
			Put(s_out, "IDP3", 4);
			PutName(s_out, "md_cap", 64);
			PutInt(s_out, 0); // flags
			PutInt(s_out, frames);
			PutInt(s_out, 1); // shaders
			PutInt(s_out, verts);
			PutInt(s_out, tris);
			const size_t at_tris = s_out.size();
			PutInt(s_out, 0);
			const size_t at_shaders = s_out.size();
			PutInt(s_out, 0);
			const size_t at_st = s_out.size();
			PutInt(s_out, 0);
			const size_t at_xyz = s_out.size();
			PutInt(s_out, 0);
			const size_t at_end = s_out.size();
			PutInt(s_out, 0);
			SetInt(s_out, at_shaders, static_cast<int>(s_out.size() - start));
			PutName(s_out, surfaces[texture].shader, 64);
			PutInt(s_out, 0);
			SetInt(s_out, at_tris, static_cast<int>(s_out.size() - start));
			int base = 0;
			for (const size_t d : these)
			{
				for (const int k : found[d].tris)
				{
					PutInt(s_out, base + k);
				}
				base += static_cast<int>(found[d].points.size());
			}
			SetInt(s_out, at_st, static_cast<int>(s_out.size() - start));
			for (const size_t d : these)
			{
				const Cap& cap = found[d];
				for (const int corner : cap.points)
				{
					const float* p = corners[corner].p;
					const float x = p[0] * cap.along[0][0] + cap.along[0][1], y = p[1] * cap.along[1][0] + cap.along[1][1];
					PutFloat(s_out, cap.mapped ? cap.s[0] * x + cap.s[1] * y + cap.s[2] : cap.st[0]);
					PutFloat(s_out, cap.mapped ? cap.t[0] * x + cap.t[1] * y + cap.t[2] : cap.st[1]);
				}
			}
			SetInt(s_out, at_xyz, static_cast<int>(s_out.size() - start));
			for (int f = 0; f < frames; f++)
			{
				for (const size_t d : these)
				{
					const short normal = PackNormal(found[d].normal);
					for (const int corner : found[d].points)
					{
						// (each frame its point where the surface it is of has it then)
						const unsigned char* xyz = XyzOf(in, surfaces[corners[corner].surface], f, corners[corner].vert);
						Put(s_out, xyz, 6);
						Put(s_out, &normal, 2);
					}
				}
			}
			SetInt(s_out, at_end, static_cast<int>(s_out.size() - start));
			surfaces_now++;
			closed_count += static_cast<int>(these.size());
		}
		SetInt(s_out, 84, surfaces_now);
		SetInt(s_out, 104, static_cast<int>(s_out.size()));
		if (caps)
		{
			*caps = closed_count;
		}
		*out = s_out.data();
		return static_cast<int>(s_out.size());
	}
} // extern "C"