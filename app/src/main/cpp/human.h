// Manusia berartikulasi (player + NPC): badan, lengan 2 ruas, kaki 2 ruas; animasi jalan, lari, makan, minum, duduk di motor, bicara.
#pragma once
#include "gfx.h"

struct HumanStyle { uint32_t shirt = 0xe74c3c, pants = 0x2b3a52, skin = 0xffd9b0, hair = 0x2a2018, shoe = 0x1b1b1f; bool longHair = false, cap = false, jacket = false; uint32_t helmet = 0; };
struct HumanGfx { Gpu torso, armU[2], armF[2], legU[2], legF[2], helmet, lod; bool ok = false; };
enum Anim { A_IDLE, A_WALK, A_RUN, A_EAT, A_DRINK, A_RIDE, A_TALK, A_KO };
enum Prop { PR_NONE, PR_CUP, PR_BUN };
struct Pose { float th[2] = {0, 0}, kn[2] = {0, 0}, ar[2] = {0, 0}, el[2] = {.15f, .15f}, lean = 0, twist = 0, bob = 0, nod = 0, sway = 0; int prop = PR_NONE; bool helm = false; };

void buildHuman(Gfx& g, HumanGfx& h, const HumanStyle& s);
void releaseHuman(Gfx& g, HumanGfx& h);
void buildProps(Gfx& g, Gpu& cup, Gpu& bun, Gpu& shadowS, Gpu& shadowM, Gpu& shadowL);
Pose poseFor(Anim a, float phase, float actT, float steer = 0);               // pose target untuk animasi
void blendPose(Pose& cur, const Pose& tgt, float k);                          // k = 0..1 per frame
void drawHuman(Gfx& g, const HumanGfx& h, const Gpu& cup, const Gpu& bun, const M4& root, const Pose& p, bool lod = false);
