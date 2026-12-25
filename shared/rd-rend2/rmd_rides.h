// Things that travel through a map on their own: rendmd/<map>/rides.cfg
// The picture (RendSJE) and the sound (the engine) read the same file and the same clock, so they agree without talking.
//
//   ride  <name> <model.md3> <size> <seen from> <seconds of a round> <seconds ahead at the start>
//     glow  <model.md3>                       drawn as light, as bright as "power"
//     dust  <none|speeder|tracks|jets> <width>
//     noise <file.mp3> <gain> <r0> <r1> <p0> <p1>   full inside r0, gone at r1, as loud as power is on the way from p0 to p1
//     k     t x y z yaw pitch roll frame power      a point of the way; the last one is where the round begins again
#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>
#include <cstring>

struct ride_key_t { float t, v[8]; };	// x y z yaw pitch roll frame power
struct ride_noise_t { std::string file; float gain, r0, r1, p0, p1; };
struct ride_t
{
	std::string name, model, glow, dust; float size = 1.0f, seen = 9000.0f, round = 1.0f, ahead = 0.0f, width = 60.0f;
	std::vector<ride_noise_t> noise; std::vector<ride_key_t> key;
};

inline std::vector<ride_t> Rides_Read(const char* text)
{
	std::vector<ride_t> r; const char* p = text;
	while (*p)
	{
		std::vector<std::string> w;
		while (*p && *p != '\n')
		{
			while (*p == ' ' || *p == '\t' || *p == '\r') p++;
			if (*p == '/' && p[1] == '/') { while (*p && *p != '\n') p++; break; }
			const char* a = p; while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') p++;
			if (p > a) w.emplace_back(a, p);
		}
		if (*p) p++;
		auto num = [&](const size_t i) { return i < w.size() ? static_cast<float>(atof(w[i].c_str())) : 0.0f; };
		if (w.empty()) continue;
		if (w[0] == "ride" && w.size() > 6) { r.emplace_back(); ride_t& q = r.back(); q.name = w[1]; q.model = w[2]; q.size = num(3); q.seen = num(4); q.round = num(5) > 0.1f ? num(5) : 0.1f; q.ahead = num(6); }
		else if (r.empty()) continue;
		else if (w[0] == "glow" && w.size() > 1) r.back().glow = w[1];
		else if (w[0] == "dust" && w.size() > 1) { r.back().dust = w[1]; r.back().width = num(2); }
		else if (w[0] == "noise" && w.size() > 6) r.back().noise.push_back({ w[1], num(2), num(3), num(4), num(5), num(6) });
		else if (w[0] == "k" && w.size() > 9) { ride_key_t k; k.t = num(1); for (int i = 0; i < 8; i++) k.v[i] = num(i + 2); r.back().key.push_back(k); }
	}
	for (size_t i = 0; i < r.size();)
	{
		ride_t& q = r[i];
		if (q.key.size() < 2) { r.erase(r.begin() + i); continue; }
		for (size_t j = 1; j < q.key.size(); j++) for (int c = 3; c < 6; c++)	// angles go the short way round
		{
			float& a = q.key[j].v[c]; const float b = q.key[j - 1].v[c];
			while (a - b > 180.0f) a -= 360.0f;
			while (a - b < -180.0f) a += 360.0f;
		}
		i++;
	}
	return r;
}

// where it is: x y z yaw pitch roll frame power. seconds: the clock of the map
inline void Ride_At(const ride_t& r, const double seconds, float* out)
{
	const std::vector<ride_key_t>& k = r.key; double u = seconds + r.ahead; u -= r.round * std::floor(u / r.round); const float t = static_cast<float>(u);
	size_t lo = 0, hi = k.size() - 1;
	if (t <= k[0].t) { memcpy(out, k[0].v, sizeof(k[0].v)); return; }
	if (t >= k[hi].t) { memcpy(out, k[hi].v, sizeof(k[hi].v)); return; }
	while (hi - lo > 1) { const size_t m = (lo + hi) / 2; (k[m].t <= t ? lo : hi) = m; }
	const float h = k[hi].t - k[lo].t, s = h > 1e-5f ? (t - k[lo].t) / h : 0.0f, s2 = s * s, s3 = s2 * s;
	for (int c = 0; c < 8; c++)
	{
		const float a = k[lo].v[c], b = k[hi].v[c], d = (b - a) / (h > 1e-5f ? h : 1.0f);
		// slopes that never run past a point: standing things stand
		auto slope = [&](const size_t i) { if (i == 0 || i + 1 >= k.size()) return d; const float x = (k[i].v[c] - k[i - 1].v[c]) / std::fmax(1e-5f, k[i].t - k[i - 1].t), y = (k[i + 1].v[c] - k[i].v[c]) / std::fmax(1e-5f, k[i + 1].t - k[i].t); return x * y <= 0.0f ? 0.0f : 2.0f * x * y / (x + y); };
		out[c] = c > 5 ? a + (b - a) * s : (2 * s3 - 3 * s2 + 1) * a + (s3 - 2 * s2 + s) * h * slope(lo) + (3 * s2 - 2 * s3) * b + (s3 - s2) * h * slope(hi);
	}
}
