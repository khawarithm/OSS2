// Minimap bulat (heading-up) dengan POI + rute kuning terdekat, dan peta penuh (zoom, geser, ketuk untuk GPS)
#include <cstdio>
#include "game.h"

namespace {
const uint32_t ZC[5] = {0x5a5f68, 0x5f8a4e, 0x6b6e75, 0x7a6b48, 0xd9c98a};
const uint32_t PC[P_PASAR + 1] = {0x2ecc71, 0xe74c3c, 0xf1c40f, 0xffffff, 0xff4040, 0xff7a1a, 0xc86bff, 0x8b1a1a, 0x9aa3ad, 0xb97a3a, 0x7bd04a};
const char PL[P_PASAR + 1] = {'W', 'R', 'S', 'H', '+', 'B', 'A', '$', 'L', 'K', 'P'};
const char* const PN[P_PASAR + 1] = {"WARUNG", "RESTO", "SPBU", "RUMAH", "RS", "BENGKEL", "ARENA", "GELAP", "LAPAS", "ANGKRINGAN", "PASAR"};
struct MV { float cx, cy, scale, yaw; bool rot; V3 c;
    V2 to(float wx, float wz) const {
        float rx = wx - c.x, rz = wz - c.z;
        if (!rot) return V2(cx + rx * scale, cy + rz * scale);
        float s = std::sin(yaw), co = std::cos(yaw); return V2(cx + (-rx * co + rz * s) * scale, cy - (rx * s + rz * co) * scale);
    }
};
void col(uint32_t c, float& r, float& g, float& b) { V3 v = hexc(c); r = v.x; g = v.y; b = v.z; }
// Sutherland-Hodgman terhadap segi-N yang mendekati lingkaran
void clipDisc(std::vector<V2>& p, float cx, float cy, float R) {
    const int N = 22; float ap = R * std::cos(PI / N);
    for (int i = 0; i < N && !p.empty(); i++) {
        float a = 2 * PI * i / N, nx = std::cos(a), ny = std::sin(a); std::vector<V2> o;
        for (size_t k = 0; k < p.size(); k++) {
            V2 A = p[k], B = p[(k + 1) % p.size()]; float da = (A.x - cx) * nx + (A.y - cy) * ny - ap, db = (B.x - cx) * nx + (B.y - cy) * ny - ap;
            if (da <= 0) o.push_back(A);
            if ((da < 0 && db > 0) || (da > 0 && db < 0)) { float t = da / (da - db); o.push_back(V2(A.x + (B.x - A.x) * t, A.y + (B.y - A.y) * t)); }
        }
        p.swap(o);
    }
}
void fill(Gfx& g, std::vector<V2> p, bool circ, const MV& v, float R, float r, float gg, float b, float a) {
    if (circ) clipDisc(p, v.cx, v.cy, R);
    for (size_t i = 1; i + 1 < p.size(); i++) g.tri(p[0].x, p[0].y, p[i].x, p[i].y, p[i + 1].x, p[i + 1].y, r, gg, b, a);
}
void quadW(Gfx& g, const MV& v, bool circ, float R, float x0, float z0, float x1, float z1, uint32_t c, float a) {
    float r, gg, b; col(c, r, gg, b); fill(g, {v.to(x0, z0), v.to(x1, z0), v.to(x1, z1), v.to(x0, z1)}, circ, v, R, r, gg, b, a);
}
// segmen dipotong ke lingkaran (analitik)
bool clipSeg(float cx, float cy, float R, V2& a, V2& b) {
    float dx = b.x - a.x, dy = b.y - a.y, fx = a.x - cx, fy = a.y - cy, A = dx * dx + dy * dy, B = 2 * (fx * dx + fy * dy), C = fx * fx + fy * fy - R * R;
    if (A < 1e-6f) return C <= 0; float D = B * B - 4 * A * C; if (D < 0) return false; D = std::sqrt(D); float t0 = (-B - D) / (2 * A), t1 = (-B + D) / (2 * A);
    if (t1 < 0 || t0 > 1) return false; t0 = std::max(0.f, t0); t1 = std::min(1.f, t1); V2 na(a.x + dx * t0, a.y + dy * t0), nb(a.x + dx * t1, a.y + dy * t1); a = na; b = nb; return true;
}
void icon(Gfx& g, float x, float y, float r, char L, uint32_t c, float u) {
    float cr, cg, cb; col(c, cr, cg, cb); g.disc(x, y, r + 1.2f * u, 0, 0, 0, .8f, 16); g.disc(x, y, r, cr, cg, cb, 1, 16);
    float lum = cr * .3f + cg * .6f + cb * .1f; float t = r * 1.15f / 8.f * 2; std::string s(1, L); g.text(x - 3 * t, y - 4 * t, t, s, lum > .6f ? .1f : 1, lum > .6f ? .1f : 1, lum > .6f ? .1f : 1);
}
}

// Rute terdekat di jaringan jalan grid (jalan ada di batas chunk, kelipatan CS): Manhattan dengan satu penyeberangan terbaik
void Game::computeRoute(V3 from, V3 to) {
    route.clear(); auto snap1 = [](float v) { return std::round(v / CS) * CS; };
    auto snap = [&](V3 p, bool& vert) { float sx = snap1(p.x), sz = snap1(p.z); if (std::fabs(p.x - sx) <= std::fabs(p.z - sz)) { vert = true; return V3(sx, 0, p.z); } vert = false; return V3(p.x, 0, sz); };
    bool av, bv; V3 a = snap(from, av), b = snap(to, bv); route.push_back(from); route.push_back(a);
    auto bestLine = [&](float p0, float p1, float lo, float hi) {
        float cand[4] = {snap1(p0), snap1(p1), std::ceil(std::min(p0, p1) / CS) * CS, std::floor(std::max(p0, p1) / CS) * CS}, best = cand[0], bc = 1e18f;
        for (float c : cand) { c = clampf(c, lo, hi); float cost = std::fabs(p0 - c) + std::fabs(p1 - c); if (cost < bc) { bc = cost; best = c; } }
        return best; };
    if (av && bv) { if (std::fabs(a.x - b.x) > .5f) { float zm = bestLine(a.z, b.z, ZN * CS, (ZS + 1) * CS); route.push_back(V3(a.x, 0, zm)); route.push_back(V3(b.x, 0, zm)); } }
    else if (!av && !bv) { if (std::fabs(a.z - b.z) > .5f) { float xm = bestLine(a.x, b.x, -XW * CS, (XW + 1) * CS); route.push_back(V3(xm, 0, a.z)); route.push_back(V3(xm, 0, b.z)); } }
    else if (av) route.push_back(V3(a.x, 0, b.z)); else route.push_back(V3(b.x, 0, a.z));
    route.push_back(b); route.push_back(to);
}

static void drawRouteLine(Game& G, const MV& v, bool circ, float R, float th, float a) {
    float pulse = .75f + .25f * std::sin(G.tAnim * 6);
    for (size_t i = 0; i + 1 < G.route.size(); i++) {
        V2 p = v.to(G.route[i].x, G.route[i].z), q = v.to(G.route[i + 1].x, G.route[i + 1].z); if (circ && !clipSeg(v.cx, v.cy, R, p, q)) continue;
        G.gfx.line(p.x, p.y, q.x, q.y, th + 2, .25f, .18f, 0, a * .8f); G.gfx.line(p.x, p.y, q.x, q.y, th, 1, .86f * pulse + .1f, .05f, a);
    }
}

void Game::drawMinimap() {
    float R = 44 * u, cx = W - R - 8 * u, cy = R + 8 * u; V3 me3 = riding ? D().pos : pos; float scale = (R / (riding ? 150.f : 110.f)) * (1 + std::min(.0f, 0.f));
    MV v{cx, cy, scale, camYaw, true, me3};
    gfx.disc(cx, cy, R + 3 * u, 1, .72f, .1f, .95f, 40); gfx.disc(cx, cy, R + 1.2f * u, .05f, .07f, .1f, 1, 40); gfx.disc(cx, cy, R, .08f, .11f, .15f, 1, 40);
    if (!inArena) {
        float span = R / scale + CS; int c0x = (int)std::floor((me3.x - span) / CS), c1x = (int)std::floor((me3.x + span) / CS), c0z = (int)std::floor((me3.z - span) / CS), c1z = (int)std::floor((me3.z + span) / CS);
        for (int cz = c0z; cz <= c1z; cz++) for (int cxk = c0x; cxk <= c1x; cxk++) {
            if (!inW(cxk, cz)) continue; uint32_t c = isRiver(cxk, cz) ? 0x2a6fb0 : ZC[zoneOf(cxk, cz)]; quadW(gfx, v, true, R, cxk * CS + 3, cz * CS + 3, cxk * CS + CS - 3, cz * CS + CS - 3, c, 1);
        }
        float rw = std::max(10.f * scale, 2.6f * u) / scale;                                    // lebar jalan minimal agar terlihat
        for (int k = c0x; k <= c1x + 1; k++) quadW(gfx, v, true, R, k * CS - rw / 2, std::max(me3.z - span * 1.5f, ZN * CS), k * CS + rw / 2, std::min(me3.z + span * 1.5f, (ZS + 1) * CS), 0x9a9ea6, 1);
        for (int k = c0z; k <= c1z + 1; k++) quadW(gfx, v, true, R, std::max(me3.x - span * 1.5f, -XW * CS), k * CS - rw / 2, std::min(me3.x + span * 1.5f, (XW + 1) * CS), k * CS + rw / 2, 0x9a9ea6, 1);
        if (!route.empty() && (job.on || hasGps)) drawRouteLine(*this, v, true, R, 2.4f * u, 1);
        for (int cz = c0z; cz <= c1z; cz++) for (int cxk = c0x; cxk <= c1x; cxk++) {
            Poi q; if (!poiOfChunk(cxk, cz, q) || !poiMajor(q.type)) continue; V2 p = v.to(q.x, q.z); float dx = p.x - cx, dy = p.y - cy; if (dx * dx + dy * dy < (R - 4.5f * u) * (R - 4.5f * u)) icon(gfx, p.x, p.y, 3.6f * u, PL[q.type], PC[q.type], u);
        }
    }
    // tujuan order / GPS: lingkaran berdenyut; jika di luar minimap -> penanda di tepi
    auto mark = [&](V3 t, float r, float g, float b) {
        V2 p = v.to(t.x, t.z); float dx = p.x - cx, dy = p.y - cy, d = std::sqrt(dx * dx + dy * dy), pu = 1 + .25f * std::sin(tAnim * 6);
        if (d < R - 5 * u) { gfx.disc(p.x, p.y, 5.5f * u * pu, 0, 0, 0, .6f, 20); gfx.disc(p.x, p.y, 4.2f * u * pu, r, g, b, 1, 20); gfx.disc(p.x, p.y, 1.6f * u, 1, 1, 1, 1, 12); }
        else { float k = (R - 4 * u) / d, ex = cx + dx * k, ey = cy + dy * k, a = std::atan2(dy, dx); gfx.tri(ex + std::cos(a) * 5 * u, ey + std::sin(a) * 5 * u, ex + std::cos(a + 2.5f) * 4 * u, ey + std::sin(a + 2.5f) * 4 * u, ex + std::cos(a - 2.5f) * 4 * u, ey + std::sin(a - 2.5f) * 4 * u, r, g, b, 1); }
    };
    if (job.on) mark(job.stage ? job.drop : job.pick, job.stage ? .2f : 1, job.stage ? 1 : .85f, job.stage ? .4f : .05f);
    if (hasGps) mark(gps, .2f, .9f, 1);
    if (copOn) { V2 p = v.to(cop.pos.x, cop.pos.z); float dx = p.x - cx, dy = p.y - cy; if (dx * dx + dy * dy < (R - 3 * u) * (R - 3 * u)) { bool f = ((int)(tAnim * 6)) % 2; gfx.disc(p.x, p.y, 2.6f * u, f ? 1.f : .2f, .2f, f ? .2f : 1.f, 1, 12); } }
    // pemain: panah kuning di tengah (selalu menghadap atas)
    gfx.tri(cx, cy - 6 * u, cx - 4 * u, cy + 4.5f * u, cx + 4 * u, cy + 4.5f * u, 0, 0, 0, 1); gfx.tri(cx, cy - 4.6f * u, cx - 3 * u, cy + 3.2f * u, cx + 3 * u, cy + 3.2f * u, 1, .8f, .1f, 1);
    gfx.ring(cx, cy, R, 1.3f * u, 0, 0, 0, .8f, 40);
    // penunjuk utara (U) berputar mengikuti kamera
    { float a = -camYaw + PI / 2 * 0; float nx = cx + std::sin(-camYaw) * (R - 6 * u) * -1, ny = cy - std::cos(camYaw) * (R - 6 * u) * 0; (void)a; (void)nx; (void)ny;
      V2 n = v.to(me3.x, me3.z - 1000); float dx = n.x - cx, dy = n.y - cy, d = std::sqrt(dx * dx + dy * dy); if (d > 1) { float k = (R - 5.5f * u) / d; gfx.disc(cx + dx * k, cy + dy * k, 4.2f * u, .1f, .12f, .18f, .95f, 14); gfx.text(cx + dx * k - 3 * 1.4f * u, cy + dy * k - 4 * 1.4f * u, 1.4f * u, "U", 1, .6f, .6f); } }
    btnsNext.push_back({BTN_MINIMAP, cx - R, cy - R, 2 * R, 2 * R});
    std::string zn = inArena ? "ARENA" : zoneName(zoneOf((int)std::floor(me3.x / CS), (int)std::floor(me3.z / CS))); float tw = gfx.textW(zn, 1.3f * u);
    gfx.rrect(cx - tw / 2 - 3 * u, cy + R + 4 * u, tw + 6 * u, 10 * u, 3 * u, 0, 0, 0, .55f); gfx.text(cx - tw / 2, cy + R + 6 * u, 1.3f * u, zn, 1, .9f, .5f);
}

// ---------------------------------------------------------------- peta penuh
void Game::panelMap() {
    float topH = 22 * u, botH = 18 * u, mx = 6 * u, my = topH, mw = W - 12 * u, mh = H - topH - botH;
    float base = std::min(mw / ((2 * XW + 1) * CS), mh / ((ZS - ZN + 1) * CS)); float scale = base * mapZoom;
    V3 me3 = riding ? D().pos : pos;
    if (mapFollow && mapZoom > 1.01f) { mapPX = me3.x; mapPZ = me3.z; }
    float wcx = mapZoom <= 1.01f ? 0.5f * CS : mapPX, wcz = mapZoom <= 1.01f ? (ZN + ZS + 1) * .5f * CS : mapPZ;
    MV v{mx + mw / 2, my + mh / 2, scale, 0, false, V3(wcx, 0, wcz)};
    gfx.rect(0, 0, (float)W, (float)H, .03f, .05f, .08f, .94f);
    gfx.text(mx, 6 * u, 2.1f * u, "PETA KOTA", 1, .8f, .2f); gfx.text(mx + 70 * u, 8 * u, 1.3f * u, "GESER = GULIR   KETUK = PASANG GPS   +/- = ZOOM", .7f, .8f, .9f);
    btnsNext.push_back({400, mx, my, mw, mh});
    gfx.clip(mx, my, mw, mh); gfx.rect(mx, my, mw, mh, .1f, .22f, .4f, 1);
    for (int cz = ZN; cz <= ZS; cz++) for (int cxk = -XW; cxk <= XW; cxk++) quadW(gfx, v, false, 0, cxk * CS, cz * CS, cxk * CS + CS, cz * CS + CS, isRiver(cxk, cz) ? 0x2a6fb0 : ZC[zoneOf(cxk, cz)], 1);
    float rw = std::max(10.f * scale, 1.6f * u) / scale;
    for (int k = -XW; k <= XW + 1; k++) quadW(gfx, v, false, 0, k * CS - rw / 2, ZN * CS, k * CS + rw / 2, (ZS + 1) * CS, 0x9a9ea6, 1);
    for (int k = ZN; k <= ZS + 1; k++) quadW(gfx, v, false, 0, -XW * CS, k * CS - rw / 2, (XW + 1) * CS, k * CS + rw / 2, 0x9a9ea6, 1);
    static const char* ZNm[5] = {"KOTA INTI", "PERUMAHAN", "INDUSTRI", "KUMUH", "PANTAI"}; static const V3 ZP[5] = {V3(24, 0, 24), V3(8.5f * CS, 0, 0), V3(-9 * CS, 0, 0), V3(0, 0, 9.5f * CS), V3(0, 0, -6.6f * CS)};
    for (int i = 0; i < 5; i++) { V2 p = v.to(ZP[i].x, ZP[i].z); float ts = 1.6f * u; gfx.text(p.x - gfx.textW(ZNm[i], ts) / 2, p.y - 4 * ts, ts, ZNm[i], 1, 1, 1, .45f); }
    if (!route.empty() && (job.on || hasGps)) drawRouteLine(*this, v, false, 0, 2.6f * u, 1);
    for (int cz = ZN; cz <= ZS; cz++) for (int cxk = -XW; cxk <= XW; cxk++) {
        Poi q; if (!poiOfChunk(cxk, cz, q) || !poiMajor(q.type)) continue; V2 p = v.to(q.x, q.z); icon(gfx, p.x, p.y, (mapZoom > 1.6f ? 4.6f : 3.6f) * u, PL[q.type], PC[q.type], u);
        if (mapZoom > 1.6f) gfx.text(p.x - gfx.textW(PN[q.type], 1.2f * u) / 2, p.y + 5.5f * u, 1.2f * u, PN[q.type], 1, 1, 1);
    }
    auto mk = [&](V3 t, float r, float g, float b) { V2 p = v.to(t.x, t.z); float pu = 1 + .2f * std::sin(tAnim * 6); gfx.disc(p.x, p.y, 6 * u * pu, 0, 0, 0, .6f, 20); gfx.disc(p.x, p.y, 4.6f * u * pu, r, g, b, 1, 20); gfx.disc(p.x, p.y, 1.7f * u, 1, 1, 1, 1, 12); };
    if (job.on) { mk(job.pick, 1, .85f, .05f); mk(job.drop, .2f, 1, .4f); }
    if (hasGps) mk(gps, .2f, .9f, 1); if (copOn) mk(cop.pos, 1, .2f, .2f);
    { V2 p = v.to(me3.x, me3.z); float a = riding ? D().h : face, s = std::sin(a), c = std::cos(a), L = 7 * u;      // panah pemain menghadap arah gerak
      auto P = [&](float fx, float fz) { return V2(p.x + (fx * c + fz * s) * L * -1 * 0 + (fz * s + fx * c) * 0, 0); }; (void)P;
      float fx = s, fy = c; gfx.tri(p.x + fx * L, p.y + fy * L, p.x - fx * L * .6f + fy * L * .6f, p.y - fy * L * .6f - fx * L * .6f, p.x - fx * L * .6f - fy * L * .6f, p.y - fy * L * .6f + fx * L * .6f, 1, .85f, .1f, 1);
      gfx.ring(p.x, p.y, 9 * u + 2 * std::sin(tAnim * 4) * u, 1.2f * u, 1, .85f, .1f, .7f, 24); }
    gfx.unclip();
    float by = H - botH + 2 * u;
    gfx.limit(mx, W - mx); gfx.text(mx, by, 1.2f * u, "W WARUNG  R RESTO  S SPBU  H RUMAH  + RS  B BENGKEL  A ARENA  $ GELAP  L LAPAS  K ANGKRINGAN  P PASAR", .8f, .85f, .9f);
    if (btn(403, W - 160 * u, 3 * u, 22 * u, 16 * u, "+")) mapZoom = std::min(4.f, mapZoom * 1.4f);
    if (btn(404, W - 136 * u, 3 * u, 22 * u, 16 * u, "-")) mapZoom = std::max(1.f, mapZoom / 1.4f);
    if (btn(405, W - 112 * u, 3 * u, 46 * u, 16 * u, "PUSAT")) { mapPX = me3.x; mapPZ = me3.z; mapFollow = true; if (mapZoom < 1.5f) mapZoom = 2; }
    if (btn(401, W - 64 * u, 3 * u, 30 * u, 16 * u, "GPS X")) { hasGps = false; route.clear(); }
    if (btn(402, W - 32 * u, 3 * u, 28 * u, 16 * u, "X")) panel = PN_NONE;
    if (clicked == 400) {
        clicked = -1; float wx = wcx + (tapX - v.cx) / scale, wz = wcz + (tapY - v.cy) / scale;
        wx = clampf(wx, -XW * CS, (XW + 1) * CS); wz = clampf(wz, ZN * CS, (ZS + 1) * CS); gps = V3(wx, 0, wz); hasGps = true; routeT = 0; say("GPS dipasang. Ikuti garis kuning di minimap");
    }
}
