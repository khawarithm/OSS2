#include "human.h"

namespace {
void limb(Mesh& m, const M4& xf, float r0, float r1, float len, V3 col) {          // silinder dari titik pivot ke bawah sejauh len
    pCyl(m, xf * M4::T({0, -len / 2, 0}), r0, r1, len, 8, false, 0, 2 * PI, col);
}
}

void buildHuman(Gfx& g, HumanGfx& h, const HumanStyle& s) {
    V3 shirt = hexc(s.shirt), pants = hexc(s.pants), skin = hexc(s.skin), hair = hexc(s.hair), shoe = hexc(s.shoe);
    const M4 I; setMat(0);
    // ---- badan: pinggul, dada berbevel, bahu, leher, kepala (mata, hidung, rambut)
    { Mesh m;
      pBoxB(m, M4::T({0, .98f, 0}), {.34f, .16f, .21f}, pants, .05f);                                // pinggul
      pBoxB(m, M4::T({0, 1.25f, 0}), {.40f, .50f, .23f}, shirt, .08f);                              // dada & perut
      if (s.jacket) { pBoxB(m, M4::T({0, 1.1f, 0}), {.42f, .2f, .25f}, V3(shirt.x * .8f, shirt.y * .8f, shirt.z * .8f), .05f); }
      for (int sd = -1; sd <= 1; sd += 2) pSph(m, M4::T({sd * .235f, 1.46f, 0}), {.075f, .075f, .075f}, shirt, 6);                // bahu
      pCyl(m, M4::T({0, 1.56f, 0}), .05f, .055f, .1f, 8, false, 0, 2 * PI, skin);                                             // leher
      pSph(m, M4::T({0, 1.69f, 0}), {.105f, .12f, .11f}, skin, 8);                                                             // kepala
      for (int sd = -1; sd <= 1; sd += 2) { pSph(m, M4::T({sd * .04f, 1.70f, .095f}), {.014f, .016f, .012f}, V3(.08f, .06f, .06f), 4); pSph(m, M4::T({sd * .108f, 1.68f, 0}), {.02f, .03f, .02f}, skin, 4); }
      pSph(m, M4::T({0, 1.675f, .115f}), {.018f, .022f, .02f}, V3(skin.x * .93f, skin.y * .88f, skin.z * .85f), 4);           // hidung
      pSph(m, M4::T({0, 1.75f, -.015f}), {.112f, .095f, .12f}, hair, 8);                                                       // rambut
      if (s.longHair) pBoxB(m, M4::T({0, 1.58f, -.09f}), {.2f, .3f, .07f}, hair, .03f);
      if (s.cap) { pCyl(m, M4::T({0, 1.78f, 0}), .108f, .115f, .06f, 10, false, 0, 2 * PI, V3(.9f, .2f, .2f)); pBox(m, M4::T({0, 1.76f, .13f}), {.16f, .015f, .09f}, V3(.9f, .2f, .2f)); }
      g.upload(h.torso, m); }
    for (int sd = 0; sd < 2; sd++) {
        { Mesh m; limb(m, I, .052f, .045f, .28f, shirt); pSph(m, I, {.055f, .055f, .055f}, shirt, 6); g.upload(h.armU[sd], m); }
        { Mesh m; limb(m, I, .044f, .036f, .25f, s.jacket ? shirt : skin); pSph(m, M4::T({0, -.265f, 0}), {.042f, .048f, .042f}, skin, 6); g.upload(h.armF[sd], m); }
        { Mesh m; limb(m, I, .08f, .062f, .46f, pants); pSph(m, I, {.08f, .08f, .08f}, pants, 6); g.upload(h.legU[sd], m); }
        { Mesh m; limb(m, I, .06f, .046f, .42f, pants); pSph(m, I, {.058f, .058f, .058f}, pants, 6); pBoxB(m, M4::T({0, -.45f, .05f}), {.1f, .08f, .26f}, shoe, .025f); g.upload(h.legF[sd], m); }
    }
    if (s.helmet) { Mesh m; V3 hc = hexc(s.helmet); pSph(m, M4::T({0, 1.72f, -.005f}), {.14f, .13f, .15f}, hc, 8); pBox(m, M4::T({0, 1.7f, .13f}), {.18f, .05f, .05f}, V3(.05f, .07f, .1f)); pSph(m, M4::T({0, 1.7f, .105f}), {.11f, .04f, .06f}, V3(.1f, .14f, .2f), 5); g.upload(h.helmet, m); }
    // LOD jauh: satu mesh statis berdiri
    { Mesh m; m.append(Mesh()); 
      pBoxB(m, M4::T({0, 1.25f, 0}), {.42f, .72f, .24f}, shirt, .06f); pSph(m, M4::T({0, 1.7f, 0}), {.11f, .13f, .11f}, skin, 5); pSph(m, M4::T({0, 1.75f, -.01f}), {.115f, .1f, .12f}, hair, 5);
      for (int sd = -1; sd <= 1; sd += 2) { pBox(m, M4::T({sd * .1f, .48f, 0}), {.15f, .96f, .17f}, pants); pBox(m, M4::T({sd * .3f, 1.18f, 0}), {.1f, .6f, .12f}, shirt); }
      g.upload(h.lod, m); }
    h.ok = true;
}
void releaseHuman(Gfx& g, HumanGfx& h) {
    g.release(h.torso); g.release(h.helmet); g.release(h.lod); for (int i = 0; i < 2; i++) { g.release(h.armU[i]); g.release(h.armF[i]); g.release(h.legU[i]); g.release(h.legF[i]); } h.ok = false;
}
void buildProps(Gfx& g, Gpu& cup, Gpu& bun, Gpu& sS, Gpu& sM, Gpu& sL) {
    { Mesh m; pCyl(m, M4::T({0, -.02f, .03f}), .036f, .028f, .09f, 8, false, 0, 2 * PI, V3(.95f, .95f, .98f)); pCyl(m, M4::T({0, .018f, .03f}), .03f, .03f, .01f, 8, false, 0, 2 * PI, V3(.35f, .2f, .1f)); g.upload(cup, m); }
    { Mesh m; pSph(m, M4::T({0, -.03f, .04f}), {.055f, .04f, .05f}, V3(.85f, .6f, .3f), 6); pSph(m, M4::T({0, -.02f, .04f}), {.05f, .018f, .045f}, V3(.45f, .25f, .1f), 6); g.upload(bun, m); }
    auto sh = [&](Gpu& gp, float r) { Mesh m; pDisc(m, M4::T({0, .05f, 0}) * M4::RX(-PI / 2), r, V3(0, 0, 0), .55f, 0, 20); g.upload(gp, m); };
    sh(sS, .75f); sh(sM, 1.25f); sh(sL, 2.7f);
}

// ---------------------------------------------------------------- pose animasi
Pose poseFor(Anim a, float ph, float t, float steer) {
    Pose p; float s = std::sin(ph), c = std::cos(ph);
    switch (a) {
    case A_IDLE: { float b = std::sin(t * 1.7f); p.ar[0] = .06f + .03f * b; p.ar[1] = .06f - .03f * b; p.el[0] = p.el[1] = .12f; p.sway = .02f * std::sin(t * .9f); p.bob = .004f * b; break; }
    case A_TALK: { p.ar[0] = .06f; p.el[0] = .15f; p.ar[1] = .9f + .35f * std::sin(t * 4.3f); p.el[1] = .9f + .4f * std::sin(t * 3.1f); p.lean = .04f * std::sin(t * 2.2f); break; }
    case A_WALK: {
        p.th[0] = .52f * s; p.th[1] = -.52f * s; p.kn[0] = std::max(0.f, -c) * .8f + .08f; p.kn[1] = std::max(0.f, c) * .8f + .08f;
        p.ar[0] = -.45f * s; p.ar[1] = .45f * s; p.el[0] = .25f + .2f * std::max(0.f, -s); p.el[1] = .25f + .2f * std::max(0.f, s);
        p.bob = std::fabs(s) * .035f - .02f; p.twist = .1f * s; p.lean = .05f; break; }
    case A_RUN: {
        p.th[0] = .95f * s; p.th[1] = -.95f * s; p.kn[0] = std::max(0.f, -c) * 1.5f + .2f; p.kn[1] = std::max(0.f, c) * 1.5f + .2f;
        p.ar[0] = -.9f * s; p.ar[1] = .9f * s; p.el[0] = 1.25f; p.el[1] = 1.25f; p.bob = std::fabs(c) * .07f - .03f; p.twist = .18f * s; p.lean = .28f; break; }
    case A_EAT: {
        float u = .5f + .5f * std::sin(t * 4.2f);                                       // tangan naik-turun ke mulut
        p.ar[0] = .3f + 1.0f * u; p.el[0] = .5f + 1.5f * u; p.ar[1] = .7f; p.el[1] = 1.2f; p.prop = PR_BUN; p.nod = u * .08f; p.lean = .05f + u * .05f; p.bob = -.01f; break; }
    case A_DRINK: {
        float u = .5f + .5f * std::sin(t * 2.4f - 1.2f);
        p.ar[0] = .5f + 1.0f * u; p.el[0] = .8f + 1.1f * u; p.ar[1] = .1f; p.el[1] = .2f; p.prop = PR_CUP; p.lean = -.04f - u * .1f; break; }
    case A_RIDE: {                                                                      // duduk di motor: paha maju, lutut tekuk, tangan ke setang
        p.th[0] = p.th[1] = 1.0f; p.kn[0] = p.kn[1] = 1.2f; p.ar[0] = 1.45f - steer * .1f; p.ar[1] = 1.45f + steer * .1f; p.el[0] = p.el[1] = .6f; p.lean = .8f; p.twist = steer * .1f; p.bob = -.06f; p.helm = true; break; }
    case A_KO: { p.ar[0] = .1f; p.ar[1] = -.2f; p.th[0] = .08f; p.th[1] = -.1f; p.kn[0] = .1f; p.kn[1] = .2f; break; }
    }
    return p;
}
void blendPose(Pose& c, const Pose& t, float k) {
    auto L = [&](float& a, float b) { a += (b - a) * k; };
    for (int i = 0; i < 2; i++) { L(c.th[i], t.th[i]); L(c.kn[i], t.kn[i]); L(c.ar[i], t.ar[i]); L(c.el[i], t.el[i]); }
    L(c.lean, t.lean); L(c.twist, t.twist); L(c.bob, t.bob); L(c.nod, t.nod); L(c.sway, t.sway); c.prop = t.prop; c.helm = t.helm;
}

void drawHuman(Gfx& g, const HumanGfx& h, const Gpu& cup, const Gpu& bun, const M4& root, const Pose& p, bool lod) {
    if (!h.ok) return;
    if (lod) { g.draw(h.lod, root); return; }
    M4 body = root * M4::T({0, p.bob, 0});
    M4 up = body * M4::T({0, .95f, 0}) * M4::RX(p.lean + p.nod) * M4::RY(p.twist) * M4::RZ(p.sway) * M4::T({0, -.95f, 0});     // tubuh atas berputar di pinggul
    g.draw(h.torso, up); if (p.helm && h.helmet.ok()) g.draw(h.helmet, up);
    for (int sd = 0; sd < 2; sd++) {
        float sx = sd == 0 ? -1.f : 1.f;
        M4 hip = body * M4::T({sx * .095f, .95f, 0}) * M4::RX(-p.th[sd]); g.draw(h.legU[sd], hip);
        M4 kn = hip * M4::T({0, -.46f, 0}) * M4::RX(p.kn[sd]); g.draw(h.legF[sd], kn);
        M4 sh = up * M4::T({sx * .245f, 1.46f, 0}) * M4::RX(-p.ar[sd]) * M4::RZ(sx * .06f); g.draw(h.armU[sd], sh);
        M4 el = sh * M4::T({0, -.28f, 0}) * M4::RX(-p.el[sd]); g.draw(h.armF[sd], el);
        if (sd == 1 && p.prop == PR_CUP) g.draw(cup, el * M4::T({0, -.27f, 0}));
        if (sd == 1 && p.prop == PR_BUN) g.draw(bun, el * M4::T({0, -.27f, 0}));
    }
}
