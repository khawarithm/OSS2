#include "texgen.h"
#include <cmath>
#include <algorithm>
#include "core.h"

namespace {
const int N = TEX_SIZE;
uint32_t hsh(int x, int y, int s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
float rnd(int x, int y, int s) { return (hsh(x, y, s) & 0xffff) / 65535.f; }
// noise nilai periodik (period P sel per tile) -> tileable
float vnoise(float x, float y, int P, int s) {
    float fx = x * P / N, fy = y * P / N; int ix = (int)std::floor(fx), iy = (int)std::floor(fy); float tx = fx - ix, ty = fy - iy; tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty);
    auto g = [&](int a, int b) { return rnd(((a % P) + P) % P, ((b % P) + P) % P, s); };
    return lerpf(lerpf(g(ix, iy), g(ix + 1, iy), tx), lerpf(g(ix, iy + 1), g(ix + 1, iy + 1), tx), ty);
}
float fbm(float x, float y, int s, int base = 4) { float a = .5f, t = 0, n = 0; for (int o = 0; o < 4; o++) { t += a * vnoise(x, y, base << o, s + o); n += a; a *= .5f; } return t / n; }
struct Px { float r, g, b, a; };
inline uint8_t B(float v) { return (uint8_t)std::lround(clampf(v, 0, 1) * 255); }
}

void genTextures(std::vector<uint8_t>& out) {
    out.assign((size_t)MT_COUNT * N * N * 4, 255);
    for (int L = 0; L < MT_COUNT; L++) for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float fx = (float)x, fy = (float)y; Px p{1, 1, 1, 0};
        switch (L) {
        case MT_ASPHALT: {
            float g = fbm(fx, fy, 11, 16), f = rnd(x, y, 5), crack = std::fabs(vnoise(fx, fy, 6, 31) - .5f);
            float v = .74f + (g - .5f) * .22f + (f - .5f) * .12f; if (f > .985f) v += .18f; if (crack < .012f) v -= .22f; p = {v, v, v * 1.02f, 0}; break; }
        case MT_PAVE: {
            int tx = x / 32, ty = y / 32; float jx = (float)(x % 32), jy = (float)(y % 32); bool joint = jx < 1.5f || jy < 1.5f;
            float v = .84f + (rnd(tx, ty, 3) - .5f) * .16f + (fbm(fx, fy, 7, 8) - .5f) * .12f + (rnd(x, y, 2) - .5f) * .05f; if (joint) v = .5f; p = {v, v, v, 0}; break; }
        case MT_GRASS: {
            float g = fbm(fx, fy, 21, 8), bl = rnd(x, y / 3, 4), v = .62f + g * .35f + (bl - .5f) * .25f; p = {v * .92f, v * 1.04f, v * .86f, 0}; break; }
        case MT_SAND: {
            float rip = std::sin((fy + fbm(fx, fy, 3, 4) * 24) * 2 * PI / 32) * .04f, v = .86f + (fbm(fx, fy, 9, 8) - .5f) * .1f + (rnd(x, y, 8) - .5f) * .09f + rip; p = {v, v * .98f, v * .93f, 0}; break; }
        case MT_BRICK: {
            int row = y / 16, off = (row & 1) ? 16 : 0, bx = ((x + off) % N) / 32; float ix = (float)(((x + off) % N) % 32), iy = (float)(y % 16); bool mortar = ix < 2 || iy < 2;
            float v = .56f + rnd(bx, row, 6) * .3f + (fbm(fx, fy, 2, 8) - .5f) * .14f + (rnd(x, y, 9) - .5f) * .08f; if (mortar) v = .9f - (rnd(x, y, 1)) * .06f; p = {v, v, v, 0}; break; }
        case MT_PLASTER: {
            float v = .9f + (fbm(fx, fy, 14, 8) - .5f) * .14f + (rnd(x, y, 12) - .5f) * .06f; p = {v, v, v, 0}; break; }
        case MT_ROOF: {
            int row = y / 16, off = (row & 1) ? 8 : 0; float ix = (float)(((x + off) % N) % 16), iy = (float)(y % 16); int bx = ((x + off) % N) / 16;
            float shade = .62f + iy / 16.f * .3f - (ix < 1.5f ? .25f : 0.f); float v = shade * (.88f + rnd(bx, row, 4) * .22f) + (rnd(x, y, 6) - .5f) * .05f; if (iy < 1.5f) v *= .6f; p = {v, v, v, 0}; break; }
        case MT_WOOD: {
            int pl = x / 16; float ix = (float)(x % 16), grain = std::sin((fy * .5f + rnd(pl, 0, 3) * 40 + fbm(fx, fy, 5, 4) * 14) * 1.3f) * .5f + .5f;
            float v = .6f + rnd(pl, 1, 7) * .2f + grain * .14f + (rnd(x, y, 2) - .5f) * .05f; if (ix < 1.2f) v *= .5f; p = {v * 1.05f, v, v * .92f, 0}; break; }
        case MT_METAL: {
            float rib = std::sin(fx * 2 * PI / 16) * .5f + .5f, v = .62f + rib * .3f + (fbm(fx, fy, 15, 4) - .5f) * .1f; float rust = fbm(fx, fy, 17, 4); if (rust > .62f) { float k = (rust - .62f) * 3; p = {v * (1 + k * .25f), v * (1 - k * .15f), v * (1 - k * .5f), 0}; } else p = {v, v, v * 1.02f, 0}; break; }
        case MT_FACADE: {
            // sel tile = 1 lantai x 1 modul jendela. Kaca (alpha=1) di tengah, bingkai gelap, ambang terang.
            float u = fx / N, v = fy / N; bool glass = u > .2f && u < .8f && v > .3f && v < .82f, frame = u > .15f && u < .85f && v > .25f && v < .87f;
            float w = .86f + (fbm(fx, fy, 19, 8) - .5f) * .1f; if (v > .82f && v < .9f && u > .12f && u < .88f) w = .98f;            // ambang jendela
            if (frame && !glass) w = .42f; if (v < .06f || v > .96f) w *= .8f;                                                             // garis lantai
            float split = (glass && std::fabs(u - .5f) < .012f) ? 1.f : 0.f; p = {w, w, w, glass && !split ? 1.f : 0.f}; break; }
        case MT_WATER: {
            float a = fbm(fx, fy, 23, 4), b = fbm(fx + 40, fy + 20, 24, 8), v = .78f + a * .2f + (b > .62f ? .12f : 0.f); p = {v * .9f, v * .97f, v, 0}; break; }
        case MT_DIRT: {
            float v = .66f + (fbm(fx, fy, 27, 4) - .5f) * .4f + (rnd(x, y, 14) - .5f) * .14f; if (rnd(x / 3, y / 3, 15) > .965f) v += .2f; p = {v * 1.04f, v, v * .9f, 0}; break; }
        default: p = {1, 1, 1, 0}; break;
        }
        size_t o = (((size_t)L * N + y) * N + x) * 4; out[o] = B(p.r); out[o + 1] = B(p.g); out[o + 2] = B(p.b); out[o + 3] = B(p.a);
    }
}
