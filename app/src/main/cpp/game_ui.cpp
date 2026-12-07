// UI sentuh: HUD, joystick, tombol, panel HP / rumah / warung / bengkel / hasil balapan
#include <cstdarg>
#include <cstdio>
#include "game.h"

static std::string fmt(const char* f, ...) { char b[160]; va_list a; va_start(a, f); std::vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
static const uint32_t PAL[12] = {0xff7a1a, 0x9b30ff, 0x39ff14, 0x3d7bff, 0xff2a2a, 0xf4f4f6, 0x111418, 0xe0a800, 0x1faa59, 0xff3df0, 0xc9ced4, 0xd62828};

bool Game::btn(int id, float x, float y, float w, float h, const std::string& label, bool on, float r, float g, float b) {
    btnsNext.push_back({id, x, y, w, h}); bool down = false;
    for (auto& p : ptr) if (p.on && p.role == 1 && p.btn == id) down = true;
    float k = down ? 1.6f : 1;
    gfx.rect(x, y, w, h, on ? .95f : std::min(1.f, r * k), on ? .72f : std::min(1.f, g * k), on ? .1f : std::min(1.f, b * k), .82f);
    gfx.rect(x, y, w, 1.5f, 1, .75f, .2f, .8f); gfx.rect(x, y + h - 1.5f, w, 1.5f, 1, .75f, .2f, .8f); gfx.rect(x, y, 1.5f, h, 1, .75f, .2f, .8f); gfx.rect(x + w - 1.5f, y, 1.5f, h, 1, .75f, .2f, .8f);
    float ts = std::min(2.f * u, (w - 6 * u) / std::max(1.f, 6.f * label.size())); ts = std::max(ts, 1.2f * u);
    gfx.text(x + (w - gfx.textW(label, ts)) / 2, y + (h - 8 * ts) / 2, ts, label, on ? .1f : 1, on ? .1f : 1, on ? .1f : 1);
    if (clicked == id) { clicked = -1; return true; }
    return false;
}
void Game::bar(float x, float y, float w, float h, float f, float r, float g, float b) {
    gfx.rect(x, y, w, h, 0, 0, 0, .55f); gfx.rect(x + 1, y + 1, (w - 2) * clampf(f, 0, 1), h - 2, r, g, b, .95f);
}

void Game::ctxAction(std::string& label, int& kind) {
    label.clear(); kind = 0; V3 p = riding ? own.pos : pos;
    if (inArena) {
        if (std::hypot(p.x - (arena::X0 + 4), p.z - (arena::AZ + 17)) < 6) { label = "KELUAR ARENA"; kind = 20; }
        else if ((rs == R_IDLE || rs == R_DONE) && std::hypot(p.x - (arena::AX - 26), p.z - (arena::AZ + 9)) < 8) { label = rs == R_DONE ? "BALAPAN LAGI" : "DAFTAR BALAPAN"; kind = 21; }
        return;
    }
    ctxNpc = -1; float bd = 3.6f;
    for (size_t i = 0; i < npcs.size(); i++) { const Npc& n = npcs[i]; if (n.kind == 2 || !n.alive || n.ko > 0) continue; float d = (n.pos - p).len(); if (d < bd) { bd = d; ctxNpc = (int)i; } }
    if (ctxNpc >= 0) { label = npcs[ctxNpc].quest ? "BICARA (QUEST)" : "BICARA"; kind = 7; return; }
    Poi q; if (!world.poiNear(p, 9, q)) return; ctxPoi = q;
    switch (q.type) {
    case P_WARUNG: label = "MAKAN / MINUM"; kind = 1; break;
    case P_SPBU: label = "ISI BENSIN"; kind = 2; break;
    case P_RESTO: label = "MASUK RESTO"; kind = 8; break;
    case P_ANGKRINGAN: label = "ANGKRINGAN"; kind = 9; break;
    case P_PASAR: label = "BELANJA PASAR"; kind = 10; break;
    case P_BENCH: label = "DUDUK ISTIRAHAT"; kind = 11; break;
    case P_TAP: label = "MINUM AIR KERAN"; kind = 12; break;
    case P_TRASH: label = "MEMULUNG"; kind = 13; break;
    case P_HOSPITAL: label = "BAYAR / BPJS"; kind = 14; break;
    case P_HOME: label = "RUMAH / TIDUR"; kind = 3; break;
    case P_BENGKEL: label = "BENGKEL MAMAT"; kind = 4; break;
    case P_GATE: label = "MASUK ARENA DRAG"; kind = 5; break;
    case P_ARMS: label = "PENJUAL GELAP"; kind = 6; break;
    default: break;
    }
}

bool Game::buyPart(uint32_t& owned, int idx, int price, const char* name) {
    if (price == 0 || (owned >> idx & 1)) { say(std::string(name) + " DIPASANG"); return true; }
    if (money < price) { say(fmt("Uang kurang untuk %s ($%d)", name, price)); return false; }
    money -= price; owned |= 1u << idx; say(fmt("%s TERPASANG (-$%d)", name, price)); return true;
}
void Game::shopRow(int id, float x, float y, float w, const std::string& a, const std::string& tag, bool on) {
    float h = 28 * u; if (y < 0 || y + h > H) return;
    gfx.rect(x, y, w, h, on ? 1 : .1f, on ? .72f : .16f, on ? .1f : .22f, on ? .35f : .8f);
    gfx.text(x + 6 * u, y + 5 * u, 1.9f * u, a, 1, 1, 1);
    std::string t = tag; gfx.text(x + w - gfx.textW(t, 1.7f * u) - 6 * u, y + 7 * u, 1.7f * u, t, tag[0] == '$' ? 1.f : .5f, tag[0] == '$' ? .8f : 1.f, tag[0] == '$' ? .2f : .6f);
    btnsNext.push_back({id, x, y, w, h});
}

// ---------------------------------------------------------------- panel-panel kecil
static void box(Gfx& g, float x, float y, float w, float h) { g.rect(x, y, w, h, .05f, .09f, .14f, .93f); g.rect(x, y, w, 2, 1, .2f, .2f, 1); g.rect(x, y + h - 2, w, 2, 1, .2f, .2f, 1); }
void Game::panelResult() {
    float w = 300 * u, h = 190 * u, x = (W - w) / 2, y = (H - h) / 2; box(gfx, x, y, w, h); gfx.limit(x + 4 * u, x + w - 4 * u);
    gfx.text(x + 10 * u, y + 8 * u, 3 * u, lastRank == 5 ? "TIDAK FINIS" : lastRank == 1 ? "JUARA 1!" : fmt("JUARA %d", lastRank), 1, .75f, .1f);
    float ty = y + 36 * u; gfx.text(x + 10 * u, ty, 1.5f * u, "  PEMBALAP            RT     ET    KM/J", .6f, .7f, .8f);
    int i = 0; for (auto& r : racers) {
        ty += 14 * u; bool ok = r.fin >= 0 && r.fin < 90; float cr = r.me ? 1.f : .9f, cg = r.me ? .8f : .9f, cb = r.me ? .2f : .9f;
        std::string line = fmt("%d %-17s %5.2f %6.2f %5d", ++i, r.nm.c_str(), ok ? r.rt : 0.f, ok ? r.fin - r.rt : 0.f, ok ? (int)r.spd : 0); if (!ok) line = fmt("%d %-17s    -    DNF     -", i, r.nm.c_str());
        gfx.text(x + 10 * u, ty, 1.7f * u, line, cr, cg, cb);
    }
    gfx.text(x + 10 * u, y + 108 * u, 2.4f * u, lastPrize ? fmt("HADIAH $%d", lastPrize) : "TIDAK ADA HADIAH", .5f, 1, .6f);
    gfx.text(x + 10 * u, y + 128 * u, 1.5f * u, fmt("REKOR %.2f DTK  MENANG %d DARI %d", rcs.best, rcs.w, rcs.n), .7f, .8f, .9f);
    if (btn(80, x + 10 * u, y + h - 32 * u, 138 * u, 24 * u, "BALAPAN LAGI")) { panel = PN_NONE; registerRace(); }
    if (btn(81, x + 152 * u, y + h - 32 * u, 138 * u, 24 * u, "SELESAI")) { panel = PN_NONE; cleanupRace(); autoBrake = false; hold = false; rs = R_IDLE; }
}

// ---------------------------------------------------------------- bengkel
void Game::panelShop() {
    float px = W * .40f, py = 8 * u, pw = W * .59f - 8 * u, ph = H - 16 * u; box(gfx, px, py, pw, ph); gfx.limit(px + 4 * u, px + pw - 4 * u); BikeCfg& c = own.cfg; bool changed = false;
    gfx.text(px + 8 * u, py + 6 * u, 2.2f * u, "BENGKEL MAMAT RACING", 1, .75f, .15f);
    gfx.text(px + 8 * u, py + 22 * u, 1.6f * u, fmt("%s  %dCC  UANG $%d", BASE[own.base].nm, own.st.cc, (int)money), .8f, .9f, 1);
    Stats s = own.st; float et = estET(c, own.base), bx0 = px + 8 * u, bw = pw * .5f, by = py + 36 * u;
    const char* nm[3] = {"KECEPATAN", "AKSELERASI", "TARIKAN GAS"}; float val[3] = {s.mv, s.ma, s.mt};
    for (int i = 0; i < 3; i++) { gfx.text(bx0, by + i * 10 * u, 1.4f * u, nm[i], .8f, .8f, .8f); bar(bx0 + 70 * u, by + i * 10 * u + u, bw - 70 * u, 6 * u, (val[i] - 1) / .6f, 1, .6f, .15f); gfx.text(bx0 + bw + 4 * u, by + i * 10 * u, 1.4f * u, fmt("%d", (int)(val[i] * 100)), 1, 1, 1); }
    gfx.text(px + pw - 130 * u, by, 1.6f * u, fmt("201M = %.2f DTK", et), 1, .85f, .3f);
    static const char* tabs[8] = {"BODY", "RANGKA", "PELEK", "KNALPOT", "MESIN", "CAT", "STIKER", "LAMPU"}; float tw = (pw - 8 * u) / 8, ty = py + 70 * u;
    for (int i = 0; i < 8; i++) if (btn(60 + i, px + 4 * u + i * tw, ty, tw - 2 * u, 18 * u, tabs[i], tab == i)) { tab = i; scroll = 0; }
    float top = ty + 22 * u, bottom = py + ph - 30 * u, rowH = 30 * u, y0 = top - scroll, x0 = px + 6 * u, w0 = pw - 12 * u; float contentH = 0;
    auto sel = [&](int id, int idx, const Part& p, uint32_t& own_, int& cur, bool& ch, float y) {
        bool owned = p.p == 0 || (own_ >> idx & 1); bool on = cur == idx;
        std::string tag = on ? "TERPASANG" : owned ? "PASANG" : fmt("$%d", p.p);
        if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(id, x0, y, w0, p.n, tag, on);
        if (clicked == id) { clicked = -1; if (buyPart(own_, idx, p.p, p.n)) { cur = idx; ch = true; } }
        (void)owned;
    };
    float y = y0;
    switch (tab) {
    case 0: for (int i = 0; i < 6; i++, y += rowH) sel(1000 + i, i, BODY[i], c.oBody, c.body, changed, y);
        if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(1100, x0, y, w0, c.box ? "BOX KURIR TERPASANG" : "BOX KURIR DICOPOT", c.box ? "COPOT" : "PASANG", c.box);
        if (clicked == 1100) { clicked = -1; c.box = !c.box; changed = true; } y += rowH; break;
    case 1: for (int i = 0; i < 3; i++, y += rowH) sel(1200 + i, i, FRAME[i], c.oFrame, c.frame, changed, y); break;
    case 2: for (int i = 0; i < 3; i++, y += rowH) sel(1300 + i, i, WHEEL[i], c.oWheel, c.wheel, changed, y);
        gfx.text(x0, std::min(y + 4 * u, bottom), 1.5f * u, "WARNA PELEK DI TAB CAT", .7f, .8f, .9f); y += rowH; break;
    case 3: for (int i = 0; i < 6; i++, y += rowH) sel(1400 + i, i, EXH[i], c.oExh, c.exh, changed, y); break;
    case 4: for (int i = 0; i < 6; i++, y += rowH) { Part p = BORE[i]; std::string nm2 = fmt("%s %dCC", p.n, BASE[own.base].cc + BORE_CC[i]); p.n = nm2.c_str(); sel(1500 + i, i, p, c.oBore, c.bore, changed, y); }
        for (int i = 0; i < 4; i++, y += rowH) sel(1600 + i, i, TUNE[i], c.oTune, c.tune, changed, y); break;
    case 5: {
        static const char* sl[6] = {"BODY", "RANGKA", "KNALPOT", "PELEK", "JOK", "KAKI-KAKI"};
        for (int k = 0; k < 6; k++, y += 36 * u) {
            if (y < top - 2 || y + 34 * u > bottom + 2) continue; gfx.text(x0, y + 2 * u, 1.6f * u, sl[k], 1, 1, 1);
            for (int j = 0; j < 12; j++) {
                float sx = x0 + 70 * u + j * 24 * u; V3 col = hexc(PAL[j]); bool on = c.col[k] == PAL[j]; gfx.rect(sx - 2, y - 2, 22 * u, 22 * u, on ? 1.f : .2f, on ? 1.f : .2f, on ? 1.f : .25f, 1); gfx.rect(sx, y, 22 * u - 4, 22 * u - 4, col.x, col.y, col.z, 1);
                btnsNext.push_back({2000 + k * 20 + j, sx, y, 22 * u, 22 * u});
                if (clicked == 2000 + k * 20 + j) { clicked = -1; c.col[k] = PAL[j]; changed = true; }
            }
        }
        gfx.text(x0, y + 2 * u, 1.6f * u, "TEKSTUR BODI", .9f, .9f, .5f); y += 14 * u;
        for (int i = 0; i < 4; i++, y += rowH) {
            bool owned = TEX_PRICE[i] == 0 || (c.oTex >> i & 1), on = c.tex == i; std::string tag = on ? "TERPASANG" : owned ? "PASANG" : fmt("$%d", TEX_PRICE[i]);
            if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(1800 + i, x0, y, w0, TEX_NAME[i], tag, on);
            if (clicked == 1800 + i) { clicked = -1; if (buyPart(c.oTex, i, TEX_PRICE[i], TEX_NAME[i])) { c.tex = i; changed = true; } }
        }
        if (c.tex > 0 && y >= top - 2 && y + 24 * u <= bottom + 2) for (int j = 0; j < 12; j++) {
            float sx = x0 + j * 24 * u; V3 col = hexc(PAL[j]); gfx.rect(sx, y, 22 * u, 22 * u, col.x, col.y, col.z, 1); btnsNext.push_back({2600 + j, sx, y, 22 * u, 22 * u});
            if (clicked == 2600 + j) { clicked = -1; c.texCol = PAL[j]; changed = true; }
        }
        y += 30 * u; break; }
    case 6: {
        static const char* SL[3] = {"SISI", "DEPAN", "BELAKANG"}; float bw3 = (w0 - 8 * u) / 3;
        if (y >= top - 2 && y + 24 * u <= bottom + 2) for (int k = 0; k < 3; k++) if (btn(1900 + k, x0 + k * (bw3 + 4 * u), y, bw3, 22 * u, SL[k], stkSlot == k)) stkSlot = k;
        y += 28 * u;
        if (y >= top - 2 && y + 24 * u <= bottom + 2) for (int j = 0; j < 12; j++) {
            float sx = x0 + j * 24 * u; V3 col = hexc(PAL[j]); gfx.rect(sx - 1, y - 1, 24 * u - 2, 24 * u - 2, stkCol == PAL[j] ? 1.f : .2f, stkCol == PAL[j] ? 1.f : .2f, stkCol == PAL[j] ? 1.f : .25f, 1); gfx.rect(sx, y, 22 * u - 2, 22 * u - 2, col.x, col.y, col.z, 1);
            btnsNext.push_back({2700 + j, sx, y, 22 * u, 22 * u}); if (clicked == 2700 + j) { clicked = -1; stkCol = PAL[j]; }
        }
        y += 30 * u;
        gfx.text(x0, std::min(y, bottom), 1.5f * u, fmt("TEMPEL STIKER $%d  (%d/%d)", STK_PRICE, c.nstk, STK_MAX), .9f, .9f, .5f); y += 14 * u;
        for (int d = 0; d < S_N; d++, y += rowH) {
            if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(1950 + d, x0, y, w0, STK_NAME[d], fmt("$%d", STK_PRICE), false);
            if (clicked == 1950 + d) { clicked = -1; if (c.nstk >= STK_MAX) say("Stiker penuh. Lepas dulu"); else if (money < STK_PRICE) say("Uang kurang"); else { money -= STK_PRICE; c.stk[c.nstk].d = d; c.stk[c.nstk].slot = stkSlot; c.stk[c.nstk].c = stkCol; c.nstk++; changed = true; say("Stiker ditempel"); } }
        }
        for (int i = 0; i < c.nstk; i++, y += rowH) {
            if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(2800 + i, x0, y, w0, fmt("%s - %s", STK_NAME[c.stk[i].d], STK_SLOT[c.stk[i].slot % 3]), "LEPAS", true);
            if (clicked == 2800 + i) { clicked = -1; for (int k = i; k + 1 < c.nstk; k++) c.stk[k] = c.stk[k + 1]; c.nstk--; changed = true; break; }
        }
        break; }
    case 7: {
        bool have = c.oNeon; std::string tag = c.neon ? "MATIKAN" : have ? "NYALAKAN" : fmt("$%d", NEON_PRICE);
        if (y >= top - 2 && y + 28 * u <= bottom + 2) shopRow(1700, x0, y, w0, c.neon ? "UNDERGLOW MENYALA" : "UNDERGLOW MATI", tag, c.neon != 0);
        if (clicked == 1700) { clicked = -1; if (c.neon) { c.neon = 0; changed = true; } else if (have || money >= NEON_PRICE) { if (!have) { money -= NEON_PRICE; c.oNeon = true; } c.neon = 0x3d7bff; changed = true; } else say("Uang kurang"); }
        y += rowH + 4 * u;
        if (c.neon) for (int j = 0; j < 12; j++) {
            float sx = x0 + j * 24 * u; V3 col = hexc(PAL[j]); gfx.rect(sx, y, 22 * u, 22 * u, col.x, col.y, col.z, 1); btnsNext.push_back({2400 + j, sx, y, 22 * u, 22 * u});
            if (clicked == 2400 + j) { clicked = -1; c.neon = PAL[j]; changed = true; }
        }
        y += 30 * u; break; }
    }
    contentH = y - y0; scrollMax = std::max(0.f, contentH - (bottom - top));
    if (btn(90, px + pw - 110 * u, py + ph - 26 * u, 104 * u, 22 * u, "SELESAI")) { panel = PN_NONE; saveGame(); }
    gfx.text(px + 8 * u, py + ph - 22 * u, 1.5f * u, "GESER UNTUK MENGGULIR", .6f, .7f, .8f);
    if (changed) rebuild(own, false);
}

// ---------------------------------------------------------------- HUD + kendali
// Tombol kendali kendaraan bergaya pedal/tombol fisik. kind: 1 = belok kiri, 2 = belok kanan, 3 = gas, 4 = rem
void Game::pedal(int id, float x, float y, float w, float h, int kind, bool down) {
    btnsNext.push_back({id, x, y, w, h});
    float cr = kind == 3 ? .12f : kind == 4 ? .75f : .2f, cg = kind == 3 ? .7f : kind == 4 ? .12f : .22f, cb = kind == 3 ? .35f : kind == 4 ? .12f : .27f, k = down ? 1.35f : 1.f, o = down ? 2.5f * u : 0;
    gfx.rrect(x - 2, y - 2 + o, w + 4, h + 4, 8 * u, 0, 0, 0, .5f);
    gfx.rrect(x, y + o, w, h, 8 * u, std::min(1.f, cr * k), std::min(1.f, cg * k), std::min(1.f, cb * k), .88f);
    gfx.rrect(x + 2 * u, y + o + 2 * u, w - 4 * u, 4 * u, 2 * u, 1, 1, 1, .18f);
    float cx = x + w / 2, cy = y + h / 2 + o;
    if (kind == 1 || kind == 2) { float s = kind == 1 ? -1.f : 1.f; gfx.tri(cx + s * 16 * u, cy, cx - s * 10 * u, cy - 16 * u, cx - s * 10 * u, cy + 16 * u, 1, .85f, .2f, down ? 1.f : .85f); }
    else if (kind == 3) { for (int i = 0; i < 6; i++) gfx.rect(x + 8 * u, y + o + 14 * u + i * 8 * u, w - 16 * u, 2.5f * u, 0, 0, 0, .35f); gfx.text(cx - gfx.textW("GAS", 2.4f * u) / 2, y + o + h - 20 * u, 2.4f * u, "GAS", 1, 1, 1); }
    else { gfx.rect(x + 8 * u, y + o + 10 * u, w - 16 * u, 3 * u, 0, 0, 0, .35f); gfx.rect(x + 8 * u, y + o + 18 * u, w - 16 * u, 3 * u, 0, 0, 0, .35f); gfx.text(cx - gfx.textW("REM", 2.2f * u) / 2, y + o + h - 20 * u, 2.2f * u, "REM", 1, 1, 1); }
}
void Game::drawUI(float dt) {
    (void)dt; btnsNext.clear(); gfx.begin2D();
    // joystick
    if (!riding) for (auto& p : ptr) if (p.on && p.role == 2) {
        float r = 80 * u; gfx.rect(p.sx - r, p.sy - 2, 2 * r, 4, 1, 1, 1, .15f); gfx.rect(p.sx - 2, p.sy - r, 4, 2 * r, 1, 1, 1, .15f);
        gfx.rect(p.sx - 26 * u / 2 + clampf(p.x - p.sx, -r, r), p.sy - 13 * u + clampf(p.y - p.sy, -r, r), 26 * u, 26 * u, 1, 1, 1, .45f);
    }
    // HUD atas + minimap bulat
    if (panel != PN_MAP) { drawMinimap(); if (clicked == BTN_MINIMAP) { clicked = -1; if (panel == PN_NONE) { panel = PN_MAP; mapZoom = 1; mapFollow = true; } } }
    {   // panel statistik: label lebar tetap, bar berwarna per kebutuhan, angka rata kanan; berkedip merah saat kritis (<20)
        const float PW = 176 * u; gfx.rrect(0, 0, PW, 64 * u, 6 * u, 0, 0, 0, .5f);
        std::string ms = fmt("$%d", (int)money), tm = fmt("%02d:%02d", (int)gh, (int)((gh - (int)gh) * 60));
        gfx.text(6 * u, 4 * u, std::min(2.4f * u, gfx.fitScale(6 * u, 2.4f * u, ms, 92 * u)), ms, 1, .85f, .2f); gfx.text(PW - gfx.textW(tm, 2.0f * u) - 6 * u, 5 * u, 2.0f * u, tm, 1, 1, 1);
        const char* bn[4] = {"LAPAR", "HAUS", "NGANTUK", "BENSIN"}; float fuelV = riding ? D().fuel : own.fuel; float bv[4] = {food, drink, sleepv, fuelV};
        const float bc[4][3] = {{1.f, .62f, .15f}, {.25f, .65f, 1.f}, {.7f, .45f, 1.f}, {1.f, .85f, .2f}};
        for (int i = 0; i < 4; i++) {
            float y = 24 * u + i * 9.5f * u, v = clampf(bv[i], 0, 100); bool low = v < 20; float bl = low ? .55f + .45f * std::sin(tAnim * 8) : 1.f;
            gfx.text(6 * u, y, 1.2f * u, bn[i], .85f, .85f, .85f); bar(58 * u, y - .5f * u, 84 * u, 7 * u, v / 100, low ? 1.f : bc[i][0], low ? .2f : bc[i][1], low ? .2f : bc[i][2]);
            std::string vs = fmt("%d", (int)v); gfx.text(PW - gfx.textW(vs, 1.2f * u) - 6 * u, y, 1.2f * u, vs, 1, low ? .5f : 1.f, low ? .5f : 1.f, bl);
        }
    }
    std::string sp = riding ? fmt("%d KM/J", (int)(std::fabs(D().v) * 3.6f)) : "JALAN KAKI";
    float xr = W - 104 * u; gfx.text(xr - gfx.textW(sp, 2.4f * u), 4 * u, 2.4f * u, sp, 1, 1, 1);
    std::string zn = inArena ? "ARENA DRAG METRO" : zoneName(zoneOf((int)std::floor(pos.x / CS), (int)std::floor(pos.z / CS)));
    (void)zn;
    if (riding && panel != PN_SHOP) gfx.text(xr - gfx.textW("GIGI 0", 1.5f * u), 22 * u, 1.5f * u, fmt("GIGI %d", D().g), .7f, .8f, .9f);
    // buronan, senjata, GPS, penanda NPC
    if (wanted > 0) { std::string st = fmt("BURONAN %s", std::string(std::min(5, 1 + (int)(heat / 2)), '*').c_str()); float a = .6f + .4f * std::sin(tAnim * 8); gfx.text(xr - gfx.textW(st, 2.2f * u), 34 * u, 2.2f * u, st, 1, .2f, .2f, a); gfx.text(xr - gfx.textW("POLISI MENGEJAR", 1.5f * u), 46 * u, 1.5f * u, "POLISI MENGEJAR", 1, .5f, .5f); }
    if (hasGps) {
        V3 me3 = riding ? D().pos : pos; float d = (gps - me3).len(), ang = std::atan2(gps.x - me3.x, gps.z - me3.z), rel = std::atan2(std::sin(ang - camYaw), std::cos(ang - camYaw));
        std::string g = fmt("GPS %dM %s", (int)d, std::fabs(rel) < .45f ? "^" : rel > 0 ? "<<" : ">>"); gfx.text(8 * u, 70 * u, 1.8f * u, g, .3f, .9f, 1);
    }
    if (!riding && !inArena && flashT > 0) gfx.rect(0, 0, (float)W, (float)H, 1, 1, .8f, .25f);
    for (auto& n : npcs) if ((n.quest || n.kind == 2) && n.alive) { float sx, sy; if ((n.pos - (riding ? D().pos : pos)).len() < 60 && project(n.pos + V3(0, 2.6f, 0), sx, sy)) { std::string t = n.kind == 2 ? "BEGAL" : (job.on ? "." : "!"); float ts = n.kind == 2 ? 1.6f * u : 3 * u; gfx.text(sx - gfx.textW(t, ts) / 2, sy, ts, t, n.kind == 2 ? 1.f : 1.f, n.kind == 2 ? .3f : .85f, n.kind == 2 ? .3f : .1f); } }
    // order aktif: info + penunjuk arah
    if (job.on) {
        V3 t = job.stage == 0 ? job.pick : job.drop; V3 me2 = riding ? own.pos : pos; float d = (t - me2).len();
        gfx.rect(W / 2 - 120 * u, 2 * u, 240 * u, 28 * u, 0, 0, 0, .5f);
        gfx.text(W / 2 - 114 * u, 5 * u, 1.8f * u, fmt("%s: %s", job.title.c_str(), job.stage ? "TUJUAN" : "AMBIL"), 1, .85f, .2f);
        gfx.text(W / 2 - 114 * u, 17 * u, 1.8f * u, job.kind >= 2 ? fmt("%dM   HADIAH $%d", (int)d, (int)job.pay) : fmt("%dM   %ds   $%d", (int)d, (int)std::max(0.f, job.t), (int)job.pay), job.t < 10 && job.kind < 2 ? 1.f : .9f, job.t < 10 && job.kind < 2 ? .3f : .9f, job.t < 10 && job.kind < 2 ? .3f : .9f);
        float ang = std::atan2(t.x - me2.x, t.z - me2.z), rel = std::atan2(std::sin(ang - camYaw), std::cos(ang - camYaw));   // + = tujuan di kiri layar
        const char* arrow = std::fabs(rel) < .45f ? "^ ^ ^" : rel > 0 ? "<< <<" : ">> >>";
        gfx.text(W / 2 - gfx.textW(arrow, 3 * u) / 2, 32 * u, 3 * u, arrow, 1, .85f, .2f);
    }
    // pesan singkat
    if (toastT > 0) {
        float a = std::min(1.f, toastT), ts = 1.9f * u, w = gfx.textW(toast, ts) + 14 * u; float x = (W - w) / 2, y = H * .72f;
        gfx.rect(x, y, w, 14 * u, 0, 0, 0, .55f * a); gfx.text(x + 7 * u, y + 3 * u, ts, toast, 1, 1, 1, a);
    }
    // HUD balapan
    if ((rs == R_COUNT || rs == R_RUN || rs == R_COOL) && rcMsgT > 0 && !rcMsg.empty()) {
        float ts = 7 * u; gfx.text((W - gfx.textW(rcMsg, ts)) / 2, H * .22f, ts, rcMsg, 1, .75f, .1f);
        if (rs == R_COUNT) { std::string sub = rcSub; gfx.text((W - gfx.textW(sub, 1.8f * u)) / 2, H * .22f + 62 * u, 1.8f * u, sub, 1, 1, 1); }
    }
    if (rs == R_RUN && me) {
        int pos2 = 1; for (auto& r : racers) if (&r != me) { float xr = r.fin >= 0 ? 1e9f : r.b->pos.x; if (xr > own.pos.x) pos2++; }
        std::string s2 = fmt("P%d/4   %.2f DTK", pos2, rt); gfx.text((W - gfx.textW(s2, 2.6f * u)) / 2, H * .22f, 2.6f * u, s2, 1, 1, 1);
    }
    if (rs == R_COOL && me && me->fin >= 0 && !me->dnf) { std::string s2 = fmt("ET %.2f DTK   %d KM/J", me->fin - me->rt, (int)me->spd); gfx.text((W - gfx.textW(s2, 2.2f * u)) / 2, H * .22f + 62 * u, 2.2f * u, s2, 1, 1, 1); }
    // tombol kendali (sentuh)
    if (panel == PN_NONE || panel == PN_RESULT) {
        float bw = 74 * u, bh = 26 * u, x = W - bw - 8 * u, y = H - bh - 8 * u;
        bool rideBtns = riding && panel == PN_NONE ? true : (riding && panel == PN_RESULT);
        if (riding) {                                   // kendaraan: belok kiri/kanan di kiri, gas + rem di kanan
            pedal(BTN_LEFT, 10 * u, H - 72 * u, 60 * u, 62 * u, 1, hL); pedal(BTN_RIGHT, 76 * u, H - 72 * u, 60 * u, 62 * u, 2, hR);
            pedal(BTN_GAS, W - 70 * u, H - 112 * u, 62 * u, 104 * u, 3, hGas); pedal(BTN_BRAKE, W - 136 * u, H - 76 * u, 60 * u, 66 * u, 4, hBrk);
            x = W - bw - 8 * u; y = 132 * u;
        }
        (void)rideBtns;
        if (btn(1, x, riding ? y : H - bh - 8 * u, bw, bh, riding ? "TURUN" : "NAIK")) tryEnterExit();
        float ay = riding ? y + bh + 28 * u : H - bh - 8 * u - bh - 6 * u;
        std::string lab; int kind; ctxAction(lab, kind);
        if (!lab.empty() && btn(2, W - 150 * u - 8 * u, ay, 150 * u, bh, lab, false, .35f, .1f, .1f)) {
            switch (kind) {
            case 1: panel = PN_FOOD; break;
            case 2: if (!riding || ride != &own) say("Naik motor milikmu dulu"); else panel = PN_SPBU; break;
            case 8: panel = PN_RESTO; break;
            case 9: panel = PN_ANGKRINGAN; break;
            case 10: panel = PN_PASAR; break;
            case 11: if (riding) say("Turun dari kendaraan dulu"); else { restT = 6; playerAct(A_IDLE, 6); say("Duduk istirahat sebentar"); } break;
            case 12: if (riding) say("Turun dari kendaraan dulu"); else { drink = std::min(100.f, drink + 18); playerAct(A_DRINK, 2.6f); say("Air keran: haus berkurang"); } break;
            case 13: { long long k = ((long long)((int)ctxPoi.x) << 20) ^ (long long)((int)ctxPoi.z); float& cd = lootCd[k];
                       if (riding) say("Turun dari kendaraan dulu"); else if (cd > totalH) say("Sudah dikorek, tunggu beberapa jam");
                       else { cd = totalH + 5; float g = 2.f + (float)(rand() % 9); if (rand() % 5 == 0) g += 15; money += g; playerAct(A_EAT, 1.8f); char b[64]; std::snprintf(b, sizeof b, "Memulung: dapat barang bekas +$%d", (int)g); say(b); } break; }
            case 14: panel = PN_PAY; break;
            case 3: panel = PN_HOME; break;
            case 4: if (!riding) say("Bawa motormu ke bengkel (naik motor dulu)"); else { panel = PN_SHOP; tab = 0; scroll = 0; own.v = 0; } break;
            case 5: enterArena(); break;
            case 20: leaveArena(false); break;
            case 21: registerRace(); break;
            case 6: panel = PN_ARMS; break;
            case 7: talk(ctxNpc); break;
            }
        }
        float hy = riding ? y + bh + 2 * u : H - bh - 8 * u; float hx = riding ? x : x - bw - 6 * u;
        if (riding) { if (btn(3, hx, hy - 0, bw, 24 * u, "HP")) { panel = PN_PHONE; phoneApp = 0; } }
        else if (btn(3, hx, hy, bw, bh, "HP")) { panel = PN_PHONE; phoneApp = 0; }
        y = H - bh - 8 * u;
        if (!riding && !inArena && panel == PN_NONE) {
            static const char* WN[4] = {"TINJU", "PEMUKUL", "PISAU", "PISTOL"};
            if (btn(5, W - bw - 8 * u, y - 2 * (bh + 6 * u) - 32 * u, bw, 30 * u, "SERANG", false, .5f, .1f, .1f)) attack();
            if (btn(6, W - bw * 2 - 14 * u, y - 2 * (bh + 6 * u) - 32 * u, bw, 30 * u, std::string(WN[wp]) + (wp == 3 ? fmt(" %d", ammo) : std::string()))) cycleWeapon();
        }
        if (!riding && btn(4, x - 2 * (bw + 6 * u), y, bw, bh, "LARI", run)) run = !run;
    }
    if (panel != PN_NONE) gfx.limit(6 * u, W - 6 * u);
    if (panel == PN_PHONE) panelPhone(); else if (panel == PN_HOME) panelHome(); else if (panel == PN_FOOD) panelFood();
    else if (panel == PN_SHOP) panelShop(); else if (panel == PN_RESULT) panelResult(); else if (panel == PN_DEALER) panelDealer(); else if (panel == PN_ARMS) panelArms(); else if (panel == PN_DIALOG) panelDialog(); else if (panel == PN_MAP) panelMap();
    if (0) {} else if (panel == PN_ANGKRINGAN) panelAngkringan(); else if (panel == PN_RESTO) panelResto(); else if (panel == PN_SPBU) panelSpbu(); else if (panel == PN_PASAR) panelPasar(); else if (panel == PN_PAY) panelPay();
    gfx.limit(0, (float)W); drawRain(); drawJailOverlay();
    if (fade > 0) gfx.rect(0, 0, (float)W, (float)H, 0, 0, 0, fade);
    gfx.end2D();
    btns = btnsNext; clicked = -1;
}


// ---------------------------------------------------------------- panel baru
void Game::drawRain() {
    if (!raining || panel == PN_MAP) return;
    for (int i = 0; i < 110; i++) { float fx = std::fmod(i * 97.13f + tAnim * 40, 1000.f) / 1000.f, fy = std::fmod(i * 31.7f + tAnim * 900 * (.8f + (i % 5) * .08f), 1000.f) / 1000.f; gfx.rect(fx * W, fy * H, 1.5f, 11 * u, .75f, .85f, 1, .35f); }
    gfx.rect(0, 0, (float)W, (float)H, .1f, .15f, .25f, .12f);
}
void Game::drawJailOverlay() {
    if (jailT <= 0) return; gfx.rect(0, 0, (float)W, (float)H, 0, 0, 0, .82f);
    std::string a = "LAPAS KOTA", b = fmt("%d HARI   TERSISA %d DETIK", jailDays, (int)jailT + 1); gfx.text((W - gfx.textW(a, 5 * u)) / 2, H * .35f, 5 * u, a, .8f, .8f, .85f); gfx.text((W - gfx.textW(b, 2.4f * u)) / 2, H * .35f + 50 * u, 2.4f * u, b, 1, .8f, .3f);
}
