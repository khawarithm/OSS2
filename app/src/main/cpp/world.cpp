#include "world.h"
#include "font.h"

Zone zoneOf(int cx, int cz) {
    if (cx >= 60) return Z_CORE;
    if (cz <= -6) return Z_BEACH;
    if (std::abs(cx) <= 5 && std::abs(cz) <= 5) return Z_CORE;
    if (std::abs(cx) <= 5 && cz > 5) return Z_SLUM;
    if (cx < -5) return Z_IND;
    return Z_RES;
}
const char* zoneName(Zone z) { static const char* n[] = {"KOTA INTI", "PERUMAHAN", "INDUSTRI", "KUMUH", "PANTAI"}; return n[z]; }

static bool customChunk(int cx, int cz) { return (cx == -7 && cz == 1) || (cx == -2 && cz == 8) || (cx == -1 && cz == 0) || (cx == 0 && cz == 1) || (cx == 1 && cz == 9) || (cx == -8 && cz == 3) || (cx == 3 && cz == -1); }
bool isRiver(int cx, int cz) { (void)cx; return !customChunk(cx, cz) && cz > -6 && (((cz % 5) + 5) % 5) == 2 && cx < 60; }
static uint32_t hashc(int cx, int cz) { uint32_t h = (uint32_t)(cx * 73856093) ^ (uint32_t)(cz * 19349663); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h; }

// satu sumber kebenaran untuk jenis titik layanan generik (dipakai pembangun chunk dan peta)
int genericPoiType(int cx, int cz) {
    if (isRiver(cx, cz) || cz <= -6 || customChunk(cx, cz)) return -1;
    uint32_t h = hashc(cx, cz); Zone zn = zoneOf(cx, cz);
    if (h % 9 == 3) return P_SPBU;
    if (h % 6 == 0) return P_WARUNG;
    if (h % 6 == 1 && zn == Z_CORE) return P_RESTO;
    if (h % 11 == 5 || (h % 7 == 2 && (zn == Z_SLUM || zn == Z_RES))) return P_ANGKRINGAN;
    return -1;
}
bool poiOfChunk(int cx, int cz, Poi& out) {
    float ox = cx * CS, oz = cz * CS;
    if (cx == -7 && cz == 1) { out = {P_BENGKEL, ox + 24, oz + 16}; return true; }
    if (cx == -2 && cz == 8) { out = {P_GATE, ox + 24, oz + 12}; return true; }
    if (cx == -1 && cz == 0) { out = {P_HOME, ox + 26, oz + 20}; return true; }
    if (cx == 0 && cz == 1) { out = {P_HOSPITAL, ox + 24, oz + 16}; return true; }
    if (cx == 1 && cz == 9) { out = {P_ARMS, ox + 24, oz + 16}; return true; }
    if (cx == -8 && cz == 3) { out = {P_JAIL, ox + 24, oz + 5.5f}; return true; }
    if (cx == 3 && cz == -1) { out = {P_PASAR, ox + 24, oz + 14}; return true; }
    int t = genericPoiType(cx, cz); if (t < 0) return false;
    out = {t, ox + 24, oz + 20}; return true;
}

// ---------------------------------------------------------------- teks 3D di papan (otomatis muat; tidak mungkin terpotong)
// c = titik tengah teks pada permukaan papan, yaw = arah hadap (0 = menghadap +z, PI = menghadap -z, -PI/2 = menghadap -x, PI/2 = +x)
static void text3(Mesh& m, V3 c, float yaw, float maxW, float maxH, const std::string& s, V3 col) {
    int n = (int)s.size(); if (!n) return;
    float cells = n * 6 - 1, pix = std::min(maxW / cells, maxH / 7.f), tw = cells * pix, th = 7 * pix; M4 base = M4::T(c) * M4::RY(yaw);
    setMat(0);
    for (int i = 0; i < n; i++) {
        const char* const* g = fontGlyph(s[i]); if (!g) continue;
        for (int r = 0; r < 7; r++) {
            int k = 0;
            while (k < 5) {
                if (g[r][k] == '#') { int e = k; while (e < 5 && g[r][e] == '#') e++; float w = (e - k) * pix, x0 = -tw / 2 + (i * 6 + k) * pix + w / 2, y0 = th / 2 - (r + .5f) * pix; pQuadZ(m, base * M4::T({x0, y0, 0}), w * 1.02f, pix * 1.02f, col); k = e; }
                else k++;
            }
        }
    }
}

namespace {
const uint32_t ROADC = 0x2f3136, LOTC[5] = {0x8d8f93, 0x9aa57a, 0x8d8f93, 0x77705f, 0xe8d9a0};
const int LOTM[5] = {MT_PAVE, MT_GRASS, MT_PAVE, MT_DIRT, MT_SAND};
const uint32_t WALLS[8] = {0xd9d4c7, 0xbfc8d2, 0xe8e2d0, 0xc9b79c, 0xa9b4a0, 0xd8c0b0, 0x9fb0c8, 0xe0dcd0};
const uint32_t ACCENT[6] = {0xc0392b, 0x2e8b57, 0x2c6fbb, 0xe0a800, 0x8e44ad, 0xe67e22};
long long key(int cx, int cz) { return ((long long)(cx + 1000) << 20) | (long long)(cz + 1000); }

struct Build {
    Mesh lit, emis, glow, pool; std::vector<Box> bx; std::vector<Poi> poi; float ox = 0, oz = 0;
    void B(V3 c, V3 s, uint32_t col, int mat = 0, float bev = 0) { setMat(mat); M4 t = M4::T({ox + c.x, c.y, oz + c.z}); if (bev > 0) pBoxB(lit, t, s, hexc(col), bev); else pBox(lit, t, s, hexc(col)); setMat(0); }
    void BR(V3 c, V3 s, uint32_t col, int mat, float rx, float ry = 0, float rz = 0) { setMat(mat); pBox(lit, M4::T({ox + c.x, c.y, oz + c.z}) * M4::RY(ry) * M4::RX(rx) * M4::RZ(rz), s, hexc(col)); setMat(0); }
    void E(V3 c, V3 s, uint32_t col) { pBox(emis, M4::T({ox + c.x, c.y, oz + c.z}), s, hexc(col)); }
    void C(float x0, float x1, float z0, float z1) { bx.push_back({ox + x0, ox + x1, oz + z0, oz + z1}); }
    void cyl(float x, float y, float z, float rt, float rb, float h, uint32_t col, int seg = 8, int mat = 0) { setMat(mat); pCyl(lit, M4::T({ox + x, y, oz + z}), rt, rb, h, seg, false, 0, 2 * PI, hexc(col)); setMat(0); }
    void sph(float x, float y, float z, V3 r, uint32_t col, int seg = 6, int mat = 0) { setMat(mat); pSph(lit, M4::T({ox + x, y, oz + z}), r, hexc(col), seg); setMat(0); }
    // papan nama: papan + teks 3D (menyala di malam hari). yaw: arah hadap papan
    void sign(float x, float y, float z, float w, float h, uint32_t col, const std::string& t, float yaw = PI, uint32_t tc = 0xffe9a8) {
        B({x, y, z}, {w, h, .3f}, col, 0, .06f); B({x, y, z}, {w + .5f, h + .5f, .2f}, 0x23262b);
        V3 n(std::sin(yaw), 0, std::cos(yaw));
        text3(lit, V3(ox + x + n.x * .17f, y, oz + z + n.z * .17f), yaw, w * .9f, h * .62f, t, hexc(tc));
        text3(emis, V3(ox + x + n.x * .185f, y, oz + z + n.z * .185f), yaw, w * .9f, h * .62f, t, hexc(tc));
    }
    void tree(float x, float z, float s) {
        cyl(x, s * .9f, z, .25f * s, .3f * s, 1.8f * s, 0x6b4a2b, 6, MT_WOOD);
        sph(x, s * 2.6f, z, {1.3f * s, 1.5f * s, 1.3f * s}, 0x3f7d3a, 5, MT_GRASS); sph(x + .5f * s, s * 3.1f, z - .3f * s, {.9f * s, 1.0f * s, .9f * s}, 0x4f8d44, 5, MT_GRASS);
    }
    void palm(float x, float z, float s) {
        setMat(MT_WOOD); pCyl(lit, M4::T({ox + x + .3f * s, s * 2.2f, oz + z}) * M4::RZ(-.12f), .16f * s, .24f * s, 4.4f * s, 6, false, 0, 2 * PI, hexc(0x8a6a44)); setMat(0);
        for (int k = 0; k < 6; k++) { float a = k * PI / 3; setMat(MT_GRASS); pBox(lit, M4::T({ox + x + .6f * s + std::sin(a) * 1.3f * s, s * 4.5f, oz + z + std::cos(a) * 1.3f * s}) * M4::RY(a) * M4::RX(.45f), {.5f * s, .08f, 2.6f * s}, hexc(0x2f8f3a)); setMat(0); }
    }
    void lamp(float x, float z) {
        cyl(x, 3.5f, z, .12f, .15f, 7, 0x3a3d42, 6, MT_METAL); B({x, 7.1f, z - .35f}, {.25f, .12f, 1.0f}, 0x3a3d42);
        pSph(emis, M4::T({ox + x, 7.0f, oz + z - .7f}), {.4f, .22f, .4f}, hexc(0xffe9a8), 5);
        setMat(0); pDisc(pool, M4::T({ox + x, .19f, oz + z - .7f}) * M4::RX(-PI / 2), 9, hexc(0xffd9a0), .5f, 0, 24);
    }
    void bench(float x, float z, float yaw) {
        M4 t = M4::T({ox + x, 0, oz + z}) * M4::RY(yaw); setMat(MT_WOOD);
        pBox(lit, t * M4::T({0, .5f, 0}), {1.6f, .08f, .45f}, hexc(0x8a5a2b)); pBox(lit, t * M4::T({0, .85f, -.2f}), {1.6f, .4f, .06f}, hexc(0x8a5a2b)); setMat(MT_METAL);
        for (int s = -1; s <= 1; s += 2) { pBox(lit, t * M4::T({s * .7f, .25f, 0}), {.08f, .5f, .4f}, hexc(0x2b2f36)); }
        setMat(0);
        poi.push_back({P_BENCH, ox + x, oz + z});
    }
    void tap(float x, float z) {
        cyl(x, .45f, z, .22f, .28f, .9f, 0x9aa3ad, 8, MT_METAL); cyl(x, .95f, z, .1f, .1f, .2f, 0x3a6ea5, 8); B({x, .75f, z + .3f}, {.08f, .08f, .4f}, 0x6c7580, MT_METAL);
        poi.push_back({P_TAP, ox + x, oz + z});
    }
    void trash(float x, float z) {
        cyl(x, .5f, z, .38f, .32f, 1.0f, 0x2e8b57, 10, MT_METAL); cyl(x, 1.04f, z, .42f, .42f, .1f, 0x1f6a42, 10);
        poi.push_back({P_TRASH, ox + x, oz + z});
    }
    void ground(Zone zn, bool river = false) {
        B({CS / 2, -.1f, CS / 2}, {CS, .2f, CS}, ROADC, MT_ASPHALT);
        if (river) { B({CS / 2, -.08f, CS / 2}, {CS - ROADW, .06f, CS - ROADW}, 0x1e88e5, MT_WATER); C(5, CS - 5, 5, CS - 5);
            // tepi sungai: tanggul batu + pagar pembatas putih-merah agar jelas ini air, bukan jalan
            for (float z : {5.5f, CS - 5.5f}) B({CS / 2, .12f, z}, {CS - ROADW, .3f, 1.0f}, 0x8d8f93, MT_PAVE);
            for (float x : {5.5f, CS - 5.5f}) B({x, .12f, CS / 2}, {1.0f, .3f, CS - ROADW}, 0x8d8f93, MT_PAVE);
            for (float z : {5.05f, CS - 5.05f}) { B({CS / 2, .95f, z}, {CS - ROADW, .09f, .09f}, 0xf2f2f2, MT_METAL); B({CS / 2, .6f, z}, {CS - ROADW, .07f, .07f}, 0xd62828, MT_METAL); for (float x = 6; x < CS - 5; x += 4) B({x, .5f, z}, {.12f, 1.0f, .12f}, 0x3a3d42, MT_METAL); }
            for (float x : {5.05f, CS - 5.05f}) { B({x, .95f, CS / 2}, {.09f, .09f, CS - ROADW}, 0xf2f2f2, MT_METAL); B({x, .6f, CS / 2}, {.07f, .07f, CS - ROADW}, 0xd62828, MT_METAL); for (float z = 6; z < CS - 5; z += 4) B({x, .5f, z}, {.12f, 1.0f, .12f}, 0x3a3d42, MT_METAL); } }
        else { B({CS / 2, .03f, CS / 2}, {CS - ROADW, .06f, CS - ROADW}, LOTC[zn], LOTM[zn]);
            float s = CS - ROADW; uint32_t sc = zn == Z_BEACH ? 0xd8ccA0 : zn == Z_SLUM ? 0x8f8a7c : 0xb8babd;
            B({CS / 2, .08f, 5.75f}, {s, .16f, 1.5f}, sc, MT_PAVE); B({CS / 2, .08f, CS - 5.75f}, {s, .16f, 1.5f}, sc, MT_PAVE);
            B({5.75f, .08f, CS / 2}, {1.5f, .16f, s - 3}, sc, MT_PAVE); B({CS - 5.75f, .08f, CS / 2}, {1.5f, .16f, s - 3}, sc, MT_PAVE); }
        for (float t = 0; t < CS; t += 12) { B({0, .02f, t + 3}, {.3f, .05f, 3}, 0xf2f2f2); B({t + 3, .02f, 0}, {3, .05f, .3f}, 0xf2f2f2); }
        for (int k = 0; k < 6; k++) { B({.8f + k * .9f, .022f, 4.4f}, {.5f, .05f, 2.2f}, 0xf2f2f2); B({4.4f, .022f, .8f + k * .9f}, {2.2f, .05f, .5f}, 0xf2f2f2); }   // zebra cross di sudut
    }
    // ---------------- bangunan kota
    void clampRect(float x, float z, float& w, float& d, bool avoid) {
        w = std::min(w, std::min(2 * (x - 6.5f), 2 * (41.5f - x))); d = std::min(d, std::min(2 * (z - 6.5f), 2 * (41.5f - z)));
        if (avoid) { if (x < 24) w = std::min(w, 2 * (17.5f - x)); else w = std::min(w, 2 * (x - 30.5f)); }
        w = std::max(w, 6.f); d = std::max(d, 6.f);
    }
    void tower(float x, float z, float w, float d, float h, uint32_t col, Rng& r) {
        B({x, .5f, z}, {w + .8f, 1, d + .8f}, 0x55585e, MT_PAVE); B({x, h / 2, z}, {w, h, d}, col, MT_FACADE, .25f); C(x - w / 2 - .4f, x + w / 2 + .4f, z - d / 2 - .4f, z + d / 2 + .4f);
        B({x, h + .35f, z}, {w + .5f, .7f, d + .5f}, 0x4a4d52, MT_PAVE);
        if (h > 30) { B({x, h + .7f + 1.6f, z}, {w * .62f, 3.2f, d * .62f}, col, MT_FACADE, .2f); cyl(x, h + 8.f, z, .08f, .12f, 8, 0xc8ccd2, 6, MT_METAL); pSph(emis, M4::T({ox + x, h + 12.2f, oz + z}), {.22f, .22f, .22f}, hexc(0xff3030), 5); }
        for (int k = 0; k < 2; k++) B({x + r.range(-w * .3f, w * .3f), h + 1.2f, z + r.range(-d * .3f, d * .3f)}, {1.6f, .9f, 1.2f}, 0x9aa3ad, MT_METAL, .1f);
        cyl(x + w * .3f, h + 2.0f, z - d * .25f, 1.0f, 1.0f, 2.4f, 0x7a6a58, 8, MT_METAL);                                   // tandon air
        uint32_t ac = ACCENT[r.irange(0, 5)];
        for (float s : {-1.f, 1.f}) { float zf = z + s * (d / 2 + .1f);
            B({x, 1.3f, zf}, {w * .8f, 2.5f, .2f}, 0x1b2c38, 0, .05f); B({x, 3.15f, z + s * (d / 2 + .7f)}, {w * .82f, .2f, 1.5f}, ac, MT_PLASTER); }
    }
    void house(float x, float z, float w, float d, float h, uint32_t col, Rng& r) {
        B({x, h / 2, z}, {w, h, d}, col, MT_FACADE, .2f); C(x - w / 2, x + w / 2, z - d / 2, z + d / 2);
        setMat(MT_ROOF); pCyl(lit, M4::T({ox + x, h + 1.3f, oz + z}) * M4::RY(PI / 4), 0, std::max(w, d) * .82f, 2.6f, 4, false, 0, 2 * PI, hexc(0x9a4a38)); setMat(0);
        B({x + w * .18f, 1.1f, z - d / 2 - .07f}, {1.2f, 2.2f, .14f}, 0x6b4a2b, MT_WOOD); B({x, .16f, z - d / 2 - 1.0f}, {w * .5f, .32f, 2}, 0xb9b4a8, MT_PAVE);
        if (r.next() < .5f) B({x - w * .28f, h + 2.4f, z + d * .1f}, {.8f, 2.2f, .8f}, 0x8a3b2e, MT_BRICK);
    }
    void warehouse(float x, float z, float w, float d, float h, Rng& r) {
        B({x, h / 2, z}, {w, h, d}, 0xa9adb3, MT_METAL, .1f); C(x - w / 2, x + w / 2, z - d / 2, z + d / 2);
        B({x, h + .3f, z}, {w + .4f, .6f, d + .4f}, 0x4a4d52, MT_METAL); B({x, 2.0f, z - d / 2 - .08f}, {4.6f, 4, .16f}, 0x4a5560, MT_METAL);
        E({x, h - 2.2f, z - d / 2 - .03f}, {w * .7f, .8f, .05f}, 0xf0d890);
        float cx = x + w * .35f; cyl(cx, h + 4.5f, z, .9f, 1.1f, 8, 0xb8b0a8, 10, MT_BRICK); for (int k = 0; k < 3; k++) cyl(cx, h + 2.2f + k * 3.0f, z, .93f, 1.13f, .7f, k % 2 ? 0xffffff : 0xd62828, 10);
        if (r.next() < .6f) B({x - w * .2f, h + 1.2f, z}, {w * .5f, 1.6f, .5f}, 0x6c7580, MT_METAL);
    }
    void shack(float x, float z, float w, float d, float h, uint32_t col, Rng& r) {
        int mat = r.next() < .5f ? MT_WOOD : MT_METAL; B({x, h / 2, z}, {w, h, d}, col, mat); C(x - w / 2, x + w / 2, z - d / 2, z + d / 2);
        BR({x, h + .25f, z}, {w + .9f, .22f, d + .9f}, r.next() < .5f ? 0x8a5a3a : 0x7d8590, MT_METAL, r.range(-.12f, .12f), 0, r.range(-.1f, .1f));
        if (r.next() < .5f) B({x + w * .15f, h + .5f, z - d * .1f}, {w * .5f, .08f, d * .6f}, 0x2c6fbb, MT_PLASTER);
        B({x - w * .2f, 1.0f, z - d / 2 - .06f}, {1.0f, 2.0f, .12f}, 0x5a3b22, MT_WOOD);
        if (r.next() < .4f) { sph(x + w * .3f, h + 1.0f, z + d * .2f, {.55f, .22f, .55f}, 0xdfe3e8, 6, MT_METAL); }
        { float cz2 = z + r.range(-d, d) * .3f; B({x + w / 2 + .5f, .35f, cz2}, {.9f, .7f, .9f}, 0x8a6a44, MT_WOOD); C(x + w / 2 + .05f, x + w / 2 + .95f, cz2 - .45f, cz2 + .45f); }
    }
};

void genericLots(Build& b, int cx, int cz, Zone zn, bool hasPoi) {
    Rng r(hashc(cx, cz)); const float lx[2] = {hasPoi ? 12.f : 14.f, hasPoi ? 36.f : 34.f}, lz[2] = {14.f, 34.f}, jit = hasPoi ? .6f : 1.5f;
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
        float x = lx[i] + r.range(-jit, jit), z = lz[j] + r.range(-1.5f, 1.5f); uint32_t col = WALLS[r.irange(0, 7)];
        float w, d, h;
        switch (zn) {
        case Z_CORE: w = r.range(13, 16); d = r.range(13, 16); h = r.range(14, 48); b.clampRect(x, z, w, d, hasPoi); b.tower(x, z, w, d, h, col, r); break;
        case Z_RES: if (r.next() < .8f) { w = r.range(9, 13); d = r.range(9, 13); h = r.range(4, 7); b.clampRect(x, z, w, d, hasPoi); b.house(x, z, w, d, h, col, r); } else b.tree(x, z, 1.4f); break;
        case Z_IND: w = r.range(14, 16); d = r.range(14, 16); h = r.range(6, 10); b.clampRect(x, z, w, d, hasPoi); b.warehouse(x, z, w, d, h, r); break;
        case Z_SLUM: w = r.range(8, 12); d = r.range(8, 12); h = r.range(3.2f, 6); b.clampRect(x, z, w, d, hasPoi); { static const uint32_t SC[5] = {0xa9825a, 0x8a8f94, 0xb35a3c, 0x6f8a7a, 0xc9b79c}; b.shack(x, z, w, d, h, SC[r.irange(0, 4)], r); } break;
        case Z_BEACH: if (r.next() < .5f) b.palm(x, z, 1.5f); else { b.cyl(x, 1.4f, z, .08f, .08f, 2.8f, 0xeeeeee, 5); setMat(MT_PLASTER); pCyl(b.lit, M4::T({b.ox + x, 2.9f, b.oz + z}), .2f, 2.2f, .7f, 8, false, 0, 2 * PI, hexc(r.next() < .5f ? 0xe74c3c : 0x3498db)); setMat(0); b.B({x + 1.8f, .3f, z + .6f}, {.8f, .25f, 1.9f}, 0xf2f2f2, MT_PLASTER, .06f); } break;
        }
    }
    for (int k = 0; k < 2; k++) { float tx = r.range(8, 40), tz = r.range(8, 40); if (!(tx > 18 && tx < 30 && tz > 18 && tz < 30)) { if (zn == Z_BEACH) b.palm(tx, tz, r.range(.9f, 1.2f)); else b.tree(tx, tz, r.range(.8f, 1.3f)); } }
    b.lamp(7, 7); b.lamp(41, 41);
    uint32_t h = hashc(cx, cz);                                         // perabot jalan: bangku, keran umum, tempat sampah
    if (h % 3 != 1) b.bench(12 + (float)((h >> 4) % 20), 5.8f, 0);
    if (h % 4 == 0) b.tap(5.6f, 14 + (float)((h >> 6) % 20));
    if (h % 3 == 2) b.trash(42.4f, 10 + (float)((h >> 8) % 24));
}

// ---- titik layanan generik: tiap jenis punya bentuk khas
void servicePoint(Build& b, int type, float px, float pz, Rng& r) {
    if (type == P_SPBU) {
        b.B({px, 5.2f, pz}, {13, .5f, 9}, 0xe0a800, MT_METAL, .1f); b.B({px, 5.55f, pz - 4.55f}, {13, .3f, .15f}, 0xd62828);
        for (float x : {-5.2f, 5.2f}) { b.B({px + x, 2.6f, pz - 3.5f}, {.5f, 5.2f, .5f}, 0xe8e8e8, MT_METAL); b.C(px + x - .3f, px + x + .3f, pz - 3.8f, pz - 3.2f); }
        for (float x : {-2.2f, 2.2f}) { b.B({px + x, .9f, pz}, {1.0f, 1.8f, .6f}, 0xd62828, MT_METAL, .08f); b.E({px + x, 1.35f, pz - .32f}, {.6f, .35f, .03f}, 0x8dffb0); b.C(px + x - .6f, px + x + .6f, pz - .5f, pz + .5f); }
        b.B({px, 1.6f, pz + 5.5f}, {8, 3.2f, 3.6f}, 0xf2f2f2, MT_FACADE, .15f); b.C(px - 4, px + 4, pz + 3.7f, pz + 7.3f);
        b.sign(px, 6.4f, pz - 4.7f, 7.5f, 1.5f, 0xd62828, "SPBU 24 JAM", PI, 0xffffff);
        b.poi.push_back({P_SPBU, b.ox + px, b.oz + pz - 7});
    } else if (type == P_RESTO) {
        b.B({px, 2.2f, pz}, {10, 4.4f, 6}, 0xc0392b, MT_PLASTER, .2f); b.C(px - 5, px + 5, pz - 3, pz + 3);
        b.B({px, 1.5f, pz - 3.05f}, {8, 2.6f, .12f}, 0x1b2c38); b.B({px, 3.3f, pz - 3.7f}, {9.4f, .2f, 1.8f}, 0xf2e6c8, MT_PLASTER);
        for (int k = 0; k < 8; k++) b.B({px - 4.2f + k * 1.2f, 3.4f, pz - 3.75f}, {.6f, .04f, 1.8f}, 0xc0392b);        // awning belang
        b.B({px, 4.7f, pz}, {10.6f, .5f, 6.6f}, 0x4a2a22, MT_ROOF);
        for (float x : {-3.f, 0.f, 3.f}) { b.cyl(px + x, .45f, pz - 5.3f, .45f, .45f, .1f, 0xf2f2f2, 10); b.cyl(px + x, .2f, pz - 5.3f, .08f, .08f, .4f, 0x3a3d42, 6); }   // meja luar
        b.sign(px, 6.0f, pz - 3.1f, 8, 1.6f, 0x7a1f16, "RESTO", PI, 0xfff2c0);
        b.poi.push_back({P_RESTO, b.ox + px, b.oz + pz - 4});
    } else if (type == P_ANGKRINGAN) {
        b.B({px, .55f, pz}, {4.4f, 1.1f, 1.5f}, 0x8a5a2b, MT_WOOD, .08f); b.C(px - 2.2f, px + 2.2f, pz - .75f, pz + .75f);
        b.BR({px, 2.7f, pz - .3f}, {5.2f, .12f, 3.0f}, r.next() < .5f ? 0x2c6fbb : 0xd62828, MT_PLASTER, -.14f);
        for (float x : {-2.4f, 2.4f}) b.B({px + x, 1.35f, pz - 1.1f}, {.1f, 2.7f, .1f}, 0x5a3b22, MT_WOOD);
        for (int k = 0; k < 3; k++) { b.sph(px - 1.4f + k * 1.4f, 1.3f, pz - .1f, {.32f, .26f, .32f}, 0xb0b5bb, 6, MT_METAL); }                // teko & wadah
        pSph(b.emis, M4::T({b.ox + px, 2.3f, b.oz + pz - 1.2f}), {.2f, .26f, .2f}, hexc(0xffb74d), 6); pDisc(b.pool, M4::T({b.ox + px, .16f, b.oz + pz - 1.2f}) * M4::RX(-PI / 2), 4.2f, hexc(0xffb060), .55f, 0, 20);
        b.B({px, .3f, pz - 2.2f}, {3.6f, .5f, .7f}, 0x6b4a2b, MT_WOOD); b.B({px, .3f, pz + 1.6f}, {3.6f, .5f, .7f}, 0x6b4a2b, MT_WOOD);   // bangku lesehan
        b.sign(px, 3.5f, pz - 1.3f, 4.6f, .9f, 0x5a3b22, "ANGKRINGAN", PI, 0xffe9a8);
        b.poi.push_back({P_ANGKRINGAN, b.ox + px, b.oz + pz - 3.6f});
    } else {   // warung
        b.B({px, 1.6f, pz}, {7, 3.2f, 5}, 0x2e8b57, MT_PLASTER, .15f); b.C(px - 3.5f, px + 3.5f, pz - 2.5f, pz + 2.5f);
        b.BR({px, 3.4f, pz}, {7.6f, .22f, 5.6f}, 0x8a5a3a, MT_ROOF, 0); b.B({px, 1.2f, pz - 2.55f}, {5, 1.2f, .12f}, 0x5a3b22, MT_WOOD); b.B({px - 1.2f, .55f, pz - 3.1f}, {2.4f, 1.1f, .8f}, 0x8a5a2b, MT_WOOD);
        for (int k = 0; k < 7; k++) b.B({px - 3.0f + k * 1.0f, 2.9f, pz - 3.0f}, {.5f, .05f, 1.2f}, k % 2 ? 0xffffff : 0xd62828);               // tenda belang
        b.sign(px, 3.9f, pz - 2.6f, 6, 1.2f, 0x14202b, "WARUNG");
        b.poi.push_back({P_WARUNG, b.ox + px, b.oz + pz - 4});
    }
}
}

void World::init(Gfx* g) {
    gfx = g; Mesh s; setMat(MT_WATER); pBox(s, M4::T({0, .02f, ZN * CS - 1500 + 14}), {6000, .06f, 3000}, hexc(0x1e88e5)); setMat(0); g->upload(sea, s);
    Mesh gr; setMat(MT_GRASS); pBox(gr, M4::T({0, -.5f, 0}), {9000, .2f, 9000}, hexc(0x4a6a40)); setMat(0); g->upload(ground, gr);
}
void World::reset() { for (auto& kv : ch) { gfx->release(kv.second.lit); gfx->release(kv.second.emis); gfx->release(kv.second.glow); gfx->release(kv.second.pool); } ch.clear(); }

static void buildCustom(Build& b, int cx, int cz, Zone zn) {
    if (cx == -7 && cz == 1) {                      // BENGKEL MAMAT RACING (industri)
        b.B({24, 3.5f, 32}, {28, 7, 20}, 0xe9e9ee, MT_PLASTER, .2f); b.C(10, 38, 22, 42); b.B({24, 7.2f, 32}, {28.6f, .4f, 20.6f}, 0x3a3d42, MT_METAL);
        b.B({24, 5.9f, 21.8f}, {28, .9f, .3f}, 0xd62828); b.E({24, 5.35f, 21.7f}, {28, .1f, .1f}, 0xff3b3b);
        b.B({24, 2.2f, 21.9f}, {11, 4.4f, .2f}, 0x2b2f36, MT_METAL); for (float y = .6f; y < 4.2f; y += .5f) b.B({24, y, 21.78f}, {11, .08f, .1f}, 0x3a3f47);
        b.B({13, 2.0f, 21.9f}, {3.2f, 3.2f, .15f}, 0x1b2c38); b.B({35, 2.0f, 21.9f}, {3.2f, 3.2f, .15f}, 0x1b2c38);
        b.sign(24, 9.2f, 21.7f, 17, 4.6f, 0x14202b, "BENGKEL MAMAT RACING", PI, 0xffd24d);
        for (int i = 0; i < 4; i++) { float x = i < 2 ? 8.f : 40.f, z = i < 2 ? 14.f + i * 4 : 20.f + (i - 2) * 4; for (int k = 0; k < 4; k++) b.cyl(x, .3f + k * .36f, z, .5f, .5f, .34f, 0x15161a, 10); b.C(x - .5f, x + .5f, z - .5f, z + .5f); }
        b.B({38, .25f, 11}, {9, .3f, 6}, 0x2b2f36, MT_ASPHALT);
        b.poi.push_back({P_BENGKEL, b.ox + 24, b.oz + 16});
    } else if (cx == -2 && cz == 8) {              // GERBANG ARENA DRAG METRO (kumuh)
        for (float x : {15.f, 33.f}) { b.B({x, 4, 14}, {2, 8, 2}, 0x2b2f36, MT_METAL, .1f); b.C(x - 1, x + 1, 13, 15); }
        b.B({24, 8.6f, 14}, {20, 2.2f, 2.2f}, 0x14202b, MT_METAL, .1f); b.E({24, 7.4f, 12.85f}, {20, .1f, .1f}, 0xc86bff);
        b.sign(24, 8.6f, 12.8f, 17, 2.0f, 0x14202b, "ARENA DRAG METRO", PI, 0xc9a0ff);
        pBox(b.glow, M4::T({b.ox + 24, 3.6f, b.oz + 14}), {16, 7, .1f}, hexc(0x3aa0ff), .38f);
        b.B({24, 3, 31}, {34, 6, 1.2f}, 0x3a3d42, MT_BRICK); b.C(7, 41, 30.4f, 31.6f);
        b.sign(24, 4.6f, 30.3f, 20, 1.5f, 0xd62828, "JUARA 1 $1000  2 $300  3 $150", PI, 0xffffff);
        for (int i = 0; i < 12; i++) b.B({8.5f + i * 2.5f, 5.7f, 30.3f}, {1.25f, .6f, .1f}, i % 2 ? 0xffffff : 0x111111);
        for (float x : {9.f, 39.f}) for (float z : {12.f, 17.f}) { for (int k = 0; k < 4; k++) b.cyl(x, .3f + k * .36f, z, .55f, .55f, .34f, k % 2 ? 0xe8e8e8 : 0x15161a, 10); b.C(x - .55f, x + .55f, z - .55f, z + .55f); }
        b.poi.push_back({P_GATE, b.ox + 24, b.oz + 12});
    } else if (cx == -1 && cz == 0) {              // RUMAH PEMAIN
        b.B({26, 2.5f, 30}, {16, 5, 12}, 0xe6d9b8, MT_FACADE, .2f); b.C(18, 34, 24, 36);
        setMat(MT_ROOF); pCyl(b.lit, M4::T({b.ox + 26, 6.2f, b.oz + 30}) * M4::RY(PI / 4), 0, 12, 2.6f, 4, false, 0, 2 * PI, hexc(0x8a3b2e)); setMat(0);
        b.B({26, 1.1f, 23.9f}, {2, 2.2f, .2f}, 0x6b4a2b, MT_WOOD); b.B({26, .15f, 22.6f}, {6, .3f, 2.4f}, 0xb9b4a8, MT_PAVE);
        b.sign(26, 6.9f, 23.8f, 8, 1.4f, 0x14202b, "RUMAH", PI, 0xfff2c0);
        b.B({13, .6f, 30}, {.2f, 1.2f, 10}, 0xcfc8b8, MT_BRICK); b.tree(14, 36, 1.2f);
        b.poi.push_back({P_HOME, b.ox + 26, b.oz + 20});
    } else if (cx == 1 && cz == 9) {               // PENJUAL GELAP (kumuh)
        b.B({24, 3, 30}, {18, 6, 10}, 0x2a2d33, MT_BRICK, .15f); b.C(15, 33, 25, 35); b.B({24, 6.2f, 30}, {18.6f, .4f, 10.6f}, 0x111418, MT_METAL);
        b.sign(24, 7.4f, 24.8f, 12, 1.6f, 0x8b1a1a, "PENJUAL GELAP", PI, 0xffd0d0); b.E({24, 5, 24.9f}, {10, .1f, .1f}, 0xff3b3b);
        b.B({24, 1.5f, 24.85f}, {2, 3, .12f}, 0x111418, MT_METAL);
        b.poi.push_back({P_ARMS, b.ox + 24, b.oz + 16});
    } else if (cx == -8 && cz == 3) {              // LAPAS KOTA (industri): halaman tertutup tembok
        const float W[4][4] = {{8, 40, 8, 9}, {39, 40, 8, 40}, {8, 40, 39, 40}, {8, 9, 8, 40}};
        for (auto& w : W) { b.B({(w[0] + w[1]) / 2, 2.5f, (w[2] + w[3]) / 2}, {w[1] - w[0], 5, w[3] - w[2]}, 0x8d8f93, MT_PAVE); b.C(w[0], w[1], w[2], w[3]); }
        for (float x : {8.f, 40.f}) for (float z : {8.f, 40.f}) { b.B({x, 4, z}, {2.4f, 8, 2.4f}, 0x6b6e75, MT_PAVE, .1f); b.B({x, 8.5f, z}, {3, 1.2f, 3}, 0x2b2f36, MT_METAL); }
        b.B({24, 3, 32}, {14, 6, 7}, 0x6b6e75, MT_BRICK, .15f); b.C(17, 31, 28.5f, 35.5f); b.sign(24, 7.0f, 28.3f, 10, 1.5f, 0x14202b, "LAPAS KOTA", PI, 0xe0e4ea);
        for (int k = 0; k < 5; k++) b.B({19.5f + k * 2.2f, 3.2f, 28.4f}, {.12f, 2.0f, .1f}, 0x2b2f36);
        b.poi.push_back({P_JAIL, b.ox + 24, b.oz + 5.5f});
    } else if (cx == 0 && cz == 1) {               // RUMAH SAKIT
        b.B({24, 6, 30}, {26, 12, 16}, 0xf2f4f6, MT_FACADE, .25f); b.C(11, 37, 22, 38); b.B({24, 12.1f, 30}, {26.6f, .4f, 16.6f}, 0xd62828, MT_PLASTER);
        b.sign(24, 14.0f, 21.7f, 12, 2.6f, 0xd62828, "RUMAH SAKIT", PI, 0xffffff); b.B({24, 1.5f, 21.9f}, {5, 3, .2f}, 0x1b2c38);
        b.B({24, 8.5f, 21.7f}, {.8f, 3, .3f}, 0xd62828); b.B({24, 8.5f, 21.7f}, {3, .8f, .3f}, 0xd62828);
        b.poi.push_back({P_HOSPITAL, b.ox + 24, b.oz + 16});
    } else if (cx == 3 && cz == -1) {              // PASAR RAYA: los luas dengan lapak berwarna
        Rng r(4711);
        b.B({24, 5.6f, 8.2f}, {30, .5f, 1.0f}, 0x8a5a2b, MT_WOOD); for (float x : {9.f, 39.f}) { b.B({x, 2.8f, 8.2f}, {1, 5.6f, 1}, 0x5a3b22, MT_WOOD); b.C(x - .5f, x + .5f, 7.7f, 8.7f); }
        b.sign(24, 7.4f, 8.2f, 20, 2.6f, 0x2e5d2e, "PASAR RAYA", PI, 0xfff2c0);
        for (int row = 0; row < 3; row++) for (int k = 0; k < 5; k++) {
            float x = 10.5f + k * 6.8f, z = 17 + row * 9.f; uint32_t ac = ACCENT[(row * 5 + k) % 6];
            b.B({x, .55f, z}, {4.4f, 1.1f, 1.8f}, 0x8a5a2b, MT_WOOD, .06f); b.C(x - 2.2f, x + 2.2f, z - .9f, z + .9f);
            b.BR({x, 3.1f, z - .5f}, {5.2f, .14f, 3.4f}, ac, MT_PLASTER, -.16f);
            for (float s : {-2.4f, 2.4f}) b.B({x + s, 1.5f, z - 1.8f}, {.1f, 3.0f, .1f}, 0x5a3b22, MT_WOOD);
            for (int q = 0; q < 6; q++) b.sph(x - 1.6f + q * .65f, 1.25f, z + r.range(-.4f, .4f), {.26f, .2f, .26f}, ACCENT[r.irange(0, 5)], 5);          // dagangan: buah & sayur
            b.B({x + 2.8f, .3f, z + 1.4f}, {.8f, .6f, .8f}, 0x9b7a4c, MT_WOOD);
        }
        b.lamp(8, 12); b.lamp(40, 12);
        b.poi.push_back({P_PASAR, b.ox + 24, b.oz + 14});
    }
    (void)zn;
}

void World::update(V3 c, int maxBuild) {
    int pcx = (int)std::floor(c.x / CS), pcz = (int)std::floor(c.z / CS), built = 0;
    if (!arena::inside(c.x)) {
        for (int r = 0; r <= 2 && built < maxBuild; r++) for (int dx = -r; dx <= r && built < maxBuild; dx++) for (int dz = -r; dz <= r && built < maxBuild; dz++) {
            if (std::max(std::abs(dx), std::abs(dz)) != r) continue;
            int cx = pcx + dx, cz = pcz + dz; if (!inW(cx, cz) || ch.count(key(cx, cz))) continue;
            Build b; b.ox = cx * CS; b.oz = cz * CS; Zone zn = zoneOf(cx, cz); bool rv = isRiver(cx, cz); b.ground(zn, rv);
            if (rv) { b.lamp(7, 7); b.lamp(41, 41); }
            else if (customChunk(cx, cz)) { buildCustom(b, cx, cz, zn); if (!(cx == 3 && cz == -1)) {} }
            else {
                int t = genericPoiType(cx, cz); genericLots(b, cx, cz, zn, t >= 0);
                if (t >= 0) { Rng r(hashc(cx, cz) ^ 0x51ed); servicePoint(b, t, 24, t == P_SPBU ? 22.f : 24.f, r); }
            }
            { extern void buildEggs(int, int, float, float, Mesh&, Mesh&); buildEggs(cx, cz, b.ox, b.oz, b.lit, b.emis); }
            Chunk& k = ch[key(cx, cz)]; k.cx = cx; k.cz = cz; k.bx = b.bx; k.poi = b.poi; k.lb.clear();
            gfx->upload(k.lit, b.lit); gfx->upload(k.emis, b.emis); gfx->upload(k.glow, b.glow); gfx->upload(k.pool, b.pool); built++;
        }
    }
    for (auto it = ch.begin(); it != ch.end();) {
        if (std::max(std::abs(it->second.cx - pcx), std::abs(it->second.cz - pcz)) > 3) { gfx->release(it->second.lit); gfx->release(it->second.emis); gfx->release(it->second.glow); gfx->release(it->second.pool); it = ch.erase(it); } else ++it;
    }
}

void World::draw(V3 eye, float night, int lamps) {
    M4 I; gfx->setStatic(true); gfx->draw(ground, I); gfx->draw(sea, I);
    for (auto& kv : ch) { gfx->draw(kv.second.lit, I); if (night > .25f) gfx->draw(kv.second.emis, I, 1); gfx->draw(kv.second.glow, I, 1, true); if (night > .1f) gfx->draw(kv.second.pool, I, 1, true, std::min(1.f, night) * .55f); }
    if (arenaBuilt && arena::inside(eye.x)) {
        gfx->draw(aStatic, I); gfx->draw(aEmis, I, 1); gfx->draw(aGlow, I, 1, true);
        for (int i = 0; i < 4; i++) gfx->draw((lamps <= 3 ? i < lamps : i == 3) ? lampOn[i] : lampOff[i], I, 1);
    }
    gfx->setStatic(false);
}

bool World::push(V3& p, float r) {
    bool hit = false; V3 start = p;
    auto test = [&](const Box& b) {
        float nx = clampf(p.x, b.x0, b.x1), nz = clampf(p.z, b.z0, b.z1), dx = p.x - nx, dz = p.z - nz, d2 = dx * dx + dz * dz;
        if (d2 >= r * r) return;
        hit = true;
        if (d2 > 1e-8f) { float d = std::sqrt(d2), k = (r - d) / d; p.x += dx * k; p.z += dz * k; }
        else { float l = p.x - b.x0, rr = b.x1 - p.x, t = p.z - b.z0, bt = b.z1 - p.z, m = std::min(std::min(l, rr), std::min(t, bt));
               if (m == l) p.x = b.x0 - r; else if (m == rr) p.x = b.x1 + r; else if (m == t) p.z = b.z0 - r; else p.z = b.z1 + r; }
    };
    if (arena::inside(p.x)) { for (auto& b : aBx) test(b); }
    else {
        int pcx = (int)std::floor(p.x / CS), pcz = (int)std::floor(p.z / CS);
        for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) { auto it = ch.find(key(pcx + dx, pcz + dz)); if (it != ch.end()) for (auto& b : it->second.bx) test(b); }
    }
    V3 d = p - start; d.y = 0; lastN = hit && d.len() > 1e-6f ? d.norm() : V3(0, 0, 0);
    return hit;
}
bool World::poiNear(V3 p, float r, Poi& out) const {
    float best = 1e18f; bool f = false;
    for (auto& kv : ch) for (auto& q : kv.second.poi) { float dx = q.x - p.x, dz = q.z - p.z, d = dx * dx + dz * dz, lim = std::min(r, poiRadius(q.type)); if (d < lim * lim && d < best) { best = d; out = q; f = true; } }
    return f;
}
void World::labelsNear(V3 p, float r, std::vector<Label>& out) const { (void)p; (void)r; (void)out; }   // papan kini bertulisan 3D di dunia, tidak ada lagi label layar yang bisa terpotong

void World::buildArena() {
    if (arenaBuilt) return;
    using namespace arena;
    arenaBuilt = true;
    Mesh st, em, gl; auto B = [&](float x, float y, float z, float a, float b, float c, uint32_t col, int mat = 0) { setMat(mat); pBox(st, M4::T({x, y, z}), {a, b, c}, hexc(col)); setMat(0); };
    auto E = [&](float x, float y, float z, float a, float b, float c, uint32_t col) { pBox(em, M4::T({x, y, z}), {a, b, c}, hexc(col)); };
    auto wall = [&](float x0, float x1, float z0, float z1, float h, uint32_t col, int mat = MT_PAVE) { B((x0 + x1) / 2, h / 2, (z0 + z1) / 2, x1 - x0, h, z1 - z0, col, mat); aBx.push_back({x0, x1, z0, z1}); };
    auto sign2 = [&](V3 c, float w, float h, float yaw, uint32_t bc, const std::string& t, uint32_t tc) {      // papan dua sisi
        B(c.x, c.y, c.z, std::fabs(std::cos(yaw)) > .5f ? w : .4f, h, std::fabs(std::cos(yaw)) > .5f ? .4f : w, bc, 0);
        for (int s = 0; s < 2; s++) { float yw = yaw + s * PI; V3 n(std::sin(yw), 0, std::cos(yw)); text3(st, c + n * .22f, yw, w * .9f, h * .62f, t, hexc(tc)); text3(em, c + n * .235f, yw, w * .9f, h * .62f, t, hexc(tc)); }
    };
    float cxm = (X0 + X1) / 2, W = X1 - X0;
    B(cxm, -.12f, AZ, W + 60, .2f, 60, 0x4a6a40, MT_GRASS); B(cxm, -.1f, AZ, W, .2f, 20, 0x2f3136, MT_ASPHALT); B((X0 + 3996) / 2, -.1f, AZ + 18, 3996 - X0, .2f, 16, 0x2f3136, MT_ASPHALT);
    for (float o : {-6.f, 6.f}) B(cxm, .03f, AZ + o, W - 4, .05f, .22f, 0xf2f2f2);
    for (float o : {-3.f, 0.f, 3.f}) for (float x = X0 + 6; x < X1 - 6; x += 8) B(x + 2, .03f, AZ + o, 4, .05f, .16f, 0xf2f2f2);
    B(AX, .04f, AZ, .6f, .05f, 12.4f, 0xf2f2f2); B(AX - 2.4f, .04f, AZ, .35f, .05f, 12.4f, 0xffd24d);
    for (int c = 0; c < 2; c++) for (int r = 0; r < 12; r++) B(FIN + c * .6f, .04f, AZ - 5.75f + r, .6f, .05f, 1, (r + c) % 2 ? 0xffffff : 0x111111);
    wall(X0, X1, AZ - 10.75f, AZ - 10.25f, 1.2f, 0xb9b9b9); wall(3996, X1, AZ + 10.25f, AZ + 10.75f, 1.2f, 0xb9b9b9);
    wall(X0 - .5f, X0, AZ - 11, AZ + 26.5f, 2.4f, 0x8d8f93); wall(X0, 3996, AZ + 26, AZ + 26.5f, 2.4f, 0x8d8f93); wall(3995.5f, 3996, AZ + 10.75f, AZ + 26.5f, 2.4f, 0x8d8f93);
    wall(X1, X1 + 1, AZ - 11, AZ + 11, 3, 0xc0392b, MT_PLASTER);
    for (int t = 0; t < 3; t++) B(4110, 1 + t * 1.1f, AZ - 16 - t * 2.6f, 180, 2 + t * 2.2f, 2.6f, t % 2 ? 0x6c7a89 : 0x5b6775, MT_METAL);
    aBx.push_back({4020, 4200, AZ - 26, AZ - 14});
    Rng rr(77); static const uint32_t CL[8] = {0xe74c3c, 0x3498db, 0xf1c40f, 0x2ecc71, 0xecf0f1, 0x9b59b6, 0xe67e22, 0x1abc9c};
    for (int t = 0; t < 3; t++) for (int i = 0; i < 44; i++) { float x = 4026 + i * 3.9f + rr.next() * 1.5f, z = AZ - 16 - t * 2.6f + (rr.next() - .5f), y = 2.4f + t * 2.2f; B(x, y, z, .5f, .8f, .4f, CL[rr.irange(0, 7)]); B(x, y + .62f, z, .3f, .3f, .3f, 0xe0b080); }
    sign2(V3(4110, 12.5f, AZ - 27.5f), 44, 5, 0, 0x14202b, "DRAG ARENA METRO", 0xffd24d);
    for (auto tc : {std::pair<float, uint32_t>{3948, 0xd62828}, {3962, 0x2c6fbb}, {3978, 0xe0a800}}) { float x = tc.first, z = AZ + 16 + (x - 3948) / 15 * 3; B(x, 3.15f, z, 7, .3f, 7, tc.second, MT_PLASTER); for (float px : {-3.f, 3.f}) for (float pz : {-3.f, 3.f}) B(x + px, 1.5f, z + pz, .2f, 3, .2f, 0x3a3d42); aBx.push_back({x - 3.2f, x + 3.2f, z - 3.2f, z + 3.2f}); }
    for (float z : {AZ + 13, AZ + 21}) B(X0 + 3, 3, z, 1.2f, 6, 1.2f, 0x2b2f36);
    B(X0 + 3, 6.4f, AZ + 17, 1.4f, 1.6f, 9.2f, 0x14202b); pBox(gl, M4::T({X0 + 3, 2.7f, AZ + 17}), {.1f, 5.4f, 7}, hexc(0x3aa0ff), .38f);
    { float yw = PI / 2; V3 n(std::sin(yw), 0, std::cos(yw)), c(X0 + 3.7f, 6.4f, AZ + 17); text3(st, c + n * .02f, yw, 8.4f, 1.0f, "KELUAR", hexc(0x8dffb0)); text3(em, c + n * .035f, yw, 8.4f, 1.0f, "KELUAR", hexc(0x8dffb0)); }
    sign2(V3(AX - 26, 4.2f, AZ + 9.5f), 6.5f, 1.4f, 0, 0x14202b, "PANITIA", 0xffe9a8); B(AX - 28.8f, 1.6f, AZ + 9.5f, .2f, 3.2f, .2f, 0x3a3d42); B(AX - 23.2f, 1.6f, AZ + 9.5f, .2f, 3.2f, .2f, 0x3a3d42);
    for (float x = 3990; x < X1; x += 55) { B(x, 5.5f, AZ + 12.5f, .4f, 11, .4f, 0x3a3d42, MT_METAL); B(x, 11, AZ + 12, 3.4f, .4f, .5f, 0x3a3d42); for (float o : {-1.2f, 0.f, 1.2f}) E(x + o, 10.7f, AZ + 11.6f, .6f, .4f, .6f, 0xfff0c0); }
    for (float z : {AZ - 11.4f, AZ + 11.4f}) { B(AX + 4, 3.3f, z, .7f, 6.6f, .7f, 0x2b2f36, MT_METAL); B(FIN, 3.3f, z, .7f, 6.6f, .7f, 0x2b2f36, MT_METAL); }
    B(AX + 4, 6.7f, AZ, .7f, .7f, 23.2f, 0x2b2f36, MT_METAL); B(AX + 3.7f, 5.2f, AZ, .3f, 1.5f, 6.4f, 0x0c0d10);
    B(FIN, 6.7f, AZ, .7f, .7f, 23.2f, 0x2b2f36, MT_METAL); for (int i = 0; i < 24; i++) B(FIN, 7.4f, AZ - 11.5f + i, .5f, .7f, 1, i % 2 ? 0xffffff : 0x111111);
    sign2(V3(FIN, 9.6f, AZ), 9, 2.0f, PI / 2, 0x14202b, "FINISH", 0xffffff);
    static const uint32_t TC[4] = {0xffb300, 0xffb300, 0xffb300, 0x2ee86a};
    for (int i = 0; i < 4; i++) {
        Mesh on, off; pSph(on, M4::T({AX + 3.45f, 5.2f, AZ - 2.25f + i * 1.5f}), {.55f, .55f, .3f}, hexc(TC[i]), 8);
        pSph(off, M4::T({AX + 3.45f, 5.2f, AZ - 2.25f + i * 1.5f}), {.55f, .55f, .3f}, hexc(TC[i]) * .14f, 8); gfx->upload(lampOn[i], on); gfx->upload(lampOff[i], off);
    }
    gfx->upload(aStatic, st); gfx->upload(aEmis, em); gfx->upload(aGlow, gl);
}

// Easter egg: air mancur (taman), kucing oren, kerbau, dan UFO malam hari di atas air mancur
void buildEggs(int cx, int cz, float ox, float oz, Mesh& lit, Mesh& emis) {
    auto in = [&](const V3& p) { return (int)std::floor(p.x / CS) == cx && (int)std::floor(p.z / CS) == cz; };
    if (in(EGG_POS[0])) {
        setMat(MT_PAVE); pCyl(lit, M4::T({EGG_POS[0].x, .35f, EGG_POS[0].z}), 3, 3.2f, .7f, 16, false, 0, 2 * PI, hexc(0xb9bec6)); setMat(MT_WATER); pCyl(lit, M4::T({EGG_POS[0].x, .75f, EGG_POS[0].z}), 2.6f, 2.6f, .2f, 16, false, 0, 2 * PI, hexc(0x3aa0ff)); setMat(0);
        pCyl(lit, M4::T({EGG_POS[0].x, 1.4f, EGG_POS[0].z}), .3f, .4f, 1.4f, 8, false, 0, 2 * PI, hexc(0xd8dce2)); pSph(emis, M4::T({EGG_POS[0].x, 12.f, EGG_POS[0].z}), {2.4f, .5f, 2.4f}, hexc(0x9dffb0), 8);
    }
    if (in(EGG_POS[1])) { pBox(lit, M4::T({EGG_POS[1].x, .9f, EGG_POS[1].z}), {.4f, 1.8f, .4f}, hexc(0x6b4a2b)); pBox(lit, M4::T({EGG_POS[1].x, 2.1f, EGG_POS[1].z}), {.7f, .45f, .35f}, hexc(0xff8c1a)); pSph(lit, M4::T({EGG_POS[1].x + .38f, 2.3f, EGG_POS[1].z}), {.2f, .2f, .2f}, hexc(0xff8c1a), 6); }
    if (in(EGG_POS[2])) { pBox(lit, M4::T({EGG_POS[2].x, 1.0f, EGG_POS[2].z}), {.9f, .9f, 1.8f}, hexc(0x3a3a3a)); pSph(lit, M4::T({EGG_POS[2].x, 1.2f, EGG_POS[2].z + 1.1f}), {.35f, .35f, .4f}, hexc(0x3a3a3a), 6); for (int s = -1; s <= 1; s += 2) pBox(lit, M4::T({EGG_POS[2].x + s * .3f, .3f, EGG_POS[2].z + s * .4f}), {.15f, .6f, .15f}, hexc(0x2a2a2a)); }
    (void)ox; (void)oz;
}
