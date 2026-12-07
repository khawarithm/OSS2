// Panel bertema: tiap tempat punya tampilan sendiri (HP Android, warung, angkringan, resto, SPBU, pasar, rumah, dealer, penjual gelap, dialog, payment)
#include <cstdarg>
#include <cstdio>
#include "game.h"

static std::string fmt(const char* f, ...) { char b[200]; va_list a; va_start(a, f); std::vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
namespace {
struct Item { const char* n; int price; float f, d, s; int icon; const char* desc; };
enum Ico { I_BOWL, I_CUP, I_SKEWER, I_BOTTLE, I_FISH, I_FRUIT, I_VEG, I_DRUM, I_FRY, I_BOX, I_NOODLE, I_HERB, I_COFFEE };
void RGB(uint32_t c, float& r, float& g, float& b) { r = ((c >> 16) & 255) / 255.f; g = ((c >> 8) & 255) / 255.f; b = (c & 255) / 255.f; }
void R(Gfx& g, float x, float y, float w, float h, uint32_t c, float a = 1) { float r, gg, b; RGB(c, r, gg, b); g.rect(x, y, w, h, r, gg, b, a); }
void RR(Gfx& g, float x, float y, float w, float h, float rad, uint32_t c, float a = 1) { float r, gg, b; RGB(c, r, gg, b); g.rrect(x, y, w, h, rad, r, gg, b, a); }
void Dsc(Gfx& g, float x, float y, float rad, uint32_t c, float a = 1) { float r, gg, b; RGB(c, r, gg, b); g.disc(x, y, rad, r, gg, b, a, 18); }
void T(Gfx& g, float x, float y, float s, const std::string& t, uint32_t c, float a = 1) { float r, gg, b; RGB(c, r, gg, b); g.text(x, y, s, t, r, gg, b, a); }
void TF(Gfx& g, float x, float y, float w, float s, const std::string& t, uint32_t c, float a = 1) { float r, gg, b; RGB(c, r, gg, b); g.textFit(x, y, w, s, t, r, gg, b, a); }
void TC(Gfx& g, float cx, float y, float s, const std::string& t, uint32_t c, float a = 1) { float half = std::min(cx - g.limL, g.limR - cx); s = g.fitScale(cx - half, s, t, cx + half); T(g, cx - g.textW(t, s) / 2, y, s, t, c, a); }
void VG(Gfx& g, float x, float y, float w, float h, uint32_t c0, uint32_t c1, float a = 1) { float t[4], b[4]; RGB(c0, t[0], t[1], t[2]); RGB(c1, b[0], b[1], b[2]); t[3] = b[3] = a; g.rectG(x, y, w, h, t, b); }

void icon(Gfx& g, int k, float cx, float cy, float s, float tm) {
    switch (k) {
    case I_BOWL: g.disc(cx, cy, s * .55f, .93f, .93f, .96f, 1, 16); R(g, cx - s * .7f, cy - s * .7f, s * 1.4f, s * .72f, 0x1b2c38, 1); Dsc(g, cx, cy - .05f * s, s * .5f, 0xf2f2f2); R(g, cx - s * .55f, cy - s * .62f, s * 1.1f, s * .6f, 0x1b2c38, 0); Dsc(g, cx, cy, s * .42f, 0xd89a3a); for (int i = -1; i <= 1; i++) g.line(cx + i * s * .22f, cy - s * .6f, cx + i * s * .22f + std::sin(tm * 3 + i) * s * .1f, cy - s * 1.0f, s * .08f, 1, 1, 1, .5f); break;
    case I_CUP: RR(g, cx - s * .4f, cy - s * .5f, s * .8f, s, s * .1f, 0xbfe3ff, .95f); R(g, cx - s * .4f, cy - s * .1f, s * .8f, s * .6f, 0xff9f43, .9f); g.ring(cx + s * .55f, cy, s * .25f, s * .08f, .9f, .9f, .95f, 1, 12); R(g, cx - s * .1f, cy - s * .75f, s * .08f, s * .6f, 0xff5a5a); break;
    case I_SKEWER: g.line(cx - s * .7f, cy + s * .5f, cx + s * .7f, cy - s * .5f, s * .07f, .8f, .65f, .4f, 1); for (int i = 0; i < 3; i++) Dsc(g, cx - s * .3f + i * s * .3f, cy + s * .2f - i * s * .2f, s * .2f, i % 2 ? 0x8a4a22 : 0xb05a2a); break;
    case I_BOTTLE: RR(g, cx - s * .25f, cy - s * .35f, s * .5f, s * .95f, s * .12f, 0x9fd8ff, .9f); R(g, cx - s * .12f, cy - s * .65f, s * .24f, s * .3f, 0x6ab0e0); R(g, cx - s * .1f, cy - s * .75f, s * .2f, s * .12f, 0x2c6fbb); break;
    case I_FISH: g.disc(cx, cy, s * .5f, .6f, .75f, .85f, 1, 14); g.tri(cx + s * .4f, cy, cx + s * .85f, cy - s * .35f, cx + s * .85f, cy + s * .35f, .6f, .75f, .85f, 1); Dsc(g, cx - s * .25f, cy - s * .1f, s * .07f, 0x111111); break;
    case I_FRUIT: Dsc(g, cx, cy + s * .1f, s * .5f, 0xe8d03a); Dsc(g, cx + s * .15f, cy - s * .05f, s * .5f, 0xf0dc4a, .0); g.tri(cx, cy - s * .4f, cx + s * .35f, cy - s * .7f, cx + s * .1f, cy - s * .2f, .25f, .7f, .25f, 1); break;
    case I_VEG: for (int i = -1; i <= 1; i++) g.tri(cx + i * s * .35f, cy + s * .5f, cx + i * s * .35f - s * .22f, cy - s * .2f, cx + i * s * .35f + s * .22f, cy - s * .2f, .25f + i * .05f, .72f, .28f, 1); Dsc(g, cx, cy - s * .1f, s * .2f, 0xe74c3c); break;
    case I_DRUM: Dsc(g, cx - s * .1f, cy - s * .1f, s * .45f, 0xc8742a); g.line(cx + s * .2f, cy + s * .2f, cx + s * .6f, cy + s * .55f, s * .12f, .93f, .9f, .85f, 1); Dsc(g, cx + s * .65f, cy + s * .6f, s * .13f, 0xede7de); break;
    case I_FRY: for (int i = 0; i < 3; i++) Dsc(g, cx - s * .35f + i * s * .35f, cy + (i % 2) * s * .2f - s * .1f, s * .27f, i == 1 ? 0xd89a3a : 0xc8842a); break;
    case I_BOX: RR(g, cx - s * .55f, cy - s * .4f, s * 1.1f, s * .85f, s * .1f, 0xd8b078); R(g, cx - s * .55f, cy - s * .1f, s * 1.1f, s * .08f, 0x8a6a3a); Dsc(g, cx, cy + s * .15f, s * .22f, 0xf2f2f2); break;
    case I_NOODLE: Dsc(g, cx, cy + s * .1f, s * .55f, 0xf2f2f2); for (int i = -2; i <= 2; i++) g.line(cx + i * s * .16f, cy - s * .25f, cx + i * s * .16f + s * .1f, cy + s * .4f, s * .07f, .95f, .8f, .3f, 1); g.line(cx - s * .6f, cy - s * .7f, cx + s * .2f, cy - s * .1f, s * .05f, .6f, .4f, .2f, 1); break;
    case I_HERB: RR(g, cx - s * .4f, cy - s * .2f, s * .8f, s * .75f, s * .15f, 0x8a5a2a); R(g, cx - s * .45f, cy - s * .35f, s * .9f, s * .15f, 0x6b3f1a); g.tri(cx, cy - s * .35f, cx - s * .3f, cy - s * .8f, cx + s * .05f, cy - s * .55f, .3f, .75f, .3f, 1); g.tri(cx, cy - s * .35f, cx + s * .35f, cy - s * .75f, cx + s * .05f, cy - s * .5f, .25f, .65f, .25f, 1); break;
    case I_COFFEE: RR(g, cx - s * .45f, cy - s * .3f, s * .9f, s * .8f, s * .12f, 0xf2f2f2); R(g, cx - s * .4f, cy - s * .25f, s * .8f, s * .2f, 0x3b2410); g.ring(cx + s * .55f, cy + s * .05f, s * .25f, s * .08f, .93f, .93f, .96f, 1, 12); for (int i = -1; i <= 1; i += 2) g.line(cx + i * s * .15f, cy - s * .4f, cx + i * s * .15f + std::sin(tm * 3 + i) * s * .1f, cy - s * .85f, s * .07f, 1, 1, 1, .5f); break;
    }
}
}

bool Game::hit(int id, float x, float y, float w, float h, bool* dn) {
    btnsNext.push_back({id, x, y, w, h}); bool down = false; for (auto& p : ptr) if (p.on && p.role == 1 && p.btn == id) down = true; if (dn) *dn = down;
    if (clicked == id) { clicked = -1; return true; } return false;
}
bool Game::consume(float cost, float f, float d, float s, int anim, const char* msg) {
    if (money < cost) { say(fmt("Uang kurang ($%d)", (int)cost)); return false; }
    money -= cost; food = std::min(100.f, food + f); drink = std::min(100.f, drink + d); sleepv = std::min(100.f, sleepv + s);
    if (!riding) playerAct(anim, 2.4f); say(msg); return true;
}

// ================================================================ HP ANDROID
void Game::panelPhone() {
    float pw = 150 * u, ph = 322 * u, x = (W - pw) / 2, y = (H - ph) / 2; float sx = x + 6 * u, sy = y + 8 * u, sw = pw - 12 * u, sh = ph - 18 * u; gfx.limit(sx + 4 * u, sx + sw - 4 * u);
    RR(gfx, x - 2 * u, y - 2 * u, pw + 4 * u, ph + 4 * u, 18 * u, 0x2a2d33); RR(gfx, x, y, pw, ph, 16 * u, 0x0b0c10);
    bool home = phoneApp == 0; uint32_t head = phoneApp == 1 ? 0x1faa59 : 0x1b2a49;
    gfx.rrect(sx, sy, sw, sh, 12 * u, .1f, .16f, .3f, 1);
    if (home) { VG(gfx, sx + 2, sy + 22 * u, sw - 4, sh - 70 * u, 0x24366b, 0xff7a1a); } else VG(gfx, sx + 2, sy + 40 * u, sw - 4, sh - 86 * u, 0x1b2230, 0x11151c);
    R(gfx, sx + 2, sy + 10 * u, sw - 4, 12 * u, 0x0b0c10, .55f);
    Dsc(gfx, x + pw / 2, sy + 3 * u, 2 * u, 0x1b1c22);                                                                   // kamera depan
    T(gfx, sx + 8 * u, sy + 6 * u, 1.3f * u, fmt("%02d:%02d", (int)gh, (int)((gh - (int)gh) * 60)), 0xffffff); T(gfx, sx + sw - 44 * u, sy + 6 * u, 1.1f * u, "LTE", 0xffffff, .85f);
    R(gfx, sx + sw - 22 * u, sy + 6.5f * u, 14 * u, 6 * u, 0xffffff, .9f); R(gfx, sx + sw - 21 * u, sy + 7.5f * u, 12 * u * clampf(food / 100.f, .2f, 1), 4 * u, 0x39ff14);
    float by = sy + sh - 22 * u;
    if (home) {
        TC(gfx, sx + sw / 2, sy + 28 * u, 4.2f * u, fmt("%02d:%02d", (int)gh, (int)((gh - (int)gh) * 60)), 0xffffff);
        RR(gfx, sx + 8 * u, sy + 60 * u, sw - 16 * u, 26 * u, 8 * u, 0x000000, .35f); T(gfx, sx + 14 * u, sy + 64 * u, 1.3f * u, "SALDO", 0xbfd0ff); T(gfx, sx + 14 * u, sy + 74 * u, 2.4f * u, fmt("$%d", (int)money), 0xffd24d);
        struct App { const char* n; const char* l; uint32_t c; int id; } apps[6] = {{"OJOL", "O", 0x1faa59, 151}, {"PETA", "P", 0x3d7bff, 152}, {"DEALER", "D", 0xd62828, 153}, {"PAYMENT", "$", 0x0aa5a5, 154}, {"SUARA", "S", 0x9b30ff, 155}, {"GPS", "G", 0xff7a1a, 156}};
        for (int i = 0; i < 6; i++) {
            float cx = sx + 10 * u + (i % 3) * (sw - 20 * u) / 3, cy = sy + 98 * u + (i / 3) * 52 * u, s = 38 * u; bool dn; bool hitI = hit(apps[i].id, cx, cy, s, s + 8 * u, &dn);
            RR(gfx, cx + 1, cy + 2 + (dn ? 2 : 0), s, s, 9 * u, 0x000000, .35f); RR(gfx, cx, cy + (dn ? 2 : 0), s, s, 9 * u, apps[i].c); RR(gfx, cx + 2 * u, cy + 2 * u + (dn ? 2 : 0), s - 4 * u, 8 * u, 4 * u, 0xffffff, .2f);
            TC(gfx, cx + s / 2, cy + s / 2 - 8 * u + (dn ? 2 : 0), 3.4f * u, apps[i].l, 0xffffff); TC(gfx, cx + s / 2, cy + s + 2 * u, 1.1f * u, apps[i].n, 0xffffff);
            if (hitI) { if (i == 0) phoneApp = 1; else if (i == 1 || i == 5) panel = PN_MAP; else if (i == 2) panel = PN_DEALER; else if (i == 3) panel = PN_PAY; else soundOn = !soundOn; }
        }
        if (soundOn) T(gfx, sx + 8 * u, sy + sh - 36 * u, 1.1f * u, "SUARA: NYALA", 0xdfffd0); else T(gfx, sx + 8 * u, sy + sh - 36 * u, 1.1f * u, "SUARA: MATI", 0xffc0c0);
    } else {
        R(gfx, sx + 2, sy + 22 * u, sw - 4, 20 * u, head); TC(gfx, sx + sw / 2, sy + 28 * u, 2.2f * u, "OJOL KURIR", 0xffffff);
        TC(gfx, sx + sw / 2, sy + 46 * u, 1.2f * u, fmt("LV %d  BAYARAN +%d%%", appLevel + 1, appLevel * 25), 0xbfe8c8);
        float cy = sy + 58 * u, cw = sw - 14 * u, cx = sx + 7 * u;
        if (job.on) { RR(gfx, cx, cy, cw, 40 * u, 8 * u, 0x25324a); T(gfx, cx + 6 * u, cy + 4 * u, 1.5f * u, "ORDER AKTIF", 0xffd24d); TF(gfx, cx + 6 * u, cy + 16 * u, cw - 12 * u, 1.6f * u, job.title + (job.stage ? " - ANTAR" : " - AMBIL"), 0xffffff); T(gfx, cx + 6 * u, cy + 28 * u, 1.4f * u, fmt("HADIAH $%d", (int)job.pay), 0x8dffb0); cy += 46 * u; }
        struct Btn { int id; const char* t; uint32_t c; } bs[3] = {{101, "ORDER MAKANAN", 0xe67e22}, {102, "ORDER PENUMPANG", 0x2c6fbb}, {103, "BATALKAN ORDER", 0x7a2a2a}};
        for (auto& b : bs) { bool dn; bool h2 = hit(b.id, cx, cy, cw, 30 * u, &dn); RR(gfx, cx, cy + (dn ? 2 : 0), cw, 30 * u, 8 * u, b.c); TC(gfx, cx + cw / 2, cy + 11 * u + (dn ? 2 : 0), 1.8f * u, b.t, 0xffffff);
            if (h2) { if (b.id == 103) { job.on = false; combo = 0; panel = PN_NONE; } else if (!job.on) { newJob(b.id == 102); panel = PN_NONE; } else say("Selesaikan order saat ini dulu"); } cy += 36 * u; }
        int cost = (appLevel + 1) * 250; std::string up = appLevel >= 4 ? "APLIKASI MAKSIMAL" : fmt("UPGRADE APLIKASI $%d", cost); bool dn; bool h2 = hit(104, cx, cy, cw, 26 * u, &dn);
        RR(gfx, cx, cy + (dn ? 2 : 0), cw, 26 * u, 8 * u, 0x1faa59); TC(gfx, cx + cw / 2, cy + 9 * u + (dn ? 2 : 0), 1.5f * u, up, 0xffffff); if (h2) { if (appLevel < 4 && money >= cost) { money -= cost; appLevel++; say("Aplikasi di-upgrade"); } else say("Uang kurang"); }
        cy += 34 * u; T(gfx, cx, cy, 1.2f * u, fmt("COMBO %d", combo), 0xffd24d);
    }
    // bilah navigasi Android
    float ny = sy + sh - 14 * u, nx = x + pw / 2;
    if (hit(157, nx - 40 * u, ny - 3 * u, 22 * u, 14 * u)) { if (phoneApp) phoneApp = 0; else panel = PN_NONE; }
    if (hit(158, nx - 11 * u, ny - 3 * u, 22 * u, 14 * u)) phoneApp = 0;
    if (hit(105, nx + 18 * u, ny - 3 * u, 22 * u, 14 * u)) panel = PN_NONE;
    gfx.tri(nx - 32 * u, ny + 4 * u, nx - 26 * u, ny, nx - 26 * u, ny + 8 * u, 1, 1, 1, .85f); gfx.ring(nx, ny + 4 * u, 4 * u, 1.3f * u, 1, 1, 1, .85f, 14); R(gfx, nx + 26 * u, ny, 8 * u, 8 * u, 0xffffff, .85f);
}

// ================================================================ WARUNG: rak bambu + tenda belang hijau-putih
void Game::panelFood() {
    static const Item IT[5] = {{"NASI BUNGKUS", 15, 35, 0, 0, I_BOX, "+35 LAPAR"}, {"TEH ES", 8, 0, 45, 0, I_CUP, "+45 HAUS"}, {"MIE INSTAN", 12, 28, 0, 0, I_NOODLE, "+28 LAPAR"}, {"AIR MINERAL", 5, 0, 30, 0, I_BOTTLE, "+30 HAUS"}, {"GORENGAN", 4, 10, 0, 0, I_FRY, "+10 LAPAR"}};
    float w = 290 * u, h = 190 * u, x = (W - w) / 2, y = (H - h) / 2; gfx.limit(x + 4 * u, x + w - 4 * u);
    VG(gfx, x, y, w, h, 0xe8d9b0, 0xc9b37a); R(gfx, x, y + h - 6 * u, w, 6 * u, 0x6b4a2b);
    for (int i = 0; i < 12; i++) R(gfx, x + i * w / 12, y, w / 12 + .5f, 22 * u, i % 2 ? 0xffffff : 0x2e8b57);                                   // tenda belang
    for (int i = 0; i < 12; i++) gfx.tri(x + i * w / 12, y + 22 * u, x + (i + 1) * w / 12, y + 22 * u, x + (i + .5f) * w / 12, y + 30 * u, i % 2 ? 1.f : .18f, i % 2 ? 1.f : .55f, i % 2 ? 1.f : .34f, 1);
    TC(gfx, x + w / 2, y + 6 * u, 3 * u, "WARUNG", 0xffffff); R(gfx, x, y + 22 * u, w, 2, 0x1c5a38);
    for (int r = 0; r < 2; r++) R(gfx, x + 6 * u, y + 60 * u + r * 62 * u, w - 12 * u, 3 * u, 0x6b4a2b);                                       // papan rak
    for (int i = 0; i < 5; i++) {
        int col = i % 3, row = i / 3; float cx = x + 10 * u + col * 92 * u, cy = y + 34 * u + row * 62 * u, cw = 86 * u, ch = 52 * u; bool dn; bool h2 = hit(121 + i, cx, cy, cw, ch, &dn);
        RR(gfx, cx, cy + (dn ? 2 : 0), cw, ch, 6 * u, 0xfff6dd, .92f);
        icon(gfx, IT[i].icon, cx + 20 * u, cy + 24 * u + (dn ? 2 : 0), 14 * u, tAnim); TF(gfx, cx + 38 * u, cy + 8 * u, cw - 42 * u, 1.4f * u, IT[i].n, 0x3a2a14); T(gfx, cx + 38 * u, cy + 22 * u, 1.3f * u, IT[i].desc, 0x2e7d4f); T(gfx, cx + 38 * u, cy + 36 * u, 2 * u, fmt("$%d", IT[i].price), 0xb3591a);
        if (h2) consume((float)IT[i].price, IT[i].f, IT[i].d, IT[i].s, IT[i].d > 0 ? A_DRINK : A_EAT, IT[i].d > 0 ? "Segar" : "Kenyang");
    }
    T(gfx, x + 10 * u, y + h - 24 * u, 1.5f * u, fmt("LAPAR %d%%  HAUS %d%%   UANG $%d", (int)food, (int)drink, (int)money), 0x3a2a14);
    if (btn(123, x + w - 74 * u, y + h - 28 * u, 66 * u, 22 * u, "TUTUP", false, .35f, .25f, .12f)) panel = PN_NONE;
}

// ================================================================ ANGKRINGAN: gerobak kayu, lampu teplok, uap kopi
void Game::panelAngkringan() {
    static const Item IT[6] = {{"NASI KUCING", 5, 22, 0, 0, I_BOX, "+22 LAPAR"}, {"SATE USUS", 3, 10, 0, 0, I_SKEWER, "+10 LAPAR"}, {"GORENGAN", 2, 8, 0, 0, I_FRY, "+8 LAPAR"}, {"KOPI JOSS", 4, 0, 18, 12, I_COFFEE, "+18 HAUS +12 SEGAR"}, {"WEDANG JAHE", 4, 0, 25, 4, I_CUP, "+25 HAUS"}, {"SATE TELUR PUYUH", 4, 12, 0, 0, I_SKEWER, "+12 LAPAR"}};
    float w = 300 * u, h = 196 * u, x = (W - w) / 2, y = (H - h) / 2; gfx.limit(x + 4 * u, x + w - 4 * u);
    VG(gfx, x, y, w, h, 0x2a1a10, 0x4a2c18);
    for (int i = 0; i < 9; i++) R(gfx, x, y + i * h / 9, w, 1.2f, 0x1a0f08, .55f);                                                                 // papan kayu
    float gl = .15f + .05f * std::sin(tAnim * 7); gfx.disc(x + w / 2, y + 6 * u, 90 * u, 1, .7f, .3f, gl, 30); gfx.disc(x + w / 2, y + 6 * u, 40 * u, 1, .8f, .4f, gl, 24);   // cahaya lampu teplok
    Dsc(gfx, x + w / 2, y + 8 * u, 5 * u, 0xffc66a); R(gfx, x + w / 2 - 2 * u, y, 4 * u, 4 * u, 0x6b4a2b);
    TC(gfx, x + w / 2, y + 16 * u, 2.8f * u, "ANGKRINGAN", 0xffd9a0); TC(gfx, x + w / 2, y + 30 * u, 1.2f * u, "NASI KUCING - SATE - KOPI JOSS  SEMUA MURAH", 0xc9a070);
    for (int i = 0; i < 6; i++) {
        int col = i % 3, row = i / 3; float cx = x + 10 * u + col * 96 * u, cy = y + 44 * u + row * 56 * u, cw = 90 * u, ch = 50 * u; bool dn; bool h2 = hit(160 + i, cx, cy, cw, ch, &dn);
        RR(gfx, cx, cy + (dn ? 2 : 0), cw, ch, 5 * u, 0x120a05, .55f); R(gfx, cx, cy + ch - 3 * u + (dn ? 2 : 0), cw, 3 * u, 0x8a5a2b);
        icon(gfx, IT[i].icon, cx + 18 * u, cy + 24 * u + (dn ? 2 : 0), 12 * u, tAnim); TF(gfx, cx + 34 * u, cy + 6 * u, cw - 36 * u, 1.3f * u, IT[i].n, 0xffe2b8); TF(gfx, cx + 34 * u, cy + 19 * u, cw - 36 * u, 1.1f * u, IT[i].desc, 0xa9c98a); T(gfx, cx + 34 * u, cy + 34 * u, 1.9f * u, fmt("$%d", IT[i].price), 0xffc66a);
        if (h2) consume((float)IT[i].price, IT[i].f, IT[i].d, IT[i].s, IT[i].d > 0 ? A_DRINK : A_EAT, IT[i].d > 0 ? "Hangat dan nikmat" : "Nikmat sederhana");
    }
    T(gfx, x + 10 * u, y + h - 36 * u, 1.4f * u, fmt("LAPAR %d%%  HAUS %d%%  SEGAR %d%%", (int)food, (int)drink, (int)sleepv), 0xe8c898); T(gfx, x + 10 * u, y + h - 24 * u, 1.4f * u, fmt("UANG $%d", (int)money), 0xffd24d);
    if (btn(169, x + w - 74 * u, y + h - 30 * u, 66 * u, 22 * u, "PAMIT", false, .3f, .18f, .1f)) panel = PN_NONE;
}

// ================================================================ RESTO: kartu menu krem + garis titik harga + emas
void Game::panelResto() {
    static const Item FO[3] = {{"NASI GORENG SPESIAL", 35, 60, 0, 0, I_NOODLE, ""}, {"AYAM BAKAR MADU", 45, 75, 0, 0, I_DRUM, ""}, {"SOTO AYAM", 30, 55, 0, 0, I_BOWL, ""}};
    static const Item DR[3] = {{"ES JERUK", 12, 0, 35, 0, I_CUP, ""}, {"KOPI SUSU", 15, 0, 25, 8, I_COFFEE, ""}, {"PAKET KENYANG", 80, 100, 40, 0, I_BOX, ""}};
    float w = 300 * u, h = 206 * u, x = (W - w) / 2, y = (H - h) / 2; gfx.limit(x + 4 * u, x + w - 4 * u);
    RR(gfx, x - 3 * u, y - 3 * u, w + 6 * u, h + 6 * u, 8 * u, 0xc9a24a); RR(gfx, x, y, w, h, 6 * u, 0xfaf1d6);
    R(gfx, x, y, w, 30 * u, 0x8a1c14); R(gfx, x, y + 30 * u, w, 2 * u, 0xc9a24a); TC(gfx, x + w / 2, y + 5 * u, 3.2f * u, "RESTO", 0xffe9a8); TC(gfx, x + w / 2, y + 20 * u, 1.2f * u, "MENU HARI INI  -  NIKMATI HIDANGANNYA", 0xf2c9a0);
    Dsc(gfx, x + 22 * u, y + 15 * u, 11 * u, 0xfaf1d6); gfx.disc(x + 22 * u, y + 13 * u, 7 * u, .9f, .9f, .92f, 1, 14); R(gfx, x + 14 * u, y + 17 * u, 16 * u, 3 * u, 0xc9a24a);                    // kubah penyaji
    for (int col = 0; col < 2; col++) {
        const Item* L = col == 0 ? FO : DR; float cx = x + 10 * u + col * 146 * u, cw = 136 * u; T(gfx, cx, y + 38 * u, 1.8f * u, col == 0 ? "MAKANAN" : "MINUMAN", 0x8a1c14); R(gfx, cx, y + 50 * u, cw, 1.5f, 0xc9a24a);
        for (int i = 0; i < 3; i++) {
            float cy = y + 56 * u + i * 40 * u; bool dn; bool h2 = hit(170 + col * 3 + i, cx, cy, cw, 36 * u, &dn); if (dn) R(gfx, cx - 2, cy, cw + 4, 36 * u, 0xe8d49a, .7f);
            icon(gfx, L[i].icon, cx + 12 * u, cy + 14 * u, 9 * u, tAnim); TF(gfx, cx + 26 * u, cy + 3 * u, cw - 28 * u, 1.45f * u, L[i].n, 0x3a1a10);
            std::string dots; float dw = cw - 26 * u - gfx.textW(fmt("$%d", L[i].price), 1.6f * u) - 4 * u; for (float q = 0; q < dw; q += 6 * 1.2f * u) dots += "."; T(gfx, cx + 26 * u, cy + 14 * u, 1.2f * u, dots, 0x9a7a3a); T(gfx, cx + cw - gfx.textW(fmt("$%d", L[i].price), 1.6f * u), cy + 14 * u, 1.6f * u, fmt("$%d", L[i].price), 0x8a1c14);
            std::string ef = fmt("%s%s%s", L[i].f ? fmt("+%d LAPAR ", (int)L[i].f).c_str() : "", L[i].d ? fmt("+%d HAUS ", (int)L[i].d).c_str() : "", L[i].s ? fmt("+%d SEGAR", (int)L[i].s).c_str() : ""); T(gfx, cx + 26 * u, cy + 25 * u, 1.1f * u, ef, 0x2e7d4f);
            if (h2) consume((float)L[i].price, L[i].f, L[i].d, L[i].s, L[i].d > 0 && !L[i].f ? A_DRINK : A_EAT, "Hidangan lezat. Makan di tempat");
        }
    }
    T(gfx, x + 10 * u, y + h - 24 * u, 1.4f * u, fmt("LAPAR %d%%  HAUS %d%%   UANG $%d", (int)food, (int)drink, (int)money), 0x5a3a20);
    if (btn(179, x + w - 80 * u, y + h - 28 * u, 72 * u, 22 * u, "SELESAI", false, .5f, .1f, .08f)) panel = PN_NONE;
}

// ================================================================ SPBU: layar pompa LCD hijau, angka berputar, tuas
void Game::panelSpbu() {
    float w = 250 * u, h = 190 * u, x = (W - w) / 2, y = (H - h) / 2; gfx.limit(x + 4 * u, x + w - 4 * u); Bike& b = own;
    RR(gfx, x, y, w, h, 10 * u, 0x1a1c20); R(gfx, x, y, w, 20 * u, 0xd62828); R(gfx, x, y + 20 * u, w, 4 * u, 0xe0a800); TC(gfx, x + w / 2, y + 5 * u, 2.6f * u, "SPBU 24 JAM", 0xffffff);
    float lx = x + 12 * u, ly = y + 32 * u, lw = w - 24 * u, lh = 60 * u; RR(gfx, lx, ly, lw, lh, 4 * u, 0x0b2a14); R(gfx, lx + 2, ly + 2, lw - 4, lh - 4, 0x123d1c);
    float miss = 100 - b.fuel, price = 0.3f; if (fuelTarget >= 0) { b.fuel = std::min(fuelTarget, b.fuel + 45 * (1.f / 60)); if (b.fuel >= fuelTarget - .01f) { b.fuel = fuelTarget; fuelTarget = -1; say("Pengisian selesai"); } }
    T(gfx, lx + 6 * u, ly + 5 * u, 1.2f * u, "HARGA/%", 0x5dd67a); T(gfx, lx + 6 * u, ly + 14 * u, 2.2f * u, "$0.30", 0x9dffb0); T(gfx, lx + lw / 2, ly + 5 * u, 1.2f * u, "TANGKI", 0x5dd67a); T(gfx, lx + lw / 2, ly + 14 * u, 2.2f * u, fmt("%d%%", (int)b.fuel), 0x9dffb0);
    T(gfx, lx + 6 * u, ly + 34 * u, 1.2f * u, "KURANG", 0x5dd67a); T(gfx, lx + 6 * u, ly + 44 * u, 1.8f * u, fmt("%d%%  $%d", (int)miss, (int)std::ceil(miss * price)), 0x9dffb0);
    float gx = lx + lw / 2, gy = ly + 36 * u, gw = lw / 2 - 8 * u; R(gfx, gx, gy, gw, 14 * u, 0x0b2a14); R(gfx, gx + 1, gy + 1, (gw - 2) * clampf(b.fuel / 100, 0, 1), 12 * u, b.fuel < 20 ? 0xff5a4a : 0x39ff14); for (int i = 1; i < 5; i++) R(gfx, gx + gw * i / 5, gy, 1, 14 * u, 0x0b2a14);
    float by = y + 100 * u, bw = (w - 36 * u) / 3; const int pct[3] = {25, 50, 100}; const char* nm[3] = {"+25%", "+50%", "PENUH"};
    for (int i = 0; i < 3; i++) {
        float amt = std::min((float)pct[i], miss); int cost = (int)std::ceil(amt * price); bool dn; bool h2 = hit(180 + i, x + 12 * u + i * (bw + 6 * u), by, bw, 38 * u, &dn);
        RR(gfx, x + 12 * u + i * (bw + 6 * u), by + (dn ? 2 : 0), bw, 38 * u, 6 * u, 0xd62828); R(gfx, x + 14 * u + i * (bw + 6 * u), by + 3 * u + (dn ? 2 : 0), bw - 4 * u, 3 * u, 0xffffff, .25f);
        TC(gfx, x + 12 * u + i * (bw + 6 * u) + bw / 2, by + 8 * u + (dn ? 2 : 0), 2 * u, nm[i], 0xffffff); TC(gfx, x + 12 * u + i * (bw + 6 * u) + bw / 2, by + 24 * u + (dn ? 2 : 0), 1.6f * u, fmt("$%d", cost), 0xffe9a8);
        if (h2) { if (miss < 1) say("Tangki sudah penuh"); else if (money < cost) say("Uang kurang"); else { money -= cost; fuelTarget = std::min(100.f, b.fuel + amt); } }
    }
    T(gfx, x + 12 * u, y + h - 40 * u, 1.4f * u, fmt("UANG $%d", (int)money), 0xffd24d); if (fuelTarget >= 0) T(gfx, x + 12 * u, y + h - 28 * u, 1.4f * u, "MENGISI...", 0x9dffb0, .6f + .4f * std::sin(tAnim * 8));
    if (btn(186, x + w - 80 * u, y + h - 30 * u, 70 * u, 22 * u, "TUTUP", false, .2f, .22f, .27f)) { panel = PN_NONE; fuelTarget = -1; }
}

// ================================================================ PASAR: tenda warna-warni, tab lapak, tawar-menawar
void Game::panelPasar() {
    static const Item IT[4][3] = {
        {{"SAYUR BUNGKUS", 6, 25, 0, 0, I_VEG, ""}, {"TEMPE TAHU", 5, 18, 0, 0, I_BOX, ""}, {"NASI RAMES", 10, 40, 0, 0, I_BOX, ""}},
        {{"PISANG", 4, 15, 0, 0, I_FRUIT, ""}, {"SEMANGKA IRIS", 5, 8, 18, 0, I_FRUIT, ""}, {"ES KELAPA", 6, 0, 35, 0, I_CUP, ""}},
        {{"IKAN BAKAR", 14, 42, 0, 0, I_FISH, ""}, {"AYAM GORENG", 13, 40, 0, 0, I_DRUM, ""}, {"SATE AYAM", 9, 28, 0, 0, I_SKEWER, ""}},
        {{"JAMU KUNYIT", 6, 0, 12, 12, I_HERB, ""}, {"WEDANG UWUH", 6, 0, 20, 8, I_CUP, ""}, {"KOPI TUBRUK", 5, 0, 10, 18, I_COFFEE, ""}}};
    static const char* TN[4] = {"SAYUR", "BUAH", "LAUK", "JAMU"}; static const uint32_t TCOL[4] = {0x2e8b57, 0xe0a800, 0x2c6fbb, 0x8e44ad};
    float w = 304 * u, h = 200 * u, x = (W - w) / 2, y = (H - h) / 2; gfx.limit(x + 4 * u, x + w - 4 * u);
    RR(gfx, x, y, w, h, 6 * u, 0xefe3c2); for (int i = 0; i < 10; i++) { uint32_t c = i % 3 == 0 ? 0xd62828 : i % 3 == 1 ? 0xe0a800 : 0x2e8b57; R(gfx, x + i * w / 10, y, w / 10 + .5f, 20 * u, c); gfx.tri(x + i * w / 10, y + 20 * u, x + (i + 1) * w / 10, y + 20 * u, x + (i + .5f) * w / 10, y + 27 * u, i % 3 == 0 ? .84f : i % 3 == 1 ? .88f : .18f, i % 3 == 0 ? .16f : i % 3 == 1 ? .66f : .55f, i % 3 == 0 ? .16f : i % 3 == 1 ? 0.f : .34f, 1); }
    TC(gfx, x + w / 2, y + 5 * u, 3 * u, "PASAR RAYA", 0xffffff);
    for (int t = 0; t < 4; t++) { float tw = (w - 16 * u) / 4; bool h2 = hit(190 + t, x + 8 * u + t * tw, y + 34 * u, tw - 3 * u, 18 * u); RR(gfx, x + 8 * u + t * tw, y + 34 * u, tw - 3 * u, 18 * u, 4 * u, pasarTab == t ? TCOL[t] : 0xc9bd9a); TC(gfx, x + 8 * u + t * tw + (tw - 3 * u) / 2, y + 39 * u, 1.5f * u, TN[t], pasarTab == t ? 0xffffff : 0x4a3f2a); if (h2) pasarTab = t; }
    float disc = pasarDisc;
    for (int i = 0; i < 3; i++) {
        float cx = x + 8 * u + i * 98 * u, cy = y + 60 * u, cw = 94 * u, ch = 84 * u; const Item& it = IT[pasarTab][i]; int pr = (int)std::ceil(it.price * (1 - disc)); bool dn; bool h2 = hit(200 + i, cx, cy, cw, ch, &dn);
        RR(gfx, cx, cy + (dn ? 2 : 0), cw, ch, 6 * u, 0xffffff); R(gfx, cx, cy + (dn ? 2 : 0), cw, 4 * u, TCOL[pasarTab]); icon(gfx, it.icon, cx + cw / 2, cy + 28 * u + (dn ? 2 : 0), 16 * u, tAnim);
        TF(gfx, cx + 4 * u, cy + 50 * u, cw - 8 * u, 1.4f * u, it.n, 0x3a2f1a); std::string ef = fmt("%s%s%s", it.f ? fmt("+%d LAPAR ", (int)it.f).c_str() : "", it.d ? fmt("+%d HAUS ", (int)it.d).c_str() : "", it.s ? fmt("+%d SEGAR", (int)it.s).c_str() : ""); TF(gfx, cx + 4 * u, cy + 62 * u, cw - 8 * u, 1.1f * u, ef, 0x2e7d4f);
        T(gfx, cx + 4 * u, cy + 72 * u, 1.8f * u, fmt("$%d", pr), disc > 0 ? 0x1faa59 : 0xb3591a); if (disc > 0) T(gfx, cx + cw - 38 * u, cy + 73 * u, 1.2f * u, fmt("-%d%%", (int)(disc * 100)), 0x1faa59);
        if (h2) consume((float)pr, it.f, it.d, it.s, it.d > 0 && !it.f ? A_DRINK : A_EAT, "Belanja pasar. Murah meriah");
    }
    if (btn(195, x + 8 * u, y + 152 * u, 110 * u, 22 * u, tawarUsed ? "SUDAH TAWAR" : "TAWAR HARGA", false, .55f, .35f, .1f)) {
        if (tawarUsed) say("Pedagang sudah tidak mau nego lagi"); else { tawarUsed = true; if (rand() % 100 < 60) { pasarDisc = .15f + (rand() % 11) / 100.f; say("Ibu pedagang luluh. Dapat diskon!"); } else say("Kalau segitu rugi, Mas. Harga pas!"); }
    }
    T(gfx, x + 126 * u, y + 158 * u, 1.4f * u, fmt("UANG $%d  LAPAR %d%%  HAUS %d%%", (int)money, (int)food, (int)drink), 0x4a3f2a);
    if (btn(196, x + w - 74 * u, y + h - 24 * u, 66 * u, 20 * u, "PULANG", false, .3f, .22f, .1f)) { panel = PN_NONE; tawarUsed = false; pasarDisc = 0; }
}

// ================================================================ RUMAH: jendela langit (siang/malam) + kasur
void Game::panelHome() {
    float w = 250 * u, h = 170 * u, x = (W - w) / 2, y = (H - h) / 2, n = night(); gfx.limit(x + 4 * u, x + w - 4 * u);
    RR(gfx, x - 3 * u, y - 3 * u, w + 6 * u, h + 6 * u, 8 * u, 0x6b4a2b); VG(gfx, x, y, w, h, 0x8a6a44, 0x5a3b22);
    float wx = x + 14 * u, wy = y + 12 * u, ww = w - 28 * u, wh = 62 * u; R(gfx, wx - 3, wy - 3, ww + 6, wh + 6, 0xe8e0cc);
    uint32_t c0 = n > .5f ? 0x0a1030 : 0x6fb1ea, c1 = n > .5f ? 0x1c2a58 : 0xcde9ff; VG(gfx, wx, wy, ww, wh, c0, c1);
    if (n > .5f) { for (int i = 0; i < 14; i++) Dsc(gfx, wx + std::fmod(i * 37.1f, ww / u) * u, wy + std::fmod(i * 17.3f, wh / u * .7f) * u, .8f * u, 0xffffff, .5f + .4f * std::sin(tAnim * 2 + i)); Dsc(gfx, wx + ww * .78f, wy + 16 * u, 8 * u, 0xfff2c0); Dsc(gfx, wx + ww * .78f + 3 * u, wy + 14 * u, 7 * u, 0x1c2a58); }
    else { Dsc(gfx, wx + ww * .2f, wy + 16 * u, 9 * u, 0xffe27a); for (int i = 0; i < 2; i++) { Dsc(gfx, wx + ww * (.55f + i * .25f), wy + 22 * u, 7 * u, 0xffffff, .9f); Dsc(gfx, wx + ww * (.55f + i * .25f) + 7 * u, wy + 24 * u, 6 * u, 0xffffff, .9f); } }
    R(gfx, wx + ww / 2 - 1, wy, 2, wh, 0xe8e0cc); R(gfx, wx, wy + wh / 2 - 1, ww, 2, 0xe8e0cc);
    TC(gfx, x + w / 2, y + 80 * u, 2.2f * u, "RUMAH", 0xffe9a8); TC(gfx, x + w / 2, y + 94 * u, 1.3f * u, fmt("NGANTUK %d%%   JAM %02d:%02d", (int)sleepv, (int)gh, (int)((gh - (int)gh) * 60)), 0xf2d9b0);
    float by = y + 108 * u, bw = (w - 28 * u) / 2;
    if (btn(111, x + 10 * u, by, bw, 24 * u, "TIDUR SIANG 3 JAM", false, .2f, .3f, .5f)) { sleepv = std::min(100.f, sleepv + 45); gh = std::fmod(gh + 3, 24.f); food = std::max(15.f, food - 8); drink = std::max(15.f, drink - 8); panel = PN_NONE; say("Segar kembali"); }
    if (btn(112, x + 18 * u + bw, by, bw, 24 * u, "TIDUR 8 JAM", false, .15f, .2f, .4f)) { sleepv = 100; gh = std::fmod(gh + 8, 24.f); food = std::max(15.f, food - 25); drink = std::max(15.f, drink - 25); panel = PN_NONE; say("Tidur nyenyak. Ngantuk hilang"); }
    if (btn(113, x + 10 * u, by + 30 * u, w - 20 * u, 22 * u, "KELUAR RUMAH", false, .3f, .2f, .1f)) panel = PN_NONE;
}

// ================================================================ DEALER: ruang pamer, lampu sorot
void Game::panelDealer() {
    float w = 290 * u, h = 190 * u, x = (W - w) / 2, y = (H - h) / 2; gfx.limit(x + 4 * u, x + w - 4 * u); static const int PR[3] = {0, 400, 900};
    VG(gfx, x, y, w, h, 0x15171c, 0x2a2d35); RR(gfx, x, y, w, 24 * u, 0, 0xd62828, 1); TC(gfx, x + w / 2, y + 6 * u, 2.6f * u, "DEALER MOTOR", 0xffffff);
    for (int i = 0; i < 3; i++) {
        float cx = x + 8 * u + i * 94 * u, cy = y + 32 * u, cw = 90 * u, ch = 116 * u; bool act = i == own.base;
        gfx.tri(cx + cw / 2 - 6 * u, cy, cx + cw / 2 + 6 * u, cy, cx + cw, cy + ch - 20 * u, 1, 1, .8f, .08f); gfx.tri(cx + cw / 2 - 6 * u, cy, cx, cy + ch - 20 * u, cx + cw, cy + ch - 20 * u, 1, 1, .8f, .1f);
        RR(gfx, cx, cy, cw, ch, 6 * u, 0x0b0c10, .6f); if (act) { gfx.ring(cx + cw / 2, cy + 44 * u, 38 * u, 2 * u, 1, .72f, .1f, .9f, 32); }
        Dsc(gfx, cx + 28 * u, cy + 56 * u, 13 * u, 0x15161a); Dsc(gfx, cx + cw - 28 * u, cy + 56 * u, 13 * u, 0x15161a); Dsc(gfx, cx + 28 * u, cy + 56 * u, 7 * u, 0xc9ced4); Dsc(gfx, cx + cw - 28 * u, cy + 56 * u, 7 * u, 0xc9ced4);
        uint32_t bc = i == 0 ? 0x1faa59 : i == 1 ? 0xe8e8e8 : 0xd62828; R(gfx, cx + 22 * u, cy + 34 * u, cw - 44 * u, 14 * u, bc); R(gfx, cx + cw - 36 * u, cy + 24 * u, 10 * u, 16 * u, bc); R(gfx, cx + 26 * u, cy + 30 * u, 22 * u, 5 * u, 0x14161a);
        TF(gfx, cx + 4 * u, cy + 76 * u, cw - 8 * u, 1.6f * u, BASE[i].nm, 0xffffff); T(gfx, cx + 4 * u, cy + 88 * u, 1.3f * u, fmt("%d CC", BASE[i].cc), 0xa9b4c4);
        std::string tag = act ? "AKTIF" : haveBase[i] ? "PAKAI" : fmt("BELI $%d", PR[i]);
        if (btn(410 + i, cx + 4 * u, cy + ch - 20 * u, cw - 8 * u, 16 * u, tag, act, .6f, .1f, .1f)) { if (haveBase[i]) switchBase(i); else if (money >= PR[i]) { money -= PR[i]; haveBase[i] = true; switchBase(i); say("Motor baru dibeli"); } else say("Uang kurang"); }
    }
    T(gfx, x + 10 * u, y + h - 32 * u, 1.4f * u, fmt("UANG $%d", (int)money), 0xffd24d);
    if (btn(413, x + w - 80 * u, y + h - 30 * u, 72 * u, 22 * u, "TUTUP", false, .2f, .22f, .27f)) panel = PN_NONE;
}

// ================================================================ PENJUAL GELAP: hitam-merah, garis bahaya
void Game::panelArms() {
    float w = 280 * u, h = 190 * u, x = (W - w) / 2, y = (H - h) / 2; gfx.limit(x + 4 * u, x + w - 4 * u); R(gfx, x, y, w, h, 0x0b0b0d, .96f);
    for (int i = -2; i < 30; i++) gfx.tri(x + i * 12 * u, y, x + i * 12 * u + 7 * u, y, x + i * 12 * u - 4 * u, y + 8 * u, 1, .8f, 0, i < 0 ? 0.f : (x + i * 12 * u < x + w - 12 * u ? 1.f : 0.f));
    R(gfx, x, y + 8 * u, w, 2, 0x8b1a1a); TC(gfx, x + w / 2, y + 14 * u, 2.6f * u, "PENJUAL GELAP", 0xff4040); TC(gfx, x + w / 2, y + 28 * u, 1.1f * u, "ILEGAL. DITANGKAP = DISITA DAN DIPENJARA", 0xc86060);
    static const char* N[4] = {"TINJU", "PEMUKUL", "PISAU", "PISTOL"}; static const int P[4] = {0, 300, 800, 2500};
    for (int i = 1; i < 4; i++) {
        float cy = y + 40 * u + (i - 1) * 30 * u; std::string tag = haveWp[i] ? (wp == i ? "DIPAKAI" : "PAKAI") : fmt("BELI $%d", P[i]); bool dn; bool h2 = hit(420 + i, x + 10 * u, cy, w - 20 * u, 26 * u, &dn);
        RR(gfx, x + 10 * u, cy + (dn ? 2 : 0), w - 20 * u, 26 * u, 3 * u, wp == i ? 0x5a1212 : 0x1a1a1e); R(gfx, x + 10 * u, cy + (dn ? 2 : 0), 3 * u, 26 * u, 0xd62828);
        T(gfx, x + 20 * u, cy + 8 * u + (dn ? 2 : 0), 2 * u, N[i], 0xffffff); T(gfx, x + w - 20 * u - gfx.textW(tag, 1.8f * u), cy + 9 * u + (dn ? 2 : 0), 1.8f * u, tag, haveWp[i] ? 0x8dffb0 : 0xffc040);
        if (h2) { if (haveWp[i]) wp = i; else if (money >= P[i]) { money -= P[i]; haveWp[i] = true; wp = i; if (i == 3) ammo += 24; say("Senjata dibeli"); } else say("Uang kurang"); }
    }
    if (btn(430, x + 10 * u, y + 134 * u, w - 20 * u, 22 * u, fmt("PELURU +12  $150   (MILIK %d)", ammo), false, .3f, .08f, .08f)) { if (!haveWp[3]) say("Belum punya pistol"); else if (money >= 150) { money -= 150; ammo += 12; say("Peluru ditambah"); } else say("Uang kurang"); }
    if (btn(431, x + 10 * u, y + h - 28 * u, w - 20 * u, 22 * u, "TUTUP", false, .15f, .15f, .18f)) panel = PN_NONE;
}

// ================================================================ DIALOG: balon bicara + potret NPC
void Game::panelDialog() {
    float w = 300 * u, h = 140 * u, x = (W - w) / 2, y = H - h - 20 * u; gfx.limit(x + 4 * u, x + w - 4 * u); Npc* np = nullptr; for (auto& n : npcs) if (n.uid == dlgNpc) np = &n;
    RR(gfx, x, y, w, h, 10 * u, 0xfffdf4); RR(gfx, x + 1.5f, y + 1.5f, w - 3, h - 3, 9 * u, 0xfffdf4); gfx.tri(x + 50 * u, y + h, x + 66 * u, y + h, x + 44 * u, y + h + 12 * u, 1, .99f, .96f, 1);
    float px = x + 8 * u, py = y + 8 * u; RR(gfx, px, py, 40 * u, 40 * u, 8 * u, np && np->quest ? 0xe0a800 : 0x2c6fbb); uint32_t sh[8] = {0xe74c3c, 0x3498db, 0xf1c40f, 0x2ecc71, 0xecf0f1, 0x9b59b6, 0x2a2d33, 0xffc300}; Dsc(gfx, px + 20 * u, py + 16 * u, 8 * u, 0xffd9b0); R(gfx, px + 8 * u, py + 26 * u, 24 * u, 14 * u, sh[np ? np->skin & 7 : 0]); R(gfx, px + 12 * u, py + 8 * u, 16 * u, 5 * u, 0x2a2018);
    T(gfx, x + 56 * u, y + 8 * u, 1.6f * u, np && np->quest ? "PEMBERI QUEST" : "WARGA", 0x2c6fbb);
    std::string line, all = dlgText; float ty = y + 22 * u; size_t i = 0;
    while (i <= all.size()) { char c = i < all.size() ? all[i] : '\n'; if (c == '\n' || (c == ' ' && line.size() > 38)) { T(gfx, x + 56 * u, ty, 1.8f * u, line, 0x222222); ty += 11 * u; line.clear(); } else line += c; i++; }
    if (np && np->quest && !job.on) { if (btn(440, x + 10 * u, y + h - 30 * u, 136 * u, 22 * u, "TERIMA", false, .1f, .35f, .15f)) startQuest(dlgNpc); if (btn(441, x + 154 * u, y + h - 30 * u, 136 * u, 22 * u, "TOLAK")) panel = PN_NONE; }
    else if (btn(441, x + 10 * u, y + h - 30 * u, w - 20 * u, 22 * u, "TUTUP")) panel = PN_NONE;
}

// ================================================================ PAYMENT: BPJS + denda tilang (kartu bank teal)
void Game::panelPay() {
    float w = 250 * u, h = 190 * u, x = (W - w) / 2, y = (H - h) / 2; gfx.limit(x + 4 * u, x + w - 4 * u); VG(gfx, x, y, w, h, 0x0a7a7a, 0x063a3a); RR(gfx, x + 8 * u, y + 8 * u, w - 16 * u, 38 * u, 8 * u, 0x0ccaca, .4f); T(gfx, x + 14 * u, y + 12 * u, 1.3f * u, "SALDO TUNAI", 0xdfffff); T(gfx, x + 14 * u, y + 24 * u, 3 * u, fmt("$%d", (int)money), 0xffffff);
    T(gfx, x + w - 60 * u, y + 12 * u, 1.6f * u, "PAYMENT", 0xffe9a8);
    float cy = y + 54 * u; RR(gfx, x + 8 * u, cy, w - 16 * u, 52 * u, 8 * u, 0x000000, .35f); T(gfx, x + 14 * u, cy + 5 * u, 1.8f * u, "BPJS KESEHATAN", 0xffffff);
    T(gfx, x + 14 * u, cy + 18 * u, 1.3f * u, payBpjs > 0 ? fmt("AKTIF, SISA %d HARI. RS CUMA $50", (int)std::ceil(payBpjs)) : "TIDAK AKTIF. BIAYA RS $500", payBpjs > 0 ? 0x8dffb0 : 0xffc0c0);
    if (btn(210, x + 14 * u, cy + 30 * u, w - 28 * u, 18 * u, "BAYAR IURAN $150 (+7 HARI)", false, .05f, .5f, .5f)) { if (money < 150) say("Saldo tidak cukup untuk iuran BPJS"); else { money -= 150; payBpjs += 7; say("Iuran BPJS dibayar"); } }
    cy += 58 * u; RR(gfx, x + 8 * u, cy, w - 16 * u, 52 * u, 8 * u, 0x000000, .35f); T(gfx, x + 14 * u, cy + 5 * u, 1.8f * u, "DENDA POLISI / TILANG", 0xffffff); T(gfx, x + 14 * u, cy + 18 * u, 1.3f * u, payFine > 0 ? fmt("TAGIHAN $%d", (int)payFine) : "TIDAK ADA TAGIHAN", payFine > 0 ? 0xffd24d : 0x8dffb0);
    if (btn(211, x + 14 * u, cy + 30 * u, w - 28 * u, 18 * u, payFine > 0 ? fmt("BAYAR DENDA $%d", (int)payFine) : "LUNAS", false, .05f, .5f, .5f)) { if (payFine <= 0) {} else if (money < payFine) say("Saldo tidak cukup untuk bayar denda"); else { money -= payFine; payFine = 0; say("Denda polisi lunas"); } }
    if (btn(212, x + 8 * u, y + h - 26 * u, w - 16 * u, 20 * u, "TUTUP", false, .03f, .2f, .2f)) panel = PN_NONE;
}
