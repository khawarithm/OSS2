#include "gfx.h"
#include <GLES3/gl3.h>
#include "font.h"
#include "texgen.h"
#include <cstdio>

static const char* VS3 = R"(#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC; layout(location=3) in float aM;
uniform mat4 uVP; uniform mat4 uM; uniform vec3 uEye;
out vec4 vC; out vec3 vN; out vec3 vW; out float vD; flat out float vM;
void main(){ vec4 w = uM * vec4(aP,1.0); vN = mat3(uM) * aN; vC = aC; vW = w.xyz; vM = aM; vD = length(w.xyz - uEye); gl_Position = uVP * w; })";

// Fragment: tekstur triplanar dari tekstur array prosedural, cahaya hemisfer + matahari, kilap (specular), jalan basah saat hujan,
// jendela menyala malam hari, dan GRADING PER DISTRIK (bobot zona dihitung dari posisi dunia dengan transisi halus di perbatasan).
static const char* FS3 = R"(#version 300 es
precision highp float;
precision mediump sampler2DArray;
in vec4 vC; in vec3 vN; in vec3 vW; in float vD; flat in float vM; out vec4 o;
uniform vec3 uSun; uniform vec3 uSunC; uniform vec3 uAmb; uniform vec3 uGnd; uniform vec3 uFog; uniform float uFogN; uniform float uFogF;
uniform float uUnlit; uniform float uTime; uniform float uNight; uniform float uWet; uniform float uAlpha; uniform float uStatic; uniform vec3 uEye;
uniform sampler2DArray uTex;

float h21(vec2 p){ p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float vn(vec2 p){ vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
  return mix(mix(h21(i), h21(i + vec2(1.0, 0.0)), f.x), mix(h21(i + vec2(0.0, 1.0)), h21(i + vec2(1.0, 1.0)), f.x), f.y); }
vec2 matScale(int m){
  if (m == 1) return vec2(0.25, 0.25);     // aspal: 4 m
  if (m == 2) return vec2(0.5, 0.5);       // paving 2 m
  if (m == 3) return vec2(0.3, 0.3);
  if (m == 4) return vec2(0.3, 0.3);
  if (m == 5) return vec2(0.8, 0.8);       // bata 1.25 m
  if (m == 6) return vec2(0.4, 0.4);
  if (m == 7) return vec2(0.8, 0.8);
  if (m == 8) return vec2(0.7, 0.7);
  if (m == 9) return vec2(0.5, 0.5);
  if (m == 10) return vec2(0.3125, 0.28);  // fasad: modul 3.2 m x 3.6 m
  if (m == 11) return vec2(0.12, 0.12);
  return vec2(0.2, 0.2);
}
vec4 triTex(float layer, vec3 p, vec3 n, vec2 sc){
  vec3 b = pow(abs(n), vec3(4.0)); b /= (b.x + b.y + b.z + 1e-5);
  vec4 cx = texture(uTex, vec3(p.z * sc.x, p.y * sc.y, layer));
  vec4 cy = texture(uTex, vec3(p.x * sc.x, p.z * sc.y, layer));
  vec4 cz = texture(uTex, vec3(p.x * sc.x, p.y * sc.y, layer));
  return cx * b.x + cy * b.y + cz * b.z;
}
float sm(float a, float b, float x){ return smoothstep(a, b, x); }
#define MIX6(a0,a1,a2,a3,a4,a5) (w0*(a0) + w1*(a1) + w2*(a2) + w3*(a3) + w4*(a4) + w5*(a5))

void main(){
  vec3 N = normalize(vN); if (!gl_FrontFacing) N = -N;
  vec3 V = normalize(uEye - vW);
  int m = int(vM + 0.5);
  vec3 base = vC.rgb; float spec = 0.10; float emis = 0.0; vec3 emisC = vec3(0.0); bool glass = false;

  // ---- bobot distrik (inti, perumahan, industri, kumuh, pantai, arena) ----
  float x = vW.x, z = vW.z;
  float inX = sm(-258.0, -222.0, x) * (1.0 - sm(270.0, 306.0, x));
  float zOK = sm(-258.0, -222.0, z);
  float w4 = 1.0 - zOK;                                                   // pantai
  float w0 = inX * zOK * (1.0 - sm(270.0, 306.0, z));                     // kota inti
  float w3 = inX * zOK * sm(270.0, 306.0, z);                             // kumuh
  float w2 = (1.0 - sm(-258.0, -222.0, x)) * zOK;                         // industri
  float w1 = sm(270.0, 306.0, x) * zOK;                                   // perumahan
  float wa = sm(2900.0, 3000.0, x);
  float ws = w0 + w1 + w2 + w3 + w4 + 1e-4; float k = (1.0 - wa) / ws;
  w0 *= k; w1 *= k; w2 *= k; w3 *= k; w4 *= k; float w5 = wa;

  if (m > 0 && uUnlit < 0.5) {
    vec4 t = triTex(float(m), vW, N, matScale(m));
    base *= t.rgb * 1.22;
    if (m == 10) {                                                        // fasad: kaca jendela (alpha = mask), menyala malam hari
      glass = t.a > 0.5;
      if (glass) {
        vec2 cell = floor(vec2((vW.x + vW.z) * 0.3125, vW.y * 0.28)); float hh = h21(cell + 7.0);
        float fres = pow(1.0 - clamp(dot(N, V), 0.0, 1.0), 3.0);
        base = mix(vec3(0.10, 0.15, 0.22), uFog * 0.9, fres * 0.7);
        float on = step(0.5 - uNight * 0.2, hh) * uNight; emis = on; emisC = mix(vec3(1.0, 0.82, 0.5), vec3(0.75, 0.9, 1.0), step(0.78, h21(cell + 3.0)));
        spec = 0.6;
      }
    } else if (m == 1) { spec = 0.05 + uWet * 0.75; base *= 1.0 - 0.32 * uWet; }
    else if (m == 2) { spec = 0.04 + uWet * 0.4; base *= 1.0 - 0.2 * uWet; }
    else if (m == 9) { spec = 0.3; }
    else if (m == 7) { spec = 0.08; }
    else if (m == 11) {                                                   // air: gelombang bergerak + pantulan langit + kilau matahari
      float a = x * 0.9 + uTime * 1.3, b = z * 1.1 - uTime * 1.7, c2 = (x + z) * 1.9 + uTime * 2.1;
      N = normalize(vec3(0.10 * cos(a) + 0.05 * cos(c2), 1.0, 0.10 * cos(b) + 0.05 * cos(c2)));
      float fres = pow(1.0 - clamp(dot(N, V), 0.0, 1.0), 3.0);
      float foam = smoothstep(0.78, 0.95, vn(vec2(x, z) * 0.35 + vec2(uTime * 0.25, 0.0)));
      base = mix(base, vec3(0.06, 0.40, 0.80), 0.6); base = mix(base, uFog * 1.05, fres * 0.5) + vec3(foam * 0.12); spec = 1.4;
    }
  }
  if (uStatic > 0.5) {
    float nn = vn(vW.xz * 0.35 + vW.y * 0.2);
    float gr = MIX6(0.04, 0.06, 0.34, 0.5, 0.05, 0.0);                  // kotoran per distrik
    base *= 1.0 - gr * (0.25 + nn * 0.7);
    float side = 1.0 - abs(N.y);
    float stk = vn(vec2((vW.x + vW.z) * 2.2, vW.y * 0.18));
    base *= 1.0 - gr * 0.55 * side * smoothstep(0.55, 1.0, stk) * (1.0 - clamp(vW.y / 9.0, 0.0, 1.0));
    base = mix(base, base * vec3(1.15, 0.78, 0.55), MIX6(0.0, 0.0, 0.1, 0.45, 0.0, 0.0) * side * smoothstep(0.62, 0.9, vn(vW.xy * 0.6 + vW.zy * 0.6)));   // karat
    base *= mix(0.62, 1.0, smoothstep(0.0, 2.8, vW.y)) * side + (1.0 - side);                                  // AO dasar dinding
  }

  // ---- cahaya ----
  float ndl = dot(N, uSun); float dif = max(ndl, 0.0);
  vec3 amb = mix(uGnd, uAmb, N.y * 0.5 + 0.5);
  vec3 lit = base * (amb + dif * uSunC);
  vec3 H = normalize(uSun + V); float sp = pow(max(dot(N, H), 0.0), 56.0) * spec * (0.3 + 0.7 * dif);
  lit += uSunC * sp;
  float rim = pow(1.0 - clamp(dot(N, V), 0.0, 1.0), 3.0);
  lit += uFog * rim * 0.06 * (1.0 - uNight * 0.6);
  if (uWet > 0.01 && (m == 1 || m == 2)) lit += uFog * 0.22 * uWet * pow(1.0 - clamp(dot(N, V), 0.0, 1.0), 2.0);   // pantulan langit di jalan basah
  vec3 col = mix(lit, vC.rgb, uUnlit);
  col += emisC * emis * 0.95;

  // ---- grading distrik ----
  vec3 tint = MIX6(vec3(0.95, 1.0, 1.08), vec3(1.08, 1.03, 0.9), vec3(1.05, 0.97, 0.86), vec3(1.1, 0.95, 0.78), vec3(1.02, 1.07, 1.06), vec3(1.0, 0.86, 1.22));
  float sat = MIX6(1.0, 1.14, 0.7, 0.82, 1.22, 1.4);
  float lum = dot(col, vec3(0.299, 0.587, 0.114));
  col *= tint; col = mix(vec3(lum), col, sat);
  // malam: inti = neon biru-ungu, industri/kumuh = lampu natrium oranye, perumahan = hangat, pantai = biru bulan, arena = magenta
  vec3 nightC = MIX6(vec3(0.06, 0.07, 0.16), vec3(0.09, 0.06, 0.03), vec3(0.14, 0.08, 0.02), vec3(0.11, 0.07, 0.03), vec3(0.02, 0.06, 0.12), vec3(0.13, 0.02, 0.16));
  col += nightC * uNight * (0.35 + 0.65 * smoothstep(0.0, 40.0, 40.0 - vD * 0.5)) * (1.0 - uUnlit);
  // butir film (kumuh/industri) + scanline neon halus (arena)
  float grain = (h21(gl_FragCoord.xy + uTime) - 0.5);
  col += grain * MIX6(0.0, 0.0, 0.03, 0.055, 0.0, 0.0);
  col *= 1.0 + w5 * 0.12 * sin(vW.x * 0.9 + uTime * 2.0);
  col = col / (1.0 + max(col - 0.85, 0.0) * 0.9);                        // bahu highlight lembut

  vec3 fogC = uFog * MIX6(vec3(1.0, 1.0, 1.04), vec3(1.04, 1.0, 0.96), vec3(1.0, 0.95, 0.9), vec3(0.96, 0.94, 0.86), vec3(1.0, 1.05, 1.05), vec3(1.0, 0.85, 1.1));
  float f = clamp((vD - uFogN) / (uFogF - uFogN), 0.0, 1.0); f = f * f * (3.0 - 2.0 * f);
  o = vec4(mix(col, fogC, f), vC.a * uAlpha);
})";

static const char* VS2 = R"(#version 300 es
layout(location=0) in vec2 aP; layout(location=1) in vec2 aT; layout(location=2) in vec4 aC;
uniform vec2 uSize; out vec2 vT; out vec4 vC;
void main(){ vT = aT; vC = aC; gl_Position = vec4(aP.x / uSize.x * 2.0 - 1.0, 1.0 - aP.y / uSize.y * 2.0, 0.0, 1.0); })";
static const char* FS2 = R"(#version 300 es
precision mediump float;
in vec2 vT; in vec4 vC; out vec4 o; uniform sampler2D uTex;
void main(){ o = vec4(vC.rgb, vC.a * texture(uTex, vT).r); })";

static unsigned compile(unsigned type, const char* src) {
    unsigned s = glCreateShader(type); glShaderSource(s, 1, &src, nullptr); glCompileShader(s);
    int ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(s, 1024, nullptr, log); std::fprintf(stderr, "shader: %s\n", log); }
    return s;
}
static unsigned link(const char* vs, const char* fs) {
    unsigned p = glCreateProgram(); glAttachShader(p, compile(GL_VERTEX_SHADER, vs)); glAttachShader(p, compile(GL_FRAGMENT_SHADER, fs));
    glLinkProgram(p); return p;
}

void Gfx::init() {
    prog3 = link(VS3, FS3); prog2 = link(VS2, FS2);
    auto U = [&](const char* n) { return glGetUniformLocation(prog3, n); };
    uVP = U("uVP"); uM = U("uM"); uEye = U("uEye"); uSun = U("uSun"); uSunC = U("uSunC"); uAmb = U("uAmb"); uGnd = U("uGnd"); uFog = U("uFog"); uFogN = U("uFogN"); uFogF = U("uFogF");
    uUnlit = U("uUnlit"); uTime = U("uTime"); uNight = U("uNight"); uWet = U("uWet"); uAlpha = U("uAlpha"); uStatic = U("uStatic"); uTex = U("uTex");
    u2Size = glGetUniformLocation(prog2, "uSize"); u2Tex = glGetUniformLocation(prog2, "uTex");
    // atlas font 16x8 sel (8x8 px): sel 0 = blok putih untuk bentuk polos
    unsigned char px[128 * 64]; std::memset(px, 0, sizeof px);
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) px[y * 128 + x] = 255;
    for (int c = 33; c < 128; c++) {
        const char* const* gl = fontGlyph((char)c); if (!gl) continue;
        int cx = (c % 16) * 8, cy = (c / 16) * 8;
        for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (gl[r][k] == '#') px[(cy + r) * 128 + cx + k] = 255;
    }
    glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 128, 64, 0, GL_RED, GL_UNSIGNED_BYTE, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // tekstur array prosedural (aspal, bata, atap, fasad, air, ...) + mipmap
    std::vector<uint8_t> tx; genTextures(tx);
    glGenTextures(1, &texArr); glBindTexture(GL_TEXTURE_2D_ARRAY, texArr);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, TEX_SIZE, TEX_SIZE, MT_COUNT, 0, GL_RGBA, GL_UNSIGNED_BYTE, tx.data());
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glBindTexture(GL_TEXTURE_2D, tex);
    glGenVertexArrays(1, &vao2); glGenBuffers(1, &vbo2);
    glBindVertexArray(vao2); glBindBuffer(GL_ARRAY_BUFFER, vbo2);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 8 * 4, (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(2 * 4));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 8 * 4, (void*)(4 * 4));
    glBindVertexArray(0);
}

void Gfx::resize(int w, int h) { W = w; H = h; glViewport(0, 0, w, h); }

void Gfx::begin3D(const M4& view, const M4& proj, V3 eye, const Env& e) {
    glDisable(GL_SCISSOR_TEST);
    glClearColor(e.clear.x, e.clear.y, e.clear.z, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glDepthMask(GL_TRUE);
    glUseProgram(prog3); vp = proj * view;
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D_ARRAY, texArr); glUniform1i(uTex, 0);
    glUniformMatrix4fv(uVP, 1, GL_FALSE, vp.m);
    glUniform3f(uEye, eye.x, eye.y, eye.z); glUniform3f(uSun, e.sun.x, e.sun.y, e.sun.z); glUniform3f(uSunC, e.sunC.x, e.sunC.y, e.sunC.z);
    glUniform3f(uAmb, e.amb.x, e.amb.y, e.amb.z); glUniform3f(uGnd, e.gnd.x, e.gnd.y, e.gnd.z);
    glUniform3f(uFog, e.fog.x, e.fog.y, e.fog.z); glUniform1f(uFogN, e.fogN); glUniform1f(uFogF, e.fogF);
    glUniform1f(uTime, e.time); glUniform1f(uNight, e.night); glUniform1f(uWet, e.wet); glUniform1f(uAlpha, 1); glUniform1f(uStatic, 0);
}
void Gfx::setStatic(bool s) { glUniform1f(uStatic, s ? 1.f : 0.f); }

void Gfx::upload(Gpu& g, const Mesh& m) {
    if (m.empty()) { release(g); return; }
    if (!g.vao) { glGenVertexArrays(1, &g.vao); glGenBuffers(1, &g.vbo); glGenBuffers(1, &g.ebo); }
    glBindVertexArray(g.vao); glBindBuffer(GL_ARRAY_BUFFER, g.vbo);
    glBufferData(GL_ARRAY_BUFFER, (long)(m.v.size() * sizeof(Vtx)), m.v.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (long)(m.i.size() * 4), m.i.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)24);
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)40);
    glBindVertexArray(0); g.n = (int)m.i.size();
}
void Gfx::release(Gpu& g) {
    if (g.vao) { glDeleteVertexArrays(1, &g.vao); glDeleteBuffers(1, &g.vbo); glDeleteBuffers(1, &g.ebo); }
    g = Gpu();
}
void Gfx::draw(const Gpu& g, const M4& model, float unlit, bool additive, float alpha) {
    if (!g.ok()) return;
    glUniformMatrix4fv(uM, 1, GL_FALSE, model.m); glUniform1f(uUnlit, unlit); glUniform1f(uAlpha, alpha);
    if (additive) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE); }
    else if (alpha < 0.999f) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); }
    glBindVertexArray(g.vao); glDrawElements(GL_TRIANGLES, g.n, GL_UNSIGNED_INT, nullptr); glBindVertexArray(0);
    if (additive || alpha < 0.999f) { glDisable(GL_BLEND); glDepthMask(GL_TRUE); }
    if (alpha != 1) glUniform1f(uAlpha, 1);
}

// ---------------------------------------------------------------- 2D
void Gfx::begin2D() {
    glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(prog2); glUniform2f(u2Size, (float)W, (float)H); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex); glUniform1i(u2Tex, 0);
    q.clear(); limL = 0; limR = (float)W;
}
void Gfx::vtx(float x, float y, float r, float g, float b, float a) { const float v[8] = {x, y, 4.f / 128, 4.f / 64, r, g, b, a}; q.insert(q.end(), v, v + 8); }
void Gfx::quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, float r, float g, float b, float a) {
    float v[6][8] = {{x, y, u0, v0, r, g, b, a}, {x + w, y, u1, v0, r, g, b, a}, {x + w, y + h, u1, v1, r, g, b, a},
                     {x, y, u0, v0, r, g, b, a}, {x + w, y + h, u1, v1, r, g, b, a}, {x, y + h, u0, v1, r, g, b, a}};
    for (auto& k : v) q.insert(q.end(), k, k + 8);
    if (q.size() > 8 * 6 * 1500) flush2D();
}
void Gfx::rect(float x, float y, float w, float h, float r, float g, float b, float a) { quad(x, y, w, h, 3.f / 128, 3.f / 64, 5.f / 128, 5.f / 64, r, g, b, a); }
void Gfx::rectG(float x, float y, float w, float h, const float* t, const float* bt) {
    const float u = 4.f / 128, v = 4.f / 64;
    float vv[6][8] = {{x, y, u, v, t[0], t[1], t[2], t[3]}, {x + w, y, u, v, t[0], t[1], t[2], t[3]}, {x + w, y + h, u, v, bt[0], bt[1], bt[2], bt[3]},
                      {x, y, u, v, t[0], t[1], t[2], t[3]}, {x + w, y + h, u, v, bt[0], bt[1], bt[2], bt[3]}, {x, y + h, u, v, bt[0], bt[1], bt[2], bt[3]}};
    for (auto& k : vv) q.insert(q.end(), k, k + 8);
    if (q.size() > 8 * 6 * 1500) flush2D();
}
void Gfx::tri(float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a) {
    vtx(x0, y0, r, g, b, a); vtx(x1, y1, r, g, b, a); vtx(x2, y2, r, g, b, a); if (q.size() > 8 * 6 * 1500) flush2D();
}
void Gfx::disc(float cx, float cy, float rad, float r, float g, float b, float a, int seg) {
    for (int i = 0; i < seg; i++) {
        float a0 = 2 * PI * i / seg, a1 = 2 * PI * (i + 1) / seg;
        tri(cx, cy, cx + std::cos(a0) * rad, cy + std::sin(a0) * rad, cx + std::cos(a1) * rad, cy + std::sin(a1) * rad, r, g, b, a);
    }
}
void Gfx::ring(float cx, float cy, float rad, float th, float r, float g, float b, float a, int seg) {
    float ri = std::max(0.f, rad - th);
    for (int i = 0; i < seg; i++) {
        float a0 = 2 * PI * i / seg, a1 = 2 * PI * (i + 1) / seg, c0 = std::cos(a0), s0 = std::sin(a0), c1 = std::cos(a1), s1 = std::sin(a1);
        tri(cx + c0 * ri, cy + s0 * ri, cx + c0 * rad, cy + s0 * rad, cx + c1 * rad, cy + s1 * rad, r, g, b, a);
        tri(cx + c0 * ri, cy + s0 * ri, cx + c1 * rad, cy + s1 * rad, cx + c1 * ri, cy + s1 * ri, r, g, b, a);
    }
}
void Gfx::line(float x0, float y0, float x1, float y1, float th, float r, float g, float b, float a) {
    float dx = x1 - x0, dy = y1 - y0, l = std::sqrt(dx * dx + dy * dy); if (l < 1e-4f) return; float nx = -dy / l * th / 2, ny = dx / l * th / 2;
    tri(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, r, g, b, a); tri(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, r, g, b, a);
}
void Gfx::rrect(float x, float y, float w, float h, float rad, float r, float g, float b, float a) {
    rad = std::min(rad, std::min(w, h) / 2); if (rad < 1) { rect(x, y, w, h, r, g, b, a); return; }
    rect(x + rad, y, w - 2 * rad, h, r, g, b, a); rect(x, y + rad, rad, h - 2 * rad, r, g, b, a); rect(x + w - rad, y + rad, rad, h - 2 * rad, r, g, b, a);
    const int S = 6; float cxs[2] = {x + rad, x + w - rad}, cys[2] = {y + rad, y + h - rad};
    for (int cy2 = 0; cy2 < 2; cy2++) for (int cx2 = 0; cx2 < 2; cx2++) {
        float base = (cy2 == 0 ? (cx2 == 0 ? PI : 1.5f * PI) : (cx2 == 0 ? .5f * PI : 0.f));
        for (int i = 0; i < S; i++) { float a0 = base + (PI / 2) * i / S, a1 = base + (PI / 2) * (i + 1) / S;
            tri(cxs[cx2], cys[cy2], cxs[cx2] + std::cos(a0) * rad, cys[cy2] + std::sin(a0) * rad, cxs[cx2] + std::cos(a1) * rad, cys[cy2] + std::sin(a1) * rad, r, g, b, a); }
    }
}
float Gfx::fitScale(float x, float s, const std::string& str, float rt) const {
    float w = 0, cur = 0; for (char ch : str) { if (ch == '\n') { w = std::max(w, cur); cur = 0; } else cur += 6 * s; } w = std::max(w, cur);
    float avail = rt - x; return (w > avail && avail > 0 && w > 0) ? s * avail / w : s;
}
void Gfx::text(float x, float y, float s, const std::string& str0, float r, float g, float b, float a) {
    std::string str = str0; if (x < limL) x = limL;
    if (limR < 1e8f) { float k = fitScale(x, s, str, limR); if (k < s * .6f) { s *= .6f; int mc = std::max(1, (int)((limR - x) / (6 * s))); std::string o; int n = 0; for (char ch : str) { if (ch == '\n') { n = 0; o += ch; } else if (n++ < mc) o += ch; } str = o; } else s = k; }
    float cx = x;
    for (char ch : str) {
        if (ch == '\n') { cx = x; y += 9 * s; continue; }
        unsigned c = (unsigned char)ch; if (c >= 128) c = '?';
        if (c > 32 && fontGlyph((char)c)) {
            float u0 = (c % 16) * 8 / 128.f, v0 = (c / 16) * 8 / 64.f;
            quad(cx, y, 8 * s, 8 * s, u0, v0, u0 + 8 / 128.f, v0 + 8 / 64.f, r, g, b, a);
        }
        cx += 6 * s;
    }
}
void Gfx::textFit(float x, float y, float maxW, float s, const std::string& str, float r, float g, float b, float a) {
    float w = textW(str, s); if (w > maxW && w > 0) s *= maxW / w; text(x, y, s, str, r, g, b, a);
}
void Gfx::flush2D() {
    if (q.empty()) return;
    glBindVertexArray(vao2); glBindBuffer(GL_ARRAY_BUFFER, vbo2);
    glBufferData(GL_ARRAY_BUFFER, (long)(q.size() * 4), q.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (int)(q.size() / 8)); glBindVertexArray(0); q.clear();
}
void Gfx::clip(float x, float y, float w, float h) {
    flush2D(); glEnable(GL_SCISSOR_TEST);
    int ix = (int)std::max(0.f, x), iy = (int)std::max(0.f, H - (y + h)); glScissor(ix, iy, (int)std::max(0.f, w), (int)std::max(0.f, h));
}
void Gfx::unclip() { flush2D(); glDisable(GL_SCISSOR_TEST); }
void Gfx::end2D() { flush2D(); glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); }
