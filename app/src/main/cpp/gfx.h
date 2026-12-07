// Renderer OpenGL ES 3.0: mesh bertekstur prosedural (tekstur array + triplanar), shader per-distrik, kabut, serta batch 2D (UI + teks + bentuk)
#pragma once
#include <string>
#include <vector>
#include "core.h"

struct Gpu { unsigned vao = 0, vbo = 0, ebo = 0; int n = 0; bool ok() const { return n > 0; } };

// Lingkungan per frame (cahaya, kabut, waktu, hujan)
struct Env {
    V3 sun{0, 1, 0}, sunC{.75f, .75f, .75f}, amb{.6f, .6f, .65f}, gnd{.35f, .33f, .3f}, fog{.6f, .7f, .9f}, clear{.6f, .7f, .9f};
    float fogN = 70, fogF = 280, night = 0, wet = 0, time = 0;
};

struct Gfx {
    int W = 1, H = 1; float limL = 0, limR = 1e9f;
    void init();
    void resize(int w, int h);
    void begin3D(const M4& view, const M4& proj, V3 eye, const Env& e);
    void upload(Gpu& g, const Mesh& m);
    void release(Gpu& g);
    // unlit: 0 = berlampu, 1 = warna murni. additive: untuk cahaya (glow). alpha: pengali transparansi
    void draw(const Gpu& g, const M4& model, float unlit = 0, bool additive = false, float alpha = 1);
    void setStatic(bool s);          // true = geometri dunia (AO dasar, kotoran distrik); false = benda bergerak
    // ---- 2D ----
    void begin2D();
    void rect(float x, float y, float w, float h, float r, float g, float b, float a);
    void rectG(float x, float y, float w, float h, const float* top, const float* bot);                  // gradasi vertikal (rgba)
    void rrect(float x, float y, float w, float h, float rad, float r, float g, float b, float a);        // kotak sudut membulat
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a);
    void disc(float cx, float cy, float rad, float r, float g, float b, float a, int seg = 36);
    void ring(float cx, float cy, float rad, float thick, float r, float g, float b, float a, int seg = 48);
    void line(float x0, float y0, float x1, float y1, float thick, float r, float g, float b, float a);
    void text(float x, float y, float scale, const std::string& s, float r, float g, float b, float a = 1);
    void textFit(float x, float y, float maxW, float scale, const std::string& s, float r, float g, float b, float a = 1);   // mengecilkan agar muat maxW
    float textW(const std::string& s, float scale) const { return s.size() * 6 * scale; }
    void limit(float l, float r) { limL = l; limR = r; }   // batas kiri/kanan teks: teks otomatis diperkecil/dipotong agar tidak keluar
    float fitScale(float x, float s, const std::string& str, float r) const;
    void clip(float x, float y, float w, float h);   // gunting area (tidak ada yang tergambar di luar)
    void unclip();
    void end2D();
private:
    unsigned prog3 = 0, prog2 = 0, tex = 0, texArr = 0, vao2 = 0, vbo2 = 0;
    int uVP = -1, uM = -1, uEye = -1, uSun = -1, uSunC = -1, uAmb = -1, uGnd = -1, uFog = -1, uFogN = -1, uFogF = -1, uUnlit = -1, uTime = -1, uNight = -1, uWet = -1, uAlpha = -1, uStatic = -1, uTex = -1;
    int u2Size = -1, u2Tex = -1;
    M4 vp;
    std::vector<float> q;      // x y u v r g b a per verteks
    void flush2D();
    void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, float r, float g, float b, float a);
    void vtx(float x, float y, float r, float g, float b, float a);
};
