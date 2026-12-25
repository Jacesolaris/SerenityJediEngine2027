// The physical cape (r_meshClothFree 6), part of tr_meshcloth.cpp (included inside its namespace, 2026-12-22).
//
// Free capes and cloaks (a config line with 'free 1' or 'free 2') as a sheet of real cloth in real air, instead of the rules that
// steered them (spring, bell, ring, tail side, whirl, fling, turn calm, lift limit, billow, sink and landing speed):
//  - a fixed cut: every edge keeps the length it has in the model's bind pose. Before, the lengths were the animated
//    mesh's of the moment, and the skinning stretches and squeezes a cape by up to 2 x in a turn or a crouch.
//  - small steps instead of iterations (Macklin et al. 2019, "Small Steps in Physics Simulation"): MC steps of 16 ms in
//    'sub' substeps with one XPBD pass each: next to no stretch and little numerical damping.
//  - the air as forces per area from its density, the cloth's weight and the flow at each point: drag across the sheet by
//    the square of the speed, lift, skin friction, and the ADDED MASS of the air a sheet has to move with it (a cape is so
//    light for its size that this is as much as the cloth itself: it makes the swing slow and soft).
//  - the flow round the wearer: stagnation in front of him, faster past his sides, a wake behind him in which the air
//    travels with him, with the vortices he sheds. In his frame, so a run in still air and a storm on a standing man are
//    the same thing (they are).
//  - damping inside the cloth only (bending friction): it does not know where its wearer goes.
//  - contacts of its triangles with the body as planes found ahead of the step and followed through the substeps
//    (Lewin 2018, "Cloth Self Collision with Predictive Contacts"), with Coulomb friction against the moving limb. What a
//    contact sets right beyond the way that led into it gives the cloth no speed.
//  - a lined cape is one sheet: its inner layer follows the outer one.
//  - the only limit that is no physics: 'rise' and 'over' keep the sheet from ending up on the wearer's head.

struct mcCapeK_t {
	float	sub = 12.0f;		// substeps per 16 ms
	float	unit = 36.0f;		// game units per metre at figure size (a 1.8 m man is 64 units tall)
	float	sigma = 1.0f;		// kg/m^2 at 'weight 1' (heavy lined wool; a cape of 1.5 weighs 4 - 5 kg in all)
	float	rho = 1.225f;		// air, kg/m^3
	float	cd = 1.2f;			// drag of a sheet square to the air; cd and cl fitted to hanging sheets measured in a wind tunnel
								// (AIAA J. 2019, "Flow-Induced Flutter of a Suspended Elastic Membrane": within 2 degrees, 2026-12-22)
	float	cl = 0.5f;			// ... and the linear part at small angles (a sheet of about the same width and length)
	float	visc = 4.0f;		// 1/s: slow motion through the air dies out like this (measured on hanging cloth: 1.2 - 2.5); fast motion has the drag by the square
	float	viscOwn = 1.0f;		// 1: that damping is against the wearer, not against the air
	float	cf = 0.05f;			// skin friction, both sides, with the small ripples the mesh cannot show
	float	added = 0.3f;		// share of the ideal added mass rho pi b / 4 (the sheet is no flat plate, the body near it)
	float	width = 0.9f;		// b: the sheet's width, m
	float	pocket = 0.3f;		// pressure of the air caught between cape and wearer, in dynamic pressures
	float	axial = 0.75f;		// air along him (a fall) is slowed by this share next to his body
	float	wakeLen = 2.7f;		// the wake: half the stream's speed is back this many body widths behind him (measured behind cylinders: two thirds after four)
	float	wakeLag = 0.25f;	// s: the wake follows his speed with this lag
	float	wakeDef = 0.95f;	// ... and next to his back it travels with him by this share
	float	shed = 0.4f;		// the shed vortices' sideways speed, share of the stream
	float	eddy = 0.12f;		// other turbulence, share of the stream
	float	veer = 1.0f;		// gusts turn the wind by up to 'gust' times this (tangent)
	float	bodyR = 8.5f;		// the wearer as an upright cylinder for the flow: radius, units
	float	bend = 35.0f;		// 1/s: bending stiffness as the speed (rad/s) a fold of the mesh's size springs back with, at 'bend 0.5'
	float	bendRest = 0.5f;	// ... towards this share of the bind pose's own curvature
	float	bendTau = 0.05f;	// s: bending motion dies out inside the cloth in this time
	float	squeeze = 60.0f;	// 1/s: the same for an edge pushed together (cloth folds: next to none; pulled it is rigid)
	float	fric = 0.12f;		// friction against the body (a smooth lining on clothes and plates; with more it stays caught on a shoulder)
	float	fricFloor = 0.5f;
	float	gap = 0.0f;			// further gap to the body, units
	float	self = 1.0f;		// self-collision on
	float	layer = 1.0f;		// order against the other cloth on
	float	lining = 1.0f;		// units: a lining lies this close to the outer layer
	float	wornIn = 0.7f;		// cloth worn round the body ('free 3') may lie in a shape where the pose has it there, but keeps this share of the radius
	float	off = 1.0f;			// a thing in the hand that sticks through the sheet: the sheet slips off its free end (1: worn cloth, 2: capes too - some hung on the hilt for a second, 0: no)
	float	wornMost = 8.0f;	// a triangle of worn cloth keeps this many of its shapes of the body: the nearest ones (they overlap: up to 11 touch it)
	float	wornTool = 0.5f;	// ... the same for a holstered gun: its middle stays outside, its thickness does not squeeze the cloth against the leg
	float	oneSide = 1.0f;		// where the pose has it across the sheet: one side for all of it (0: as the cloth happens to lie)
	float	wornBack = 1.0f;	// ... it presses cloth that got behind it back by up to this in a substep, units
	float	wornBend = 60.0f;	// ... and it is stiffer than a cape (leather, lined)
	float	wornTau = 0.01f;	// ... its folds die out sooner (a short hem swung on by itself with the cape's 0.05)
	float	robeBend = 25.0f;	// a robe ('free 3' with 'start'): softer than a kama, it falls in folds
	float	robeAir = 0.25f;	// ... s: the air about it goes along with a start or stop of the game and comes to rest in this time
	float	robeSigma = 4.0f;	// ... kg/m^2: the one sheet of the mesh stands for the robe, what is worn under it and the hems
	float	robeLow = 0.6f;	// ... thrown up by a knee it is slowed from this far under level on (share of the way out)
	float	robePull = 5.0f;	// ... and pulled down by so many times its weight more: no lift limit, a leg under it wins
	float	robeCalm = 0.04f;	// ... s: its way up dies out in this time there
	float	wornLay = 0.3f;		// ... and it is only pushed off the cloth below by this share at a time (the two moved each other)
	float	vmax = 2500.0f;
	float	grav = 1.0f;
	float	tri = 1.0f;			// triangle contacts on
	float	lra = 1.005f;
	float	rise = 0.3f;		// the one limit that is no physics: the sheet flies no higher over its attached edge than this times its way out from it
	float	riseW = 60.0f;		// ... held there softly (1/s). A landing pose jerks the shoulders down: the cape would be left lying on the head
	float	over = 1.0f;		// ... nor forward over the head: in front of its edge it stays under a plane that falls off at 45 degrees
	float	seed = 0.0f;		// (test bench: another sequence of eddies)
};
#ifdef MC_BENCH
static mcCapeK_t CK;
#else
static const mcCapeK_t CK;
#endif

// what does not change with the motion; built once per group on the main thread (MC_Prepare)
struct mcCapeLink_t { int a, b; float wa, wb, bind; bool pin; };
struct mcCapeSt_t { int v[4]; float w[4], f[4], rest, k, den; };
struct mcCapeLine_t { int p, v[3]; float bc[3], h; bool lid; };	// a point of the lining: over a triangle of the outer layer, h off it (lid: of the lining itself)
struct mcCapeMesh_t {
	std::vector<unsigned char>	mask;		// per particle: a point of a free cape's sheet
	std::vector<int>			pts;		// its free points, from the attached edge down
	std::vector<mcCapeLink_t>	links;		// ... edges, from the attached edge down
	std::vector<int>			tris;		// triangles with a free point
	std::vector<mcCapeSt_t>		bends;
	std::vector<mcLayerPair_t>	layers;		// layer pairs with a free cape's point in them
	std::vector<mcCapeLine_t>	lining;		// a lined cape is one piece: its inner layer goes with the outer one
	std::vector<int>			anchor;		// per particle: the attached point its shortest way along the sheet's own edges leads to (-1 none)
	std::vector<int>			way;		// two per point, in the order of the way: the point, the edge that leads to it (its other end lies nearer)
	std::vector<unsigned char>	live;		// per particle: a simulated point (one of pts)
	std::vector<float>			deep;		// per triangle: how far the lining lies inside it
	bool						otherFree = false;	// the group has other loose cloth too (a skirt, a robe)
	bool						worn = false;		// worn on the body, not hung from the shoulders (a kama, a poncho: 'free 3')
	std::vector<unsigned char>	round;		// ... per triangle: a part that goes round the body
	float						width = 0.0f;		// the sheet's width in bind units
	float						start = 0.0f;		// 'start A' of its lines (the lowest)
	// 2026-12-23 a character with a cape from the shoulders and a robe ('free 3') has two of these: each has its own rules
	std::shared_ptr<mcCapeMesh_t>	robe;			// the robe under this cape
	std::vector<unsigned char>	maskAll;			// ... per particle: a point of either
	std::vector<int>			ptsAll;				// ... the free points of both
};

// which: 0 every line with 'free', 1 those hung from the shoulders, 2 those worn on the body
static std::shared_ptr<mcCapeMesh_t> CapeMeshMake(const mcGroup_t* g, const int which) {
	auto wanted = [which](const mcDef_t* d) { return d && d->sheetC && (which == 0 || d->wornC == (which == 2)); };
	bool any = false;
	for (const mcDef_t* d : g->defs) if (wanted(d)) any = true;
	const int np = g->numParticles;
	if (!any || (int)g->partSurf.size() != np || (int)g->bindPos.size() < np * 3 || (int)g->rootS.size() != np) return nullptr;
	auto m = std::make_shared<mcCapeMesh_t>();
	const bool worn = (int)g->wrap.size() == np && (int)g->under.size() == np;
	m->mask.assign((size_t)np, 0);
	for (int p = 0; p < np; p++) {
		const int si = g->partSurf[p];
		if (si < 0 || si >= (int)g->defs.size() || !wanted(g->defs[si])) continue;
		if (g->defs[si]->start > 0.0f && (m->start <= 0.0f || g->defs[si]->start < m->start)) m->start = g->defs[si]->start;
		if (g->defs[si]->wornC) m->worn = true;
		else if (worn && (g->wrap[p] || g->under[p])) continue;
		m->mask[p] = 1;
	}
	// (a two-sided sheet has a back to every triangle: once is enough, and only so its normals do not cancel out)
	const std::vector<int>& T = g->nrmTris.empty() ? g->tris : g->nrmTris;
	// the bind pose's normals: which way a fold of the cut goes, and which layer of a lined cape is the inner one
	std::vector<float> nb((size_t)np * 3, 0.0f);
	std::vector<int> all;	// the cape's triangles
	for (size_t t = 0; t + 2 < T.size(); t += 3) {
		const int a = T[t], b = T[t + 1], c = T[t + 2];
		if (a == b || b == c || a == c || !m->mask[a] || !m->mask[b] || !m->mask[c]) continue;
		all.push_back(a); all.push_back(b); all.push_back(c);
		vec3_t e1, e2, n;
		mcSub(&g->bindPos[(size_t)b * 3], &g->bindPos[(size_t)a * 3], e1); mcSub(&g->bindPos[(size_t)c * 3], &g->bindPos[(size_t)a * 3], e2);
		mcCross(e1, e2, n);
		for (int k = 0; k < 3; k++) mcAdd(&nb[(size_t)T[t + k] * 3], n, &nb[(size_t)T[t + k] * 3]);
	}
	for (int p = 0; p < np; p++) mcNorm(&nb[(size_t)p * 3]);
	std::vector<unsigned char> inner((size_t)np, 0);
	{
		// a point is of the lining when a triangle of the other layer lies close to it, facing the other way, and further from
		// the wearer (the model stands on its origin in the bind pose). Which way round the triangles of a layer are wound is the
		// modeller's: the pairs vote on it
		const float MC_LINING = 6.0f;
		std::vector<float> out((size_t)np, 0.0f);
		for (int p = 0; p < np; p++) {
			const float* x = &g->bindPos[(size_t)p * 3];
			const float r = sqrtf(x[0] * x[0] + x[1] * x[1]);
			if (m->mask[p] && r > 1e-3f) out[p] = (nb[(size_t)p * 3] * x[0] + nb[(size_t)p * 3 + 1] * x[1]) / r;
		}
		std::vector<unsigned char> held;	// (when set: only triangles of these points)
		auto over = [&](const int p, const float side, mcCapeLine_t& l) {	// side: the sign of 'out' of the layer looked for
			const float* x = &g->bindPos[(size_t)p * 3];
			float best = MC_LINING;
			for (size_t t = 0; t + 2 < all.size(); t += 3) {
				const int v[3] = { all[t], all[t + 1], all[t + 2] };
				if (v[0] == p || v[1] == p || v[2] == p) continue;
				if (!held.empty() ? !held[v[0]] || !held[v[1]] || !held[v[2]]
					: out[v[0]] * side <= 0.25f || out[v[1]] * side <= 0.25f || out[v[2]] * side <= 0.25f) continue;
				const float* xa = &g->bindPos[(size_t)v[0] * 3], * xb = &g->bindPos[(size_t)v[1] * 3], * xc = &g->bindPos[(size_t)v[2] * 3];
				vec3_t e1, e2, n, q;
				mcSub(xb, xa, e1); mcSub(xc, xa, e2);
				mcCross(e1, e2, n);
				if (mcNorm(n) < 1e-6f || (held.empty() && mcDot(n, &nb[(size_t)p * 3]) > -0.3f)) continue;
				float bc[3];
				ClosestPtTri(x, xa, xb, xc, bc);
				for (int k = 0; k < 3; k++) q[k] = x[k] - (bc[0] * xa[k] + bc[1] * xb[k] + bc[2] * xc[k]);
				const float d = mcLen(q);
				if (d >= best) continue;
				best = d;
				l.p = p; l.h = mcDot(q, n);
				for (int k = 0; k < 3; k++) { l.v[k] = v[k]; l.bc[k] = bc[k]; }
			}
			return best < MC_LINING;
			};
		float vote = 0.0f;
		mcCapeLine_t l = {};
		for (int p = 0; p < np; p++) {
			if (!m->mask[p] || g->freedom[p] <= 0.0f || fabsf(out[p]) <= 0.25f) continue;
			const float side = out[p] > 0.0f ? -1.0f : 1.0f;
			if (!over(p, side, l)) continue;
			const float* x = &g->bindPos[(size_t)p * 3];
			float rq = 0.0f, rx = sqrtf(x[0] * x[0] + x[1] * x[1]);
			for (int k = 0; k < 2; k++) { float q = 0.0f; for (int j = 0; j < 3; j++) q += l.bc[j] * g->bindPos[(size_t)l.v[j] * 3 + k]; rq += q * q; }
			vote += (sqrtf(rq) > rx ? 1.0f : -1.0f) * side;
		}
		const float outer = vote >= 0.0f ? 1.0f : -1.0f;	// the sign of 'out' of the outer layer
		std::vector<unsigned char> rim((size_t)np, 0);	// a point of the outer layer's triangles, be it at the rim where the two meet
		for (size_t t = 0; t + 2 < all.size(); t += 3) {
			const float* xa = &g->bindPos[(size_t)all[t] * 3], * xb = &g->bindPos[(size_t)all[t + 1] * 3], * xc = &g->bindPos[(size_t)all[t + 2] * 3];
			vec3_t e1, e2, n;
			mcSub(xb, xa, e1); mcSub(xc, xa, e2);
			mcCross(e1, e2, n);
			if (mcNorm(n) < 1e-6f) continue;
			const float cx = xa[0] + xb[0] + xc[0], cy = xa[1] + xb[1] + xc[1], r = sqrtf(cx * cx + cy * cy);
			if (r > 1e-3f && (n[0] * cx + n[1] * cy) / r * outer > 0.25f) rim[all[t]] = rim[all[t + 1]] = rim[all[t + 2]] = 1;
		}
		std::vector<mcCapeLine_t> line((size_t)np);
		for (int p = 0; p < np; p++) {
			if (!m->mask[p] || g->freedom[p] <= 0.0f || out[p] * outer > -0.25f || rim[p] || !over(p, outer, l)) continue;
			// (as cloth lies: close to the outer layer. At the attached edge as far off as the model has it)
			const float f = Clamp01(g->freedom[p]), hc = (std::max)(-CK.lining, (std::min)(CK.lining, l.h));
			l.h += (hc - l.h) * f;
			inner[p] = 1;
			line[p] = l;
		}
		int ni = 0, nf = 0;
		for (int p = 0; p < np; p++) if (m->mask[p] && g->freedom[p] > 0.0f) { nf++; ni += inner[p]; }
		if (ni * 5 < nf) std::fill(inner.begin(), inner.end(), 0);	// (a fold here and there is no lining)
		// a point between points of the lining that counts as none itself (at a fold, a seam) hung on nothing: it dropped to the
		// ground and stayed there, the cloth drawn out to it (Obi-Wan's robe). It goes with the outer layer too, however it
		// faces; where there is none beside it, the whole piece is cloth of its own (half of it lining tears it: Shaak Ti's)
		std::vector<std::vector<int>> next;
		if (m->worn) {	// (a cape from the shoulders stays as it is)
			next.resize((size_t)np);
			for (size_t l2 = 0; l2 < g->linkA.size(); l2++) {
				const int a = g->linkA[l2], b = g->linkB[l2];
				if (g->linkBend[l2] || !m->mask[a] || !m->mask[b]) continue;
				next[a].push_back(b); next[b].push_back(a);
			}
		}
		auto lone = [&](const int p) {	// all its neighbours are lining: no edge of the sheet leads to it
			for (int o : next[p]) if (!inner[o]) return false;
			return !next[p].empty();
		};
		auto hold = [&]() {	// the points that reach the attached edge over points that are no lining
			std::vector<int> todo;
			held.assign((size_t)np, 0);
			for (int p = 0; p < np; p++) if (m->mask[p] && (g->freedom[p] <= 0.0f || (g->freedom[p] < 0.99f && !inner[p] && !lone(p)))) { held[p] = 1; todo.push_back(p); }	// (one held in part holds its sheet too: the purge trooper's)
			while (!todo.empty()) {
				const int p = todo.back(); todo.pop_back();
				for (int o : next[p]) if (!held[o] && !inner[o]) { held[o] = 1; todo.push_back(o); }
			}
		};
		// (2026-12-23) the middle of a lid that closes a coat inside (its rim is lining, the middle near the body's axis has no
		// outer layer beside it) hung on nothing and stayed behind when he ran, the lid drawn out to a spike: it goes with
		// three points of its rim, those that stand widest round it
		std::vector<int> lids;
		auto onRim = [&](const int p, mcCapeLine_t& l) {
			const std::vector<int>& R = next[p];
			const float* x = &g->bindPos[(size_t)p * 3];
			float best = 0.0f;
			for (size_t a = 0; a < R.size() && a < 24; a++) for (size_t b = a + 1; b < R.size() && b < 24; b++) for (size_t c = b + 1; c < R.size() && c < 24; c++) {
				const float* xa = &g->bindPos[(size_t)R[a] * 3], * xb = &g->bindPos[(size_t)R[b] * 3], * xc = &g->bindPos[(size_t)R[c] * 3];
				vec3_t e1, e2, n, q;
				mcSub(xb, xa, e1); mcSub(xc, xa, e2);
				mcCross(e1, e2, n);
				float bc[3];
				if (mcNorm(n) < 1e-6f) continue;
				ClosestPtTri(x, xa, xb, xc, bc);
				const float in = 1e-3f + (std::min)(bc[0], (std::min)(bc[1], bc[2]));	// 1/3: right in the middle of the three
				if (in <= best) continue;
				best = in;
				for (int k = 0; k < 3; k++) q[k] = x[k] - (bc[0] * xa[k] + bc[1] * xb[k] + bc[2] * xc[k]);
				l.p = p; l.h = mcDot(q, n); l.lid = true;
				for (int k = 0; k < 3; k++) l.bc[k] = bc[k];
				l.v[0] = R[a]; l.v[1] = R[b]; l.v[2] = R[c];
			}
			return best > 0.0f;
		};
		for (int turn = 0; m->worn && turn < np; turn++) {
			hold();
			int loose = -1;
			for (int p = 0; p < np && loose < 0; p++) {
				if (!m->mask[p] || held[p] || inner[p]) continue;
				bool by = false;
				for (int o : next[p]) by = by || inner[o];
				if (by) loose = p;
			}
			if (loose < 0) break;
			if (g->freedom[loose] < 0.99f && lone(loose) && onRim(loose, l)) {
				inner[loose] = 1; line[loose] = l; lids.push_back(loose);
				l.lid = false;
				continue;
			}
			if (over(loose, outer, l)) {
				const float hc = (std::max)(-CK.lining, (std::min)(CK.lining, l.h));
				l.h += (hc - l.h) * Clamp01(g->freedom[loose]);
				inner[loose] = 1; line[loose] = l;
				continue;
			}
			std::vector<int> piece(1, loose);
			std::vector<unsigned char> seen((size_t)np, 0);
			seen[loose] = 1;
			for (size_t q = 0; q < piece.size(); q++) for (int o : next[piece[q]]) if (!seen[o] && !held[o]) { seen[o] = 1; piece.push_back(o); }
			for (int p : piece) inner[p] = 0;
		}
		if (m->worn) {	// what reaches no attached edge at all is no matter of this solver
			hold();
			for (int p = 0; p < np; p++) if (m->mask[p] && !held[p] && !inner[p]) m->mask[p] = 0;
		}
		for (int p = 0; p < np; p++) if (inner[p] && !line[p].lid) m->lining.push_back(line[p]);
		for (int p : lids) if (inner[p] && line[p].lid) m->lining.push_back(line[p]);	// (after the rim it goes with)
	}
	m->live.assign((size_t)np, 0);
	for (int p = 0; p < np; p++) {
		if (g->freedom[p] <= 0.0f) continue;
		if (m->mask[p]) { if (!inner[p]) { m->pts.push_back(p); m->live[p] = 1; } }
		else m->otherFree = true;
	}
	if (m->pts.empty()) return nullptr;
	std::sort(m->pts.begin(), m->pts.end(), [&](int a, int b) { return g->rootDist[a] < g->rootDist[b]; });
	auto isFree = [&](int p) { return m->live[p] != 0; };
	for (size_t l = 0; l < g->linkA.size(); l++) {
		if (g->linkBend[l]) continue;
		mcCapeLink_t k;
		k.a = g->linkA[l]; k.b = g->linkB[l];
		if ((!isFree(k.a) && !isFree(k.b)) || inner[k.a] || inner[k.b]) continue;
		if (g->rootDist[k.a] > g->rootDist[k.b]) std::swap(k.a, k.b);
		k.wa = isFree(k.a) ? 1.0f : 0.0f; k.wb = isFree(k.b) ? 1.0f : 0.0f;
		vec3_t d;
		mcSub(&g->bindPos[(size_t)k.a * 3], &g->bindPos[(size_t)k.b * 3], d);
		k.bind = mcLen(d);
		k.pin = g->freedom[k.a] < 0.99f || g->freedom[k.b] < 0.99f;
		m->links.push_back(k);
	}
	std::stable_sort(m->links.begin(), m->links.end(), [&](const mcCapeLink_t& x, const mcCapeLink_t& y) {
		return g->rootDist[x.a] + g->rootDist[x.b] < g->rootDist[y.a] + g->rootDist[y.b]; });
	{
		// the way from the attached edge to every point, over the edges the sheet has
		std::vector<float> dist((size_t)np, 1e30f);
		std::vector<int> by((size_t)np, -1);
		std::vector<unsigned char> done((size_t)np, 0);
		m->anchor.assign((size_t)np, -1);
		for (const mcCapeLink_t& k : m->links) {
			if (k.wa <= 0.0f) { dist[k.a] = 0.0f; m->anchor[k.a] = k.a; }
			if (k.wb <= 0.0f) { dist[k.b] = 0.0f; m->anchor[k.b] = k.b; }
		}
		std::vector<std::vector<int>> at((size_t)np);
		for (size_t l = 0; l < m->links.size(); l++) { at[m->links[l].a].push_back((int)l); at[m->links[l].b].push_back((int)l); }
		for (;;) {
			int q = -1;
			for (int p = 0; p < np; p++) if (!done[p] && dist[p] < 1e29f && (q < 0 || dist[p] < dist[q])) q = p;
			if (q < 0) break;
			done[q] = 1;
			if (by[q] >= 0) { m->way.push_back(q); m->way.push_back(by[q]); }
			for (int l : at[q]) {
				const mcCapeLink_t& k = m->links[l];
				const int o = k.a == q ? k.b : k.a;
				if (done[o] || dist[q] + k.bind >= dist[o]) continue;
				dist[o] = dist[q] + k.bind; by[o] = l; m->anchor[o] = m->anchor[q];
			}
		}
	}
	// how far in the lining hangs at every point of the outer layer: a triangle of the lining spans the ones beside its corners'
	std::vector<float> deepAt((size_t)np, 0.0f);
	for (const mcCapeLine_t& l : m->lining) for (int k = 0; k < 3 && !l.lid; k++) deepAt[l.v[k]] = (std::max)(deepAt[l.v[k]], fabsf(l.h));
	for (size_t t = 0; t + 2 < all.size(); t += 3) {
		const int a = all[t], b = all[t + 1], c = all[t + 2];
		if (!(isFree(a) || isFree(b) || isFree(c)) || inner[a] || inner[b] || inner[c]) continue;
		m->tris.push_back(a); m->tris.push_back(b); m->tris.push_back(c);
		m->round.push_back(worn && (g->wrap[a] || g->under[a] || g->wrap[b] || g->under[b] || g->wrap[c] || g->under[c]) ? 1 : 0);
		m->deep.push_back((std::max)(deepAt[a], (std::max)(deepAt[b], deepAt[c])));
	}
	for (size_t s = 0; s < g->bendDen.size(); s++) {
		mcCapeSt_t b;
		bool ok = true, one = false;
		float den = 0.0f;
		for (int j = 0; j < 4; j++) {
			b.v[j] = g->bendSt[s * 4 + j]; b.w[j] = g->bendW[s * 4 + j]; b.f[j] = isFree(b.v[j]) ? 1.0f : 0.0f;
			if (!m->mask[b.v[j]] || inner[b.v[j]]) ok = false;
			if (b.f[j] > 0.0f) { one = true; den += b.w[j] * b.w[j]; }
		}
		if (!ok || !one || den < 1e-6f) continue;
		vec3_t H = { 0, 0, 0 };
		for (int j = 0; j < 4; j++) mcMA(H, b.w[j], &g->bindPos[(size_t)b.v[j] * 3], H);
		const float h = 0.5f * (mcDot(H, &nb[(size_t)b.v[0] * 3]) + mcDot(H, &nb[(size_t)b.v[1] * 3]));
		b.rest = h; b.k = g->bendBs[s]; b.den = den;
		m->bends.push_back(b);
	}
	for (const mcLayerPair_t& lp : g->layerPairs) {
		if (lp.idle) continue;
		const bool pc = m->mask[lp.p] != 0, tc = m->mask[lp.a] && m->mask[lp.b] && m->mask[lp.c];
		if (pc == tc || inner[lp.p] || inner[lp.a] || inner[lp.b] || inner[lp.c]) continue;
		m->layers.push_back(lp);
	}
	float lo = 1e9f, hi = -1e9f;
	for (int p : m->pts) { lo = (std::min)(lo, g->bindPos[(size_t)p * 3 + 1]); hi = (std::max)(hi, g->bindPos[(size_t)p * 3 + 1]); }
	m->width = hi - lo;
	return m;
}

static void CapeMeshBuild(const mcGroup_t* g) {
	if (g->capeBuilt) return;
	g->capeBuilt = true;
	bool hung = false, worn = false;
	for (const mcDef_t* d : g->defs) if (d && d->sheetC) (d->wornC ? worn : hung) = true;
	g->cape = CapeMeshMake(g, hung && worn ? 1 : 0);
	if (!hung || !worn) return;
	std::shared_ptr<mcCapeMesh_t> robe = CapeMeshMake(g, 2);
	if (!robe || robe->pts.empty()) return;
	if (!g->cape || g->cape->pts.empty()) { g->cape = robe; return; }
	mcCapeMesh_t& m = *g->cape;
	m.robe = robe;
	// (the cape gives way to the robe, not the robe to it: pushing each other they jammed, the robe bunched up at the belt)
	robe->layers.erase(std::remove_if(robe->layers.begin(), robe->layers.end(), [&](const mcLayerPair_t& lp) {
		return m.mask[lp.p] || (m.mask[lp.a] && m.mask[lp.b] && m.mask[lp.c]); }), robe->layers.end());
	m.maskAll = m.mask;
	m.ptsAll = m.pts;
	m.ptsAll.insert(m.ptsAll.end(), robe->pts.begin(), robe->pts.end());
	m.otherFree = false;
	for (int p = 0; p < g->numParticles; p++) {
		if (robe->mask[p]) m.maskAll[p] = 1;
		if (!m.maskAll[p] && g->freedom[p] > 0.0f) m.otherFree = true;
	}
}

// what the solver keeps from step to step, once more for the robe under a cape
static void CapeStateSwap(mcInstance_t* in) {
	mcCapeState_t& s = in->robeState;
	std::swap(in->capePhase, s.phase); std::swap(in->capeClock, s.clock); std::swap(in->capeBody, s.body);
	in->capeSide.swap(s.side); in->toolOver.swap(s.toolOver); in->toolRows.swap(s.toolRows);
}

// is this group's cape simulated by the physical solver now?
static const mcCapeMesh_t* CapeOn(const mcGroup_t* g, const mcParams_t* prm) {
	return prm->freeCape >= 5.5f && g->cape && !g->cape->pts.empty() ? g->cape.get() : nullptr;
}

// The wearer as a body in the stream: where he stands in the flow, which way it comes, and his wake
struct mcCapeFlow_t {
	vec3_t	c, d;			// his axis: a point on it and its direction
	float	half, r;		// half its length, his radius
	vec3_t	body;			// his speed
	vec3_t	wind;			// the wind
	vec3_t	U, uh;			// the stream against him across his axis; its direction
	float	u;				// its speed
	vec3_t	Uw, uhw;		// ... the same for the air of his wake: against his speed a moment ago
	float	uw, axw;		// ... its speed, and its part along his axis
	float	phase, k;		// the shed vortices
};

static void CapeFlowAt(const mcCapeFlow_t& f, const float* x, float* air) {
	// the air's velocity at x, in the world
	vec3_t rel, perp;
	mcSub(x, f.c, rel);
	const float s = mcDot(rel, f.d);
	mcMA(rel, -s, f.d, perp);
	mcCopy(f.wind, air);
	const float out = fabsf(s) - f.half;	// past the ends (over the head, under the feet) the stream goes on
	const float e = out <= 0.0f ? 1.0f : Clamp01(1.0f - out / (1.5f * f.r));
	if (e <= 0.0f) return;
	const float r2 = mcDot(perp, perp), R2 = f.r * f.r, sc = r2 < R2 ? R2 : r2;
	vec3_t dv = { 0.0f, 0.0f, 0.0f };
	if (f.u > 1.0f) {
		// round a cylinder: U - R^2 / r^2 (2 (U.r) r - U); behind him the stream has come off
		const float w = (R2 / sc) * (1.0f - Clamp01(mcDot(perp, f.uh) / (0.7f * f.r)));
		if (w > 0.0f) {
			const float ur = mcDot(f.U, perp) / sc;
			for (int k = 0; k < 3; k++) dv[k] = -w * (2.0f * ur * perp[k] - f.U[k]);
		}
	}
	// close to the body the air along him (a fall, a jump) is slowed down by his legs and hips
	const float nr = r2 / (4.0f * R2);
	float hold = CK.axial * expf(-nr * nr);
	if (f.uw > 1.0f) {
		// his wake: the air behind him travels as he did a moment ago, so it catches up with the cape when he stops
		const float along = mcDot(perp, f.uhw);
		if (along > 0.0f) {
			vec3_t sd;
			mcCross(f.d, f.uhw, sd);
			const float y = mcDot(perp, sd), hw = f.r * (1.15f + 0.10f * along / f.r);
			const float y2 = y * y / (hw * hw);
			const float far_ = along / (2.0f * f.r * CK.wakeLen);
			const float def = CK.wakeDef / (1.0f + far_ * far_) * expf(-y2 * y2) * Clamp01(along / (0.7f * f.r));
			mcMA(dv, -def, f.Uw, dv);
			// ... and the vortices he sheds to one side and the other as he goes
			mcMA(dv, CK.shed * f.uw * sinf(f.phase - f.k * along) * expf(-0.25f * y2) * Clamp01(along / (3.0f * f.r)), sd, dv);
			const float w = def * f.uw / (f.uw + 0.5f * fabsf(f.axw));	// (slanting air: the wake lies over the cape as a whole)
			if (w > hold) hold = w;
		}
	}
	mcMA(dv, -hold * f.axw, f.d, dv);
	mcMA(air, e, dv, air);
}

// One 16 ms step of the free capes of a character. The pose goes from tgtFrom to tgtTo, the body's shapes from capsFrom to
// caps; other loose cloth of the group has done its step already (otherFrom: where it was, in->p: where it is).
#ifdef MC_BENCH
static double g_cuhr[8]; static std::chrono::steady_clock::time_point g_cu0;
#define CUHR0 g_cu0 = std::chrono::steady_clock::now();
#define CUHR(i) { const auto nw_ = std::chrono::steady_clock::now(); g_cuhr[i] += std::chrono::duration<double, std::micro>(nw_ - g_cu0).count(); g_cu0 = nw_; }
#else
#define CUHR0
#define CUHR(i)
#endif
static void StepCape(const mcGroup_t* g, mcInstance_t* in, const mcCapeMesh_t& m, const std::vector<float>& tgtFrom, const std::vector<float>& tgtTo,
	const mcCapsule_t* caps, int ncaps, const mcParams_t* prm, const mcCapsule_t* capsFrom, const std::vector<float>& otherFrom) {
	CUHR0
	const int np = g->numParticles;
	// (further from the viewer fewer substeps do: nothing in here depends on their number but the last bit of stretch)
	const int sub = (std::max)(1, (std::min)(32, (int)(CK.sub * (in->lod >= 2 ? 0.5f : in->lod == 1 ? 0.67f : 1.0f) + 0.5f)));
	const float h = MC_DT / sub, ih = 1.0f / h;
	const int oldSub = prm->iterations < 1 ? 1 : (prm->iterations > 16 ? 16 : prm->iterations);
	const float hOld = MC_DT / oldSub;	// in->prev is one of these behind in->p
	const float fig = in->figScale;
	thread_local static std::vector<float> V, X0, N, AIR, POCK, RST, pinA, pinB, K0;
	V.resize((size_t)np * 3); X0.resize((size_t)np * 3); N.resize((size_t)np * 3); AIR.resize((size_t)np * 3); POCK.assign((size_t)np, 0.0f);

	// ---- where the attached edge goes in this step
	pinA.assign(in->p.begin(), in->p.end());
	pinB.assign(in->p.begin(), in->p.end());
	for (int p = 0; p < np; p++) {
		if (g->freedom[p] <= 0.0f) { mcCopy(&tgtFrom[(size_t)p * 3], &pinA[(size_t)p * 3]); mcCopy(&tgtTo[(size_t)p * 3], &pinB[(size_t)p * 3]); }
		else if (!m.mask[p] && otherFrom.size() == in->p.size()) mcCopy(&otherFrom[(size_t)p * 3], &pinA[(size_t)p * 3]);
	}
	// 'start': a figure of the game is at full speed within a tenth of a second (5 g), and its jump clips carry it far over the
	// place where it stands and pull it back down before it lands. A robe stayed behind: it stood out level from the belt at a
	// start and turned inside out over the chest at a landing. What its attached edge gains over the line's limit it gains too.
	vec3_t kick = { 0.0f, 0.0f, 0.0f };
	if (m.start > 0.0f) {
		vec3_t v = { 0.0f, 0.0f, 0.0f };
		int n = 0;
		for (int p = 0; p < np; p++) if (g->freedom[p] <= 0.0f && m.mask[p]) {
			for (int k = 0; k < 3; k++) v[k] += pinB[(size_t)p * 3 + k] - pinA[(size_t)p * 3 + k];
			n++;
		}
		if (n) {
			mcScale(v, 1.0f / (n * MC_DT), v);
			mcSub(v, in->capeEdge, kick);
			const float dv = mcLen(kick), most = m.start * MC_DT;
			mcScale(kick, in->capeEdgeOn && dv > most && dv < 1500.0f ? 1.0f - most / dv : 0.0f, kick);
			mcCopy(v, in->capeEdge);
			in->capeEdgeOn = true;
			// the air in and about the robe goes along too, or a clip that pulls the body down at 20 m/s opens it like a parachute
			const float keep = CK.robeAir > 0.0f ? expf(-MC_DT / CK.robeAir) : 0.0f;
			for (int k = 0; k < 3; k++) in->robeCarry[k] = (in->robeCarry[k] + kick[k]) * keep;
		}
	}
	for (int p : m.pts) {
		const size_t i = (size_t)p * 3;
		for (int k = 0; k < 3; k++) V[i + k] = (in->p[i + k] - in->prev[i + k]) / hOld + kick[k];
		if (in->impulse.size() == in->p.size()) mcAdd(&V[i], &in->impulse[i], &V[i]);
	}

	// ---- the air round the wearer
	mcCapeFlow_t fl;
	mcCopy(in->originVel, fl.body);
	{
		// the weather comes in gusts, stronger and weaker and from a little to the left and the right (the strength as for all cloth)
		const float t = prm->timeSec, gs = 1.0f + prm->gust * (0.6f * sinf(t * 1.3f) + 0.4f * sinf(t * 3.7f + 1.1f));
		const float veer = CK.veer * prm->gust * (0.55f * sinf(t * 0.9f + 0.7f + CK.seed) + 0.45f * sinf(t * 2.9f + 2.3f));
		mcScale(prm->wind, gs, fl.wind);
		vec3_t sd;
		mcCross(in->up, prm->wind, sd);
		mcMA(fl.wind, veer, sd, fl.wind);
		mcAdd(fl.wind, prm->zoneWind, fl.wind);
	}
	{
		vec3_t top = { 0, 0, 0 }, mid = { 0, 0, 0 };
		int n = 0;
		for (int c = 0; c < ncaps; c++) if (caps[c].hard == 0) { mcAdd(mid, caps[c].a, mid); mcAdd(mid, caps[c].b, mid); n += 2; }
		if (n) mcScale(mid, 1.0f / n, mid); else mcCopy(in->lastOrigin, mid);
		// the axis: from the middle of his shapes to the attached edge, as he stands, leans or rolls
		int k = 0;
		for (int p = 0; p < np; p++) if (g->freedom[p] <= 0.0f && m.mask[p]) { mcAdd(top, &tgtTo[(size_t)p * 3], top); k++; }
		if (k) { mcScale(top, 1.0f / k, top); mcSub(top, mid, fl.d); }
		if (!k || m.worn || mcNorm(fl.d) < 1.0f) mcCopy(in->up, fl.d);	// (worn round the hips the edge lies at his middle)
		float hf = 0.0f;
		for (int c = 0; c < ncaps; c++) if (caps[c].hard == 0) {
			vec3_t q;
			mcSub(caps[c].a, mid, q); hf = (std::max)(hf, fabsf(mcDot(q, fl.d)) + caps[c].r);
			mcSub(caps[c].b, mid, q); hf = (std::max)(hf, fabsf(mcDot(q, fl.d)) + caps[c].r);
		}
		mcCopy(mid, fl.c);
		fl.half = hf > 1.0f ? hf : 30.0f * fig;
		fl.r = CK.bodyR * fig;
		vec3_t all;
		mcSub(fl.wind, fl.body, all);
		mcMA(all, -mcDot(all, fl.d), fl.d, fl.U);
		mcCopy(fl.U, fl.uh);
		fl.u = mcNorm(fl.uh);
		mcSub(fl.body, in->capeBody, all);
		mcMA(in->capeBody, mcLen(all) > 2000.0f ? 1.0f : 1.0f - expf(-MC_DT / CK.wakeLag), all, in->capeBody);
		mcSub(fl.wind, in->capeBody, all);
		fl.axw = mcDot(all, fl.d);
		mcMA(all, -fl.axw, fl.d, fl.Uw);
		mcCopy(fl.Uw, fl.uhw);
		fl.uw = mcNorm(fl.uhw);
		// Strouhal: 0.2 of a stream's way over the body's width each second
		const float om = 6.2831853f * 0.2f * fl.uw / (2.0f * fl.r);
		in->capePhase += om * MC_DT;
		if (in->capePhase > 6283.1853f) in->capePhase -= 6283.1853f;
		fl.phase = in->capePhase + CK.seed;
		fl.k = fl.uw > 1.0f ? om / (0.8f * fl.uw) : 0.0f;
	}
	vec3_t stream;
	mcSub(fl.wind, fl.body, stream);
	const float us = mcLen(stream);
	in->capeClock += MC_DT * (0.4f + us / (3.0f * fl.r)) ;
	const float unit = CK.unit;
	for (int p : m.pts) {
		const float* x = &in->p[(size_t)p * 3];
		float* a = &AIR[(size_t)p * 3];
		CapeFlowAt(fl, x, a);
		if (m.start > 0.0f) mcAdd(a, in->robeCarry, a);
		// turbulence: three slow waves across and along the sheet, each cloth its own
		if (us > 5.0f && CK.eddy > 0.0f) {
			const float q = (float)in->capeClock, s0 = (float)(in->turbSeed & 1023) * 0.0061f + CK.seed, L = 1.0f / (1.6f * fl.r);
			vec3_t rel;
			mcSub(x, fl.c, rel);
			const float amp = CK.eddy * us;
			a[0] += amp * sinf(q * 1.7f + s0 + rel[1] * L + rel[2] * 0.6f * L);
			a[1] += amp * sinf(q * 1.3f + 2.1f + s0 * 1.7f + rel[2] * L - rel[0] * 0.7f * L);
			a[2] += 0.7f * amp * sinf(q * 2.1f + 4.4f + s0 * 2.3f + rel[0] * L + rel[1] * 0.8f * L);
		}
		// the air caught between the sheet and its wearer: it comes in at the hem and cannot get out at the collar
		const int an = m.anchor[p];
		if (an >= 0 && CK.pocket > 0.0f) {
			vec3_t sa;
			mcSub(&pinB[(size_t)an * 3], x, sa);
			if (mcNorm(sa) > 1e-3f) {
				const float ui = mcDot(stream, sa);
				if (ui > 0.0f) POCK[p] = ui * ui;
			}
		}
	}

	// ---- constants of the step
	const float gv = prm->gravity * CK.grav;
	const float bendTau = m.worn ? CK.wornTau : CK.bendTau, bendW = m.start > 0.0f ? CK.robeBend : m.worn ? CK.wornBend : CK.bend, bendRest = CK.bendRest;
	const float bendDamp = bendTau > 0.0f ? 1.0f - expf(-2.0f * h / bendTau) : 1.0f;	// (every other substep)
	const float push = CK.squeeze * CK.squeeze * h * h / (1.0f + CK.squeeze * CK.squeeze * h * h);
	const float riseS = CK.riseW * CK.riseW * h * h / (1.0f + CK.riseW * CK.riseW * h * h);
	// where a cape's front is: away from where the pose has the cloth (a poncho has none)
	vec3_t front = { 0, 0, 0 };
	if (CK.over > 0.0f && fl.half > 0.0f && !m.worn) {
		vec3_t mean = { 0, 0, 0 };
		int k = 0;
		for (int p : m.pts) if (m.anchor[p] >= 0) { mcAdd(mean, &tgtTo[(size_t)p * 3], mean); k++; }
		if (k) {
			mcScale(mean, 1.0f / k, mean);
			mcSub(fl.c, mean, front);
			mcMA(front, -mcDot(front, in->up), in->up, front);
			if (mcNorm(front) > 2.0f * fig) { mcAdd(front, in->up, front); mcNorm(front); }
			else front[0] = front[1] = front[2] = 0.0f;
		}
	}
	const bool overOn = mcDot(front, front) > 0.5f;
	const float bend2 = bendW * bendW * 8.0f * h * h;	// (every other substep; 1 at 'bend 0.5')
	const float added = CK.added * CK.rho * 3.14159265f * CK.width * 0.25f;
	thread_local static std::vector<float> CQ, MU;
	CQ.resize((size_t)np); MU.resize((size_t)np);
	for (int p : m.pts) {
		const float sig = (std::max)(m.start > 0.0f ? CK.robeSigma : 0.0f, CK.sigma * (std::max)(1.5f, g->weight[p])) * (1.0f + Clamp01(prm->wet));	// (cape cloth is never lighter)
		CQ[p] = 0.5f * CK.rho / (sig * unit);	// 1/unit: acceleration = CQ C u^2
		const float mu = added / sig;
		MU[p] = mu / (1.0f + mu);				// the share the air takes of any push across the sheet
	}
	RST.resize(m.links.size());
	for (size_t l = 0; l < m.links.size(); l++) {
		const mcCapeLink_t& k = m.links[l];
		float r = k.bind * fig;
		if (k.pin) {	// at the attached edge the skinning may have them further apart than the cut
			vec3_t d;
			mcSub(&tgtTo[(size_t)k.a * 3], &tgtTo[(size_t)k.b * 3], d);
			r = (std::max)(r, mcLen(d));
		}
		RST[l] = r;
	}
	// how far from its attached point the cloth lets every point get
	thread_local static std::vector<float> REACH;
	REACH.assign((size_t)np, 0.0f);
	for (size_t i = 0; i + 1 < m.way.size(); i += 2) {
		const mcCapeLink_t& k = m.links[m.way[i + 1]];
		REACH[m.way[i]] = REACH[k.a == m.way[i] ? k.b : k.a] + RST[m.way[i + 1]];
	}

	CUHR(0)
	// ---- contacts with the body for this step
	struct con_t { int a, b, c, cap, wait, wrong; float key, bc[3], t, need, den, mu, rate, dist, back; vec3_t n, side; };
	thread_local static std::vector<con_t> con;
	con.clear();
	const std::vector<float>& old = in->capeSide;	// 5 floats: key (triangle and shape), normal, steps on the other side
	if (CK.tri > 0.0f) {
		size_t seen = 0;
		const size_t nt = m.tris.size() / 3;
		float cmid[MC_NEAR_CAPS][3], crad[MC_NEAR_CAPS], cway[MC_NEAR_CAPS];	// each shape's way in this step and the sphere round it
		for (int c = 0; c < ncaps; c++) {
			const mcCapsule_t& K = caps[c];
			const mcCapsule_t& F = capsFrom ? capsFrom[c] : K;
			vec3_t da, db, ab;
			mcSub(K.a, F.a, da); mcSub(K.b, F.b, db); mcSub(F.b, F.a, ab);
			if (capsFrom) { mcMA(da, -MC_DT, fl.body, da); mcMA(db, -MC_DT, fl.body, db); }	// (against the cloth, which travels with him)
			cway[c] = sqrtf((std::max)(mcDot(da, da), mcDot(db, db)));
			for (int k = 0; k < 3; k++) cmid[c][k] = 0.5f * (F.a[k] + F.b[k]);
			crad[c] = 0.5f * mcLen(ab) + K.r + cway[c];
		}
		// Which side of each holstered thing the sheet lies on in the pose, as a whole: between it and the body (a kama) or over it (a
		// poncho). For the triangles the pose has it stick through, and for the thing itself: it makes room only for a kama (MC_ToolStep)
		int row[MC_NEAR_CAPS];
		bool anyRow = false;
		for (int c = 0; c < ncaps; c++) {
			row[c] = -1;
			if (!m.worn || caps[c].hard != 4 || !caps[c].carried || CK.oneSide < 0.5f) continue;
			anyRow = true;
			row[c] = in->nearId[c];
			for (int q = 0; q < c && row[c] == in->nearId[c]; q++) for (int e = 0; e < 2 && row[q] >= 0; e++) {
				vec3_t at, d;
				ClosestOnAxis(caps[q], e ? caps[c].b : caps[c].a, at);	// (the next slice starts at its end, a grip on its axis)
				mcSub(e ? caps[c].b : caps[c].a, at, d);
				if (mcDot(d, d) < 0.25f * fig * fig) { row[c] = row[q]; break; }
			}
		}
		in->toolRows.clear();
		if (anyRow) {
			struct sum_t { int row, surf; float s, w; };
			thread_local static std::vector<sum_t> sums;
			sums.clear();
			for (int c = 0; c < ncaps; c++) {
				if (row[c] < 0) continue;
				const mcCapsule_t& K = caps[c];
				vec3_t off;
				for (int j = 0; j < 3; j++) off[j] = cmid[c][j] - fl.c[j];
				mcMA(off, -mcDot(off, fl.d), fl.d, off);
				if (mcNorm(off) < 1e-3f) continue;
				const float far1 = K.r + 3.0f * fig;
				for (size_t ti = 0; ti < nt; ti++) {
					const float* ta = &tgtTo[(size_t)m.tris[ti * 3] * 3], * tb = &tgtTo[(size_t)m.tris[ti * 3 + 1] * 3], * tc = &tgtTo[(size_t)m.tris[ti * 3 + 2] * 3];
					vec3_t mid, q, d, e1, e2, n;
					for (int j = 0; j < 3; j++) mid[j] = (ta[j] + tb[j] + tc[j]) * (1.0f / 3.0f);
					ClosestOnAxis(K, mid, q);
					mcSub(mid, q, d);
					const float out = mcDot(d, off), d2 = mcDot(d, d);
					if (d2 > far1 * far1 && (out < 0.0f || out > 14.0f * fig || d2 - out * out > far1 * far1)) continue;	// (a cloak hangs well clear of it)
					mcSub(tb, ta, e1); mcSub(tc, ta, e2);
					mcCross(e1, e2, n);
					const float w = mcLen(n);
					const int surf = g->partSurf[m.tris[ti * 3]];
					if (surf < 32 && in->offMask >> surf & 1u) continue;	// (not drawn on this one)
					size_t k = 0;
					while (k < sums.size() && (sums[k].row != row[c] || sums[k].surf != surf)) k++;
					if (k == sums.size()) sums.push_back({ row[c], surf, 0.0f, 0.0f });
					sums[k].s += out * w;
					sums[k].w += w;
				}
			}
			for (const sum_t& u : sums) {
				if (u.w <= 0.0f) continue;
				const float key = (float)(u.row * 256 + u.surf), v = u.s / u.w;
				size_t k = 0;
				while (k + 1 < in->toolOver.size() && in->toolOver[k] != key) k += 2;
				if (k + 1 >= in->toolOver.size()) { in->toolOver.push_back(key); in->toolOver.push_back(v); }
				else in->toolOver[k + 1] += (v - in->toolOver[k + 1]) * 0.05f;	// (slow: a swing of a leg does not turn it round)
			}
			for (int c = 0; c < ncaps; c++) {
				if (row[c] < 0 || row[c] != in->nearId[c]) continue;	// the first shape of each row
				int last = c;
				for (int q = c; q < ncaps; q++) if (row[q] == row[c]) last = q;
				float over = 0.0f;
				for (size_t k = 0; k + 1 < in->toolOver.size(); k += 2) if ((int)in->toolOver[k] / 256 == row[c]) over = over == 0.0f ? in->toolOver[k + 1] : (std::max)(over, in->toolOver[k + 1]);
				for (int j = 0; j < 3; j++) in->toolRows.push_back(0.5f * (cmid[c][j] + cmid[last][j]));
				in->toolRows.push_back(over);
			}
		}
		auto toolSide = [&](const int r, const int surf) {
			if (r >= 0) for (size_t k = 0; k + 1 < in->toolOver.size(); k += 2) if (in->toolOver[k] == (float)(r * 256 + surf)) return in->toolOver[k + 1];
			return 0.0f;
		};
		for (size_t ti = 0; ti < nt; ti++) {
			const int a = m.tris[ti * 3], b = m.tris[ti * 3 + 1], c = m.tris[ti * 3 + 2];
			if (g->freedom[a] <= 0.0f && g->freedom[b] <= 0.0f && g->freedom[c] <= 0.0f) continue;
			const float* xa = &in->p[(size_t)a * 3], * xb = &in->p[(size_t)b * 3], * xc = &in->p[(size_t)c * 3];
			vec3_t mid;
			for (int k = 0; k < 3; k++) mid[k] = (xa[k] + xb[k] + xc[k]) * (1.0f / 3.0f);
			float R2 = 0.0f, vm = 0.0f;
			for (int q = 0; q < 3; q++) {
				const int id = q == 0 ? a : q == 1 ? b : c;
				vec3_t d;
				mcSub(&in->p[(size_t)id * 3], mid, d);
				R2 = (std::max)(R2, mcDot(d, d));
				if (g->freedom[id] > 0.0f) {
					if (capsFrom) mcSub(&V[(size_t)id * 3], fl.body, d); else mcCopy(&V[(size_t)id * 3], d);
					vm = (std::max)(vm, mcDot(d, d));
				}
			}
			const float R = sqrtf(R2), way = (std::min)(sqrtf(vm), 1200.0f) * MC_DT;
			const float rs = (std::min)(g->rootS[a], (std::min)(g->rootS[b], g->rootS[c]));
			const float th = (std::max)(MC_MARGIN, 0.5f * (std::max)(g->thick[a], (std::max)(g->thick[b], g->thick[c]))) + CK.gap + m.deep[ti] * fig;
			for (int c0 = 0; c0 < ncaps; c0++) {
				const mcCapsule_t& K = caps[c0];
				const mcCapsule_t& F = capsFrom ? capsFrom[c0] : K;
				vec3_t q, d;
				const float own = R + th + way + 0.5f;
				mcSub(mid, cmid[c0], d);
				if (mcDot(d, d) > (own + crad[c0]) * (own + crad[c0])) continue;
				ClosestOnAxis(F, mid, q); mcSub(mid, q, d);
				const float reach = own + K.r + cway[c0];
				if (mcDot(d, d) > reach * reach) continue;
				con_t k;
				k.wait = 0; k.back = 2.5f;
				k.rate = ((way + cway[c0]) * 1.5f + 0.6f) / sub;	// what the two may come nearer in a substep
				k.a = a; k.b = b; k.c = c; k.cap = c0;
				k.key = (float)(ti * 256 + in->nearId[c0]);	// (exact up to 65536 triangles)
				k.need = K.r + th;
				// most of these pairs turn out to be clear of each other for the whole step. All of the shape's axis lies behind the
				// plane through q across d, so the triangle's nearest corner along d is a floor for their distance: the exact one
				// (ClosestSegTri) is not worked out for them. (Not for a pair the last step had: its side is still asked for)
				while (seen + 4 < old.size() && old[seen] < k.key) seen += 5;
				if (seen + 4 >= old.size() || old[seen] != k.key) {
					const float dl = mcLen(d), clear = k.need + k.rate * sub + 0.01f;
					if (dl > clear) {
						vec3_t ea, eb, ec;
						mcSub(xa, q, ea); mcSub(xb, q, eb); mcSub(xc, q, ec);
						if ((std::min)(mcDot(ea, d), (std::min)(mcDot(eb, d), mcDot(ec, d))) > clear * dl) continue;
					}
				}
				k.mu = CK.fric * (K.hard == 1 ? 1.2f : 1.0f);
				k.side[0] = k.side[1] = k.side[2] = 0.0f;
				float dPose = -1.0f;	// how far the pose has the two apart, once it was asked for
				if (m.worn && (K.hard != 4 || K.carried)) {
					// cloth worn on the body is modelled close to it, or in it: no further off than the pose has it, but some way out of a limb.
					// And the pose tells which side of a shape it belongs on: always the outer one, over a belt's pouches and under a holster
					// (a gun in the hand goes anywhere: that one is asked the last step's side, as for a cape)
					float bc[3], t;
					const float dA = ClosestSegTri(&tgtTo[(size_t)a * 3], &tgtTo[(size_t)b * 3], &tgtTo[(size_t)c * 3], K.a, K.b, bc, t);
					dPose = dA;
					if (dA > 0.3f * K.r) for (int j = 0; j < 3; j++)
						k.side[j] = (bc[0] * tgtTo[(size_t)a * 3 + j] + bc[1] * tgtTo[(size_t)b * 3 + j] + bc[2] * tgtTo[(size_t)c * 3 + j] - (K.a[j] + (K.b[j] - K.a[j]) * t)) / dA;
					float part = m.round[ti] ? CK.wornIn : 1.0f;
					if (K.hard == 4) {
						// between a leg and a gun it is pressed into it; over it, it is not: is it on the side away from the body?
						vec3_t off;
						for (int j = 0; j < 3; j++) off[j] = K.a[j] + (K.b[j] - K.a[j]) * t - fl.c[j];
						mcMA(off, -mcDot(off, fl.d), fl.d, off);
						mcNorm(off);
						if (mcDot(k.side, k.side) < 0.5f) {	// (the pose has it across the triangle)
							const float all = toolSide(row[c0], g->partSurf[a]);
							if (all != 0.0f) mcScale(off, all > 0.0f ? 1.0f : -1.0f, k.side);
						}
						part = mcDot(off, k.side) > 0.3f ? 1.0f : CK.wornTool;
					}
					k.need = (std::min)(k.need, (std::max)(dA, part * K.r));
				}
				if (rs < 0.35f) {
					// near the attached edge the model may lie in the shape: no further out than the pose has it
					float bc[3], t;
					const float dA = dPose >= 0.0f ? dPose : ClosestSegTri(&tgtTo[(size_t)a * 3], &tgtTo[(size_t)b * 3], &tgtTo[(size_t)c * 3], K.a, K.b, bc, t);
					const float w = Clamp01((rs - 0.12f) / 0.23f), low = (std::min)(k.need, dA);
					k.need = low + (k.need - low) * w;
				}
				k.den = -1.0f; k.dist = 0.0f; k.wrong = 0;
				con.push_back(k);
			}
		}
	}
	// A thing in the hand (a hilt, a barrel) that sticks through a triangle: pushed aside, the sheet stays on it - it has to slip off an
	// end. Which one: the nearer end of the whole thing (it may be several shapes in a row), but not over the hand that holds it.
	auto slipOff = [&](con_t& k) {
		vec3_t e1, e2, tn, at;
		const float* xa = &in->p[(size_t)k.a * 3], * xb = &in->p[(size_t)k.b * 3], * xc = &in->p[(size_t)k.c * 3];
		mcSub(xb, xa, e1); mcSub(xc, xa, e2);
		mcCross(e1, e2, tn);
		if (mcNorm(tn) < 1e-4f) return;
		const mcCapsule_t* S = capsFrom ? capsFrom : caps;
		for (int q = 0; q < 3; q++) at[q] = S[k.cap].a[q] + (S[k.cap].b[q] - S[k.cap].a[q]) * k.t;
		float way[2];
		for (int e = 0; e < 2; e++) {
			vec3_t from, to;
			mcCopy(at, from);
			mcCopy(e ? S[k.cap].b : S[k.cap].a, to);
			way[e] = 0.0f;
			int used[8], nu = 0;
			used[nu++] = k.cap;
			for (;;) {
				vec3_t d;
				mcSub(to, from, d);
				way[e] += mcLen(d);
				for (int c = 0; c < ncaps; c++) {
					if (caps[c].hard != 1) continue;
					float u, v, d2 = 0.0f;
					ClosestSegSeg(from, to, S[c].a, S[c].b, u, v);
					for (int q = 0; q < 3; q++) { const float g1 = from[q] + (to[q] - from[q]) * u - S[c].a[q] - (S[c].b[q] - S[c].a[q]) * v; d2 += g1 * g1; }
					if (u > 0.01f && d2 < 0.36f * S[c].r * S[c].r) { way[e] += 1000.0f; break; }
				}
				// the next shape of the row
				int next = -1, end = 0;
				for (int c = 0; c < ncaps && next < 0 && nu < 8; c++) {
					if (caps[c].hard != 4 || caps[c].carried) continue;
					bool was = false;
					for (int q = 0; q < nu; q++) was |= used[q] == c;
					for (int q = 0; q < 2 && !was && next < 0; q++) {
						mcSub(q ? S[c].b : S[c].a, to, d);
						if (mcDot(d, d) < 0.25f * fig * fig) { next = c; end = q; }
					}
				}
				if (next < 0) {
					// (the root of a grip is no end to slip off)
					for (int c = 0; c < ncaps; c++) {
						if (c == used[nu - 1] || caps[c].hard != 4 || caps[c].carried) continue;
						vec3_t on, u, v;
						ClosestOnAxis(S[c], to, on);
						mcSub(to, on, d);
						mcSub(to, from, u); mcSub(S[c].b, S[c].a, v);
						mcNorm(u); mcNorm(v);
						if (mcDot(d, d) < 0.25f * fig * fig && fabsf(mcDot(u, v)) < 0.8f) { way[e] += 1000.0f; break; }
					}
					break;
				}
				used[nu++] = next;
				mcCopy(to, from);
				mcCopy(end ? S[next].a : S[next].b, to);
			}
		}
		vec3_t ax;
		mcSub(S[k.cap].b, S[k.cap].a, ax);
		const float s = mcDot(ax, tn) * (way[1] < way[0] ? 1.0f : -1.0f);
		mcScale(tn, s < 0.0f ? -1.0f : 1.0f, k.n);
		k.wait = 0;
	};
	// which side of each shape the sheet is on: as in the last step, else as it lies now
	auto conSide = [&](con_t& k, const mcCapsule_t& C, bool first) {
		const float* xa = &in->p[(size_t)k.a * 3], * xb = &in->p[(size_t)k.b * 3], * xc = &in->p[(size_t)k.c * 3];
		float t;
		const float dist = ClosestSegTri(xa, xb, xc, C.a, C.b, k.bc, t);
		k.t = t; k.dist = dist;
		vec3_t d;
		for (int q = 0; q < 3; q++) d[q] = k.bc[0] * xa[q] + k.bc[1] * xb[q] + k.bc[2] * xc[q] - (C.a[q] + (C.b[q] - C.a[q]) * t);
		if (dist > 1e-3f) mcScale(d, 1.0f / dist, d);
		k.wait = 0;
		if (mcDot(d, k.n) > 0.0f || first) {	// clear of it for some substeps
			const float room = dist - k.need;
			if (room > 0.0f) k.wait = (int)(room / k.rate);
		}
		if (first) { if (dist > 1e-3f) mcCopy(d, k.n); else k.n[0] = k.n[1] = k.n[2] = 0.0f; }
		else if (dist > 1e-3f && mcDot(d, k.n) > 0.0f) mcCopy(d, k.n);
		const float wa = g->freedom[k.a] > 0.0f ? 1.0f : 0.0f, wb = g->freedom[k.b] > 0.0f ? 1.0f : 0.0f, wc = g->freedom[k.c] > 0.0f ? 1.0f : 0.0f;
		k.den = wa * k.bc[0] * k.bc[0] + wb * k.bc[1] * k.bc[1] + wc * k.bc[2] * k.bc[2];
	};
	{
		size_t o = 0, kept = 0, group = 0;
		for (con_t& k : con) {
			conSide(k, capsFrom ? capsFrom[k.cap] : caps[k.cap], true);
			// (both lists run over the triangles and shapes in the same order: their keys go up)
			while (o + 4 < old.size() && old[o] < k.key) o += 5;
			if (o + 4 < old.size() && old[o] == k.key) {
				const float* n0 = &old[o + 1];
				if (mcDot(n0, n0) > 0.5f && k.dist <= 1e-3f) {	// right through the sheet (a hilt, a barrel): out again to the side it came from
					mcCopy(n0, k.n);
					k.wrong = (int)old[o + 4] + (m.worn ? 1 : 0);
				}
				else if (mcDot(n0, n0) > 0.5f && mcDot(k.n, n0) < 0.0f) {
					// on the other side of the shape: back through it - unless it stays there, clear of the shape: then it went round
					// (a cape thrown over the head) and is where it belongs
					k.wrong = (int)old[o + 4] + 1;
					if ((k.wrong >= 3 && k.dist > k.need) || k.wrong >= 10) k.wrong = 0;
					else { mcCopy(n0, k.n); k.wait = 0; }
				}
				o += 5;
			}
			if (k.dist <= 1e-3f && caps[k.cap].hard == 4 && !caps[k.cap].carried && CK.off > (m.worn ? 0.5f : 1.5f)) slipOff(k);
			if (mcDot(k.side, k.side) > 0.5f && (mcDot(k.n, k.side) < 0.0f || (k.dist <= 1e-3f && mcDot(k.n, k.n) < 0.5f))) {
				// worn cloth on the wrong side (a kama thrown up over the belt): the body lets it fall back - held by the contact it
				// would stay up there -, a holstered gun presses it back
				if (caps[k.cap].hard != 4) continue;
				k.back = CK.wornBack;
				mcCopy(k.side, k.n); k.wait = 0;
			}
			if (k.wait >= sub) continue;	// (cannot touch in this step)
			if (m.worn && kept && (con[kept - 1].a != k.a || con[kept - 1].b != k.b || con[kept - 1].c != k.c)) group = kept;
			if (m.worn && caps[k.cap].hard != 4 && (int)(kept - group) >= (int)CK.wornMost) {
				// the one with the most room of these goes (the list stays in its order)
				size_t far1 = kept;
				float most = k.dist - k.need;
				int body = 0;
				for (size_t q = group; q < kept; q++) {
					if (caps[con[q].cap].hard == 4) continue;
					body++;
					const float room = con[q].dist - con[q].need;
					if (room > most) { most = room; far1 = q; }
				}
				if (body >= (int)CK.wornMost) {
					if (far1 == kept) continue;
					for (size_t q = far1; q + 1 < kept; q++) con[q] = con[q + 1];
					kept--;
				}
			}
			con[kept++] = k;
		}
		con.resize(kept);
	}
	if (CK.self > 0.0f && g->anySelf) BuildSelfPairs(g, in); else in->selfPairs.clear();
	const float thick = g->selfThick * fig;

	CUHR(1)
	// ---- the substeps
	mcCapsule_t cs[MC_NEAR_CAPS];
	auto capsAtT = [&](float t1) {
		for (int c = 0; c < ncaps; c++) {
			cs[c] = caps[c];
			if (!capsFrom) continue;
			for (int k = 0; k < 3; k++) {
				cs[c].a[k] = capsFrom[c].a[k] + (caps[c].a[k] - capsFrom[c].a[k]) * t1;
				cs[c].b[k] = capsFrom[c].b[k] + (caps[c].b[k] - capsFrom[c].b[k]) * t1;
			}
		}
	};
	const int nw = prm->numWalls < 0 ? 0 : (prm->numWalls > 8 ? 8 : prm->numWalls);
	for (int s = 0; s < sub; s++) {
		const float t1 = (float)(s + 1) / sub;
		if (s % 3 == 0) {
			// the sheet's normals
			for (int t : m.tris) N[(size_t)t * 3] = N[(size_t)t * 3 + 1] = N[(size_t)t * 3 + 2] = 0.0f;
			for (size_t t = 0; t + 2 < m.tris.size(); t += 3) {
				const int a = m.tris[t], b = m.tris[t + 1], c = m.tris[t + 2];
				vec3_t e1, e2, n;
				mcSub(&in->p[(size_t)b * 3], &in->p[(size_t)a * 3], e1); mcSub(&in->p[(size_t)c * 3], &in->p[(size_t)a * 3], e2);
				mcCross(e1, e2, n);
				mcAdd(&N[(size_t)a * 3], n, &N[(size_t)a * 3]); mcAdd(&N[(size_t)b * 3], n, &N[(size_t)b * 3]); mcAdd(&N[(size_t)c * 3], n, &N[(size_t)c * 3]);
			}
			for (int p = 0; p < np; p++) if (m.mask[p]) mcNorm(&N[(size_t)p * 3]);
		}
		// bending friction: the rate at which the sheet folds dies out (a moving or turning flat sheet has none)
		if (bendDamp > 0.0f && !(s & 1)) for (const mcCapeSt_t& b : m.bends) {
			vec3_t r = { 0, 0, 0 };
			for (int j = 0; j < 4; j++) {
				const size_t i = (size_t)b.v[j] * 3;
				if (b.f[j] > 0.0f) mcMA(r, b.w[j], &V[i], r);
				else for (int k = 0; k < 3; k++) r[k] += b.w[j] * (pinB[i + k] - pinA[i + k]) * (1.0f / MC_DT);
			}
			const float q = -bendDamp / b.den * 0.5f;
			for (int j = 0; j < 4; j++) if (b.f[j] > 0.0f) mcMA(&V[(size_t)b.v[j] * 3], q * b.w[j], r, &V[(size_t)b.v[j] * 3]);
		}
		for (int p : m.pts) {
			const size_t i = (size_t)p * 3;
			float* v = &V[i], * x = &in->p[i];
			const float* n = &N[i];
			const float keep = 1.0f - MU[p];
			if (prm->water && x[2] < prm->waterZ) {
				mcScale(v, 1.0f / (1.0f + prm->waterDrag * h), v);
				v[2] += gv * 0.15f * h;
			}
			else {
				vec3_t gr = { 0.0f, 0.0f, -gv * h };
				mcMA(gr, -MU[p] * mcDot(gr, n), n, gr);	// (the air has to be moved along)
				mcAdd(v, gr, v);
				vec3_t rel, tan;
				mcSub(v, &AIR[i], rel);
				const float un = mcDot(rel, n);
				mcMA(rel, -un, n, tan);
				const float ut = mcLen(tan);
				const float an = CQ[p] * (CK.cd * fabsf(un) + CK.cl * ut) * h * keep;
				mcMA(v, -un * an / (1.0f + an), n, v);
				const float at = CQ[p] * CK.cf * ut * h;
				mcMA(v, -at / (1.0f + at), tan, v);
				if (CK.viscOwn > 0.0f) {	// (the cloth's own damping: against its wearer, so a steady wind does not push through it)
					vec3_t own;
					mcSub(v, fl.body, own);
					if (m.start > 0.0f) mcSub(own, in->robeCarry, own);
					mcMA(v, -CK.visc * h / (1.0f + (fabsf(un) + ut) * (1.0f / 30.0f)), own, v);
				}
				else mcMA(v, -CK.visc * h / (1.0f + (fabsf(un) + ut) * (1.0f / 30.0f)), rel, v);
				if (POCK[p] > 0.0f) {
					vec3_t ro;
					mcSub(x, fl.c, ro);
					mcMA(ro, -mcDot(ro, fl.d), fl.d, ro);
					if (mcNorm(ro) > 1e-3f) mcMA(v, CQ[p] * CK.pocket * POCK[p] * mcDot(n, ro) * h * keep, n, v);
				}
			}
			if (m.start > 0.0f && m.anchor[p] >= 0) {
				vec3_t d;
				mcSub(x, &in->p[(size_t)m.anchor[p] * 3], d);
				const float up = mcDot(d, in->up), over = up + CK.robeLow * sqrtf((std::max)(0.0f, mcDot(d, d) - up * up));
				if (over > 0.0f) {
					const float w = Clamp01(over / (6.0f * fig)), rise = mcDot(v, in->up) - mcDot(fl.body, in->up) - mcDot(in->robeCarry, in->up);
					mcMA(v, -w * (gv * CK.robePull * h + (rise > 0.0f ? rise * (1.0f - expf(-h / CK.robeCalm)) : 0.0f)), in->up, v);
				}
			}
			const float vl = mcLen(v);
			if (vl > CK.vmax) mcScale(v, CK.vmax / vl, v);
			mcCopy(x, &X0[i]);
			mcMA(x, h, v, x);
		}
		CUHR(2)
		// the attached edge (and the other cloth) at the end of this substep
		for (int p = 0; p < np; p++) {
			if (m.mask[p] && g->freedom[p] > 0.0f) continue;
			const size_t i = (size_t)p * 3;
			for (int k = 0; k < 3; k++) in->p[i + k] = pinA[i + k] + (pinB[i + k] - pinA[i + k]) * t1;
		}
		capsAtT(t1);
		// edges: rigid when pulled, folding when pushed; across the sheet the air's mass goes with the points
		for (size_t l = 0; l < m.links.size(); l++) {
			const mcCapeLink_t& k = m.links[l];
			float* pa = &in->p[(size_t)k.a * 3], * pb = &in->p[(size_t)k.b * 3];
			vec3_t d;
			mcSub(pb, pa, d);
			const float len = mcLen(d);
			if (len < 1e-5f) continue;
			float C = len - RST[l];
			if (C < 0.0f) C *= push;
			mcScale(d, 1.0f / len, d);
			float wa = k.wa, wb = k.wb;
			const float da = wa > 0.0f ? mcDot(d, &N[(size_t)k.a * 3]) * MU[k.a] : 0.0f, db = wb > 0.0f ? mcDot(d, &N[(size_t)k.b * 3]) * MU[k.b] : 0.0f;
			const float ga = wa > 0.0f ? 1.0f - da * mcDot(d, &N[(size_t)k.a * 3]) : 0.0f, gb = wb > 0.0f ? 1.0f - db * mcDot(d, &N[(size_t)k.b * 3]) : 0.0f;
			const float lam = C / (ga + gb);
			if (wa > 0.0f) { mcMA(pa, lam, d, pa); mcMA(pa, -lam * da, &N[(size_t)k.a * 3], pa); }
			if (wb > 0.0f) { mcMA(pb, -lam, d, pb); mcMA(pb, lam * db, &N[(size_t)k.b * 3], pb); }
		}
		CUHR(3)
		// bending: back towards a share of the cut's own curve
		if (bendW > 0.0f && (s & 1)) for (const mcCapeSt_t& b : m.bends) {	// (every other substep)
			vec3_t H = { 0, 0, 0 };
			for (int j = 0; j < 4; j++) mcMA(H, b.w[j], &in->p[(size_t)b.v[j] * 3], H);
			const float hr = -0.5f * b.rest * fig * bendRest;
			mcMA(H, hr, &N[(size_t)b.v[0] * 3], H); mcMA(H, hr, &N[(size_t)b.v[1] * 3], H);
			const float w2 = bend2 * b.k, q = -w2 / (1.0f + w2) / b.den;
			for (int j = 0; j < 4; j++) if (b.f[j] > 0.0f) mcMA(&in->p[(size_t)b.v[j] * 3], q * b.w[j], H, &in->p[(size_t)b.v[j] * 3]);
		}
		CUHR(4)
		// never further from the attached edge than the cloth between is long (Kim et al. 2012)
		for (int p : m.pts) {
			float* x = &in->p[(size_t)p * 3];
			const int an = m.anchor[p];
			if (an >= 0) {
				vec3_t d;
				mcSub(x, &in->p[(size_t)an * 3], d);
				const float L = REACH[p] * CK.lra;
				const float l2 = mcDot(d, d);
				if (l2 > L * L) mcMA(&in->p[(size_t)an * 3], L / sqrtf(l2), d, x);
				const float up = mcDot(d, in->up);
				for (int side = 0; side < 2; side++) {
					const float* n = side ? front : in->up;
					float over;
					if (side) over = overOn ? mcDot(d, front) - 1.5f * fig : 0.0f;
					else over = up > 0.0f && CK.rise < 10.0f ? up - 1.5f * fig - CK.rise * sqrtf((std::max)(0.0f, l2 - up * up)) : 0.0f;
					if (over <= 0.0f) continue;
					const float c = over * riseS;
					float vn = 0.0f;
					for (int k = 0; k < 3; k++) vn += (x[k] - X0[(size_t)p * 3 + k]) * n[k];
					mcMA(x, -c, n, x);
					mcMA(&X0[(size_t)p * 3], -(c - (std::min)(c, (std::max)(0.0f, vn))), n, &X0[(size_t)p * 3]);	// (it only stops, it is not thrown back)
				}
			}
			if (g->freedom[p] < 0.99f) {
				// half attached: near its place on the shoulders, the freer the further
				const float f = g->freedom[p], L = g->tether[p] * f * f / (1.0f - f + 0.05f);
				vec3_t d, tg;
				for (int k = 0; k < 3; k++) tg[k] = tgtFrom[(size_t)p * 3 + k] + (tgtTo[(size_t)p * 3 + k] - tgtFrom[(size_t)p * 3 + k]) * t1;
				mcSub(x, tg, d);
				const float l = mcLen(d);
				if (l > L) mcMA(tg, L / l, d, x);
			}
		}
		if (thick > 0.05f && !in->selfPairs.empty() && s % 3 == 2) for (size_t i = 0; i + 1 < in->selfPairs.size(); i += 2) {
			const int p = in->selfPairs[i], q = in->selfPairs[i + 1];
			if (!m.live[p] || !m.live[q]) continue;
			float* a = &in->p[(size_t)p * 3], * b = &in->p[(size_t)q * 3];
			vec3_t d;
			mcSub(a, b, d);
			const float l2 = mcDot(d, d);
			if (l2 >= thick * thick || l2 < 1e-8f) continue;
			const float l = sqrtf(l2), c = 0.5f * (thick - l) / l * 0.5f;
			float come = 0.0f;	// how much they came closer in this substep: only that much of the push is motion
			for (int k = 0; k < 3; k++) come -= ((a[k] - X0[(size_t)p * 3 + k]) - (b[k] - X0[(size_t)q * 3 + k])) * d[k] / l;
			const float still = c - (std::min)(c, (std::max)(0.0f, come) * 0.5f / l);
			mcMA(a, c, d, a); mcMA(b, -c, d, b);
			mcMA(&X0[(size_t)p * 3], still, d, &X0[(size_t)p * 3]); mcMA(&X0[(size_t)q * 3], -still, d, &X0[(size_t)q * 3]);
		}
		if (CK.layer > 0.0f && !m.layers.empty() && (s & 1)) for (const mcLayerPair_t& lp : m.layers) {
			// a point of the cape and a triangle of the cloth it lies over (or the other way round): only the cape gives way
			float* xp = &in->p[(size_t)lp.p * 3], * xa = &in->p[(size_t)lp.a * 3], * xb = &in->p[(size_t)lp.b * 3], * xc = &in->p[(size_t)lp.c * 3];
			vec3_t e1, e2, n, v, q;
			mcSub(xp, xa, v);
			if (mcDot(v, v) > 400.0f * fig * fig) continue;
			mcSub(xb, xa, e1); mcSub(xc, xa, e2);
			mcCross(e1, e2, n);
			if (mcNorm(n) < 1e-3f) continue;
			const float hh = mcDot(v, n) * lp.sgn;
			const float need = (std::max)(lp.gap, 0.6f) * fig;
			if (hh >= need || hh < -6.0f * fig) continue;
			float bc[3];
			ClosestPtTri(xp, xa, xb, xc, bc);
			for (int k = 0; k < 3; k++) q[k] = xp[k] - (bc[0] * xa[k] + bc[1] * xb[k] + bc[2] * xc[k]);
			if (mcDot(q, q) - mcDot(q, n) * mcDot(q, n) > 1.0f) continue;
			const float C = (m.worn ? CK.wornLay : 1.0f) * (std::min)(need - hh, 1.0f * fig) * lp.sgn;
			// (two of these substeps' way towards each other is stopped; what is left of the push only sets the layers right)
			const int id4[4] = { lp.p, lp.a, lp.b, lp.c };
			const float w4[4] = { 1.0f, -bc[0], -bc[1], -bc[2] };
			float come = 0.0f;
			for (int j = 0; j < 4; j++) {
				const size_t i = (size_t)id4[j] * 3;
				const bool mine = m.mask[id4[j]] && g->freedom[id4[j]] > 0.0f;
				for (int k = 0; k < 3; k++) come -= w4[j] * n[k] * lp.sgn * (mine ? in->p[i + k] - X0[i + k] : (pinB[i + k] - pinA[i + k]) / sub);
			}
			const float still = C - lp.sgn * (std::min)(fabsf(C), (std::max)(0.0f, come));
			if (m.mask[lp.p]) { if (g->freedom[lp.p] > 0.0f) { mcMA(xp, C, n, xp); mcMA(&X0[(size_t)lp.p * 3], still, n, &X0[(size_t)lp.p * 3]); } }
			else {
				const int id[3] = { lp.a, lp.b, lp.c };
				float den = 0.0f;
				for (int k = 0; k < 3; k++) if (g->freedom[id[k]] > 0.0f) den += bc[k] * bc[k];
				if (den > 0.05f) for (int k = 0; k < 3; k++) if (g->freedom[id[k]] > 0.0f) {
					mcMA(&in->p[(size_t)id[k] * 3], -C * bc[k] / den, n, &in->p[(size_t)id[k] * 3]);
					mcMA(&X0[(size_t)id[k] * 3], -still * bc[k] / den, n, &X0[(size_t)id[k] * 3]);
				}
			}
		}
		CUHR(5)
		// the body
		// (worn cloth caught between a leg and a gun: the gun last, so that it stays outside)
		for (int pass = m.worn ? 0 : 1; pass < 2; pass++) for (con_t& k : con) {
			if (m.worn && (cs[k.cap].hard == 4) != (pass == 1)) continue;
			if (k.wait > 0) { if (--k.wait == 0) k.wait = -1; continue; }
			if (k.wait < 0 || (s && s % 3 == 0)) { conSide(k, cs[k.cap], false); if (k.wait > 0) continue; }
			if (k.den < 1e-4f || mcDot(k.n, k.n) < 0.5f) continue;
			float* xa = &in->p[(size_t)k.a * 3], * xb = &in->p[(size_t)k.b * 3], * xc = &in->p[(size_t)k.c * 3];
			const mcCapsule_t& C = cs[k.cap];
			vec3_t d;
			for (int q = 0; q < 3; q++) d[q] = k.bc[0] * xa[q] + k.bc[1] * xb[q] + k.bc[2] * xc[q] - (C.a[q] + (C.b[q] - C.a[q]) * k.t);
			const float dist = mcDot(d, k.n);
			const float deep = k.need - dist;
			if (deep <= 0.0f) continue;
			const float lim = (std::min)(deep, k.back * fig);	// (out of a shape it was caught in: not in one jump)
			vec3_t mv, way;
			mcScale(k.n, lim, mv);
			for (int q = 0; q < 3; q++) {
				way[q] = k.bc[0] * (xa[q] - (g->freedom[k.a] > 0.0f ? X0[(size_t)k.a * 3 + q] : xa[q])) + k.bc[1] * (xb[q] - (g->freedom[k.b] > 0.0f ? X0[(size_t)k.b * 3 + q] : xb[q]))
					+ k.bc[2] * (xc[q] - (g->freedom[k.c] > 0.0f ? X0[(size_t)k.c * 3 + q] : xc[q]));
				if (capsFrom) {
					const float ca = (caps[k.cap].a[q] - capsFrom[k.cap].a[q]) / sub, cb = (caps[k.cap].b[q] - capsFrom[k.cap].b[q]) / sub;
					way[q] -= ca + (cb - ca) * k.t;
				}
			}
			const float vn = mcDot(way, k.n);
			const float still = lim - (std::min)(lim, (std::max)(0.0f, -vn));	// what is more than the way towards the shape only sets the cloth right: it gives no speed
			// friction: against the shape's own way in this substep, no more than the push that stopped it allows (not the setting right)
			if (k.mu > 0.0f) {
				mcMA(way, -vn, k.n, way);
				const float wl = mcLen(way);
				if (wl > 1e-5f) mcMA(mv, -(std::min)(1.0f, k.mu * (lim - still) / wl), way, mv);
			}
			const float il = 1.0f / (std::max)(k.den, 0.3f);	// (a touch next to the attached edge: the one free corner is not thrown for the other two)
			if (g->freedom[k.a] > 0.0f) { mcMA(xa, k.bc[0] * il, mv, xa); mcMA(&X0[(size_t)k.a * 3], k.bc[0] * il * still, k.n, &X0[(size_t)k.a * 3]); }
			if (g->freedom[k.b] > 0.0f) { mcMA(xb, k.bc[1] * il, mv, xb); mcMA(&X0[(size_t)k.b * 3], k.bc[1] * il * still, k.n, &X0[(size_t)k.b * 3]); }
			if (g->freedom[k.c] > 0.0f) { mcMA(xc, k.bc[2] * il, mv, xc); mcMA(&X0[(size_t)k.c * 3], k.bc[2] * il * still, k.n, &X0[(size_t)k.c * 3]); }
		}
		CUHR(6)
		// floor and walls
		for (int w = prm->floor ? -1 : 0; w < nw; w++) {
			const float* pt = w < 0 ? prm->floorPt : prm->wallPt[w], * pn = w < 0 ? prm->floorN : prm->wallN[w];
			for (int p : m.pts) {
				float* x = &in->p[(size_t)p * 3];
				vec3_t r;
				mcSub(x, pt, r);
				const float d = mcDot(r, pn) - MC_FLOOR_GAP;
				if (d >= 0.0f) continue;
				const float push = (std::min)(-d, 2.5f * fig);
				vec3_t way;
				mcSub(x, &X0[(size_t)p * 3], way);
				const float vn = mcDot(way, pn), still = push - (std::min)(push, (std::max)(0.0f, -vn));
				mcMA(way, -vn, pn, way);
				const float wl = mcLen(way);
				mcMA(x, push, pn, x);
				mcMA(&X0[(size_t)p * 3], still, pn, &X0[(size_t)p * 3]);
				if (wl > 1e-5f) mcMA(x, -(std::min)(1.0f, CK.fricFloor * (push - still) / wl), way, x);
			}
		}
		for (int p : m.pts) {
			const size_t i = (size_t)p * 3;
			for (int k = 0; k < 3; k++) V[i + k] = (in->p[i + k] - X0[i + k]) * ih;
		}
		CUHR(7)
	}
	// what the next step needs to know of the sides
	in->capeSide.clear();
	for (const con_t& k : con) {
		in->capeSide.push_back(k.key); in->capeSide.push_back(k.n[0]); in->capeSide.push_back(k.n[1]); in->capeSide.push_back(k.n[2]);
		in->capeSide.push_back((float)k.wrong);
	}
	for (int p : m.pts) {
		const size_t i = (size_t)p * 3;
		for (int k = 0; k < 3; k++) in->prev[i + k] = in->p[i + k] - V[i + k] * hOld;
	}
	// the lining goes with the outer layer
	for (const mcCapeLine_t& l : m.lining) {
		const float* xa = &in->p[(size_t)l.v[0] * 3], * xb = &in->p[(size_t)l.v[1] * 3], * xc = &in->p[(size_t)l.v[2] * 3];
		vec3_t e1, e2, n;
		mcSub(xb, xa, e1); mcSub(xc, xa, e2);
		mcCross(e1, e2, n);
		mcNorm(n);
		const size_t i = (size_t)l.p * 3;
		for (int k = 0; k < 3; k++) {
			const float x = l.bc[0] * xa[k] + l.bc[1] * xb[k] + l.bc[2] * xc[k] + l.h * fig * n[k];
			float v = 0.0f;
			for (int q = 0; q < 3; q++) if (l.lid) v += l.bc[q] * (in->p[(size_t)l.v[q] * 3 + k] - in->prev[(size_t)l.v[q] * 3 + k]) * (1.0f / hOld);
			else v += l.bc[q] * (g->freedom[l.v[q]] > 0.0f ? V[(size_t)l.v[q] * 3 + k] : (pinB[(size_t)l.v[q] * 3 + k] - pinA[(size_t)l.v[q] * 3 + k]) * (1.0f / MC_DT));
			in->p[i + k] = x;
			in->prev[i + k] = x - v * hOld;
		}
	}
}
