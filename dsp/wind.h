/* SPDX-License-Identifier: MPL-2.0
 * PUSTEKUCHEN - the wind voice: one player, one tube. Computed air, no samples.
 * JET  (flutes): the air sheet leaves the lips, wavers with the sound in the tube, arrives late at the edge and
 *                tips in or out of it (tanh); its turbulence is part of the flow, so the noise is coloured by the tube.
 * REED (oboe):   a double reed on a cone. A cone behaves like a tube blown at a point near its tip: two delays. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
namespace pk
{
constexpr float PI = 3.14159265358979f, TAU = 6.28318530717959f;
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float ftanh(float x) { x = clampf(x, -4.5f, 4.5f); float q = x * x; return clampf(x * (27 + q) / (27 + 9 * q), -1.f, 1.f); }
inline float mtof(float m) { return 440.0f * std::exp2((m - 69.0f) / 12.0f); }
struct Rng { uint32_t s = 0x9e3779b9u; float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(int32_t)s * (1.0f / 2147483648.0f); } };
struct Delay {
    std::vector<float> b; uint32_t mask = 0, w = 0;
    void init(int n) { uint32_t k = 16; while ((int)k < n) k <<= 1; b.assign(k, 0.f); mask = k - 1; w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); }
    void push(float x) { b[w] = x; w = (w + 1) & mask; }
    float tap(int d) const { return b[(w - 1u - (uint32_t)d) & mask]; }
    float read(float d) const {
        d = std::max(d, 1.0f); int i = (int)d; float f = d - (float)i;
        float a = tap(i - 1), x = tap(i), y = tap(i + 1), z = tap(i + 2);
        float c1 = .5f * (y - a), c2 = a - 2.5f * x + 2 * y - .5f * z, c3 = .5f * (z - a) + 1.5f * (x - y);
        return ((c3 * f + c2) * f + c1) * f + x; }
};
struct Biquad {   /* peaking / RBJ */
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void peak(float hz, float q, float db, float sr) {
        float A = std::pow(10.f, db / 40), w = TAU * std::min(hz, sr * .45f) / sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al / A;
        b0 = (1 + al * A) / a0; b1 = -2 * c / a0; b2 = (1 - al * A) / a0; a1 = b1; a2 = (1 - al / A) / a0; }
    float run(float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};
/* what makes an instrument (and a register of it) */
enum { K_JETR,    /* jet travel time, share of the period */
       K_JETG,    /* how strongly the tube's sound moves the jet */
       K_OFF,     /* where the jet meets the edge (0 = straight on: odd overtones) */
       K_DRIVE,   /* flow into the tube */
       K_LOSS,    /* the tube's wall losses: low-pass in the loop, harmonics of the note */
       K_REFL,    /* what comes back from the open end */
       K_TURB,    /* turbulence in the jet (coloured by the tube) */
       K_AIR,     /* air heard directly at the lips */
       K_AIRHZ,   /* its brightness, Hz */
       K_RAD,     /* the open holes let highs out */
       K_F1, K_G1, K_F2, K_G2,   /* the body: two resonances, Hz and dB */
       K_BLOW,    /* what harder breath does: the jet tips further over the edge, the tone fills with overtones */
       K_END,     /* a flute sounds from both ends: the even overtones add up, the fundamental thins (fuller, hollower) */
       K_LEVEL, NK };
struct Tone { float k[NK]; int reed; };

struct Wind {
    float sr = 96000;
    Delay bore, bore2, jet;
    Rng rng;
    Tone t{};
    float f0 = 262, f0To = 262, corr = 1;            /* corr: the tuning table's length factor */
    float P = 0, PTo = 0, lz = 0, dcx = 0, dcy = 0, nz = 0, nz2 = 0, ah = 0, rl = 0, jr = .4f, hp1 = 0, hx = 0, reedZ = 0, q = 0, click = 0, lp6 = 0, lp7 = 0;
    float L = 100, LTo = 100, growl = 0;
    float cLoss = .5f, cNz = .1f, cRad = .1f, cHp = .99f, cGl = .01f, cTop = .5f, g[NK]{};
    Biquad e1, e2;
    void init(float s) { sr = s; bore.init((int)(s / 14)); bore2.init((int)(s / 14)); jet.init((int)(s / 14)); cGl = 1 - std::exp(-1 / (.006f * s)); }
    void clear() { bore.clear(); bore2.clear(); jet.clear(); P = PTo = lz = dcx = dcy = nz = nz2 = ah = rl = hp1 = hx = reedZ = q = click = lp6 = lp7 = 0; e1.z1 = e1.z2 = e2.z1 = e2.z2 = 0; }
    static float a1p(float hz, float sr) { return 1 - std::exp(-TAU * std::min(hz, sr * .45f) / sr); }
    /* every control step: pitch (Hz), breath 0..~1.2, embouchure -1..1 */
    void control(float hz, float breath, float emb, float lenCorr, bool snap) {
        f0 = hz; PTo = breath; corr = lenCorr;
        const float *k = t.k;
        for (int i = 0; i < NK; ++i) g[i] = k[i];
        cLoss = a1p(hz * k[K_LOSS] * (.75f + .5f * breath), sr);
        cNz = a1p(k[K_AIRHZ] * (.5f + .8f * breath), sr);
        cRad = a1p(1500, sr); cTop = a1p(9500, sr);
        cHp = std::exp(-TAU * hz * .25f / sr);
        /* harder breath: a faster jet, it arrives sooner (a good player covers the hole and holds the note) */
        jr = k[K_JETR] * (1 - .16f * emb) / (.86f + .2f * breath) * (1 - .12f * g[K_BLOW] * std::max(0.f, breath - .4f));
        LTo = sr / hz * corr;
        if (snap) { L = LTo; P = PTo; }
        e1.peak(k[K_F1], 1.3f, k[K_G1], sr); e2.peak(k[K_F2], 1.6f, k[K_G2], sr);
    }
    /* a finger closes a key: a small knock in the tube */
    void key(float a) { click = a; }
    float tick() {
        P += (PTo - P) * .004f;
        L += (LTo - L) * cGl;
        float w = rng.bi();
        nz += cNz * (w - nz); nz2 += cNz * (nz - nz2);
        float turb = nz2 * 4;
        click *= .9985f;
        float out;
        if (!t.reed) {
            float r = bore.read(L - 1);
            lz += cLoss * (r - lz); r = lz;
            jet.push(r);
            float eta = jet.read(std::max(1.f, L * jr - 1)) * g[K_JETG] + (g[K_OFF] + g[K_BLOW] * std::max(0.f, P - .4f)) + turb * g[K_TURB] * (.35f + P);
            q = ftanh(eta);
            float x = -g[K_DRIVE] * P * q;
            dcy = cHp * (dcy + x - dcx); dcx = x;
            float in = dcy + g[K_REFL] * r + click * w * .02f;
            in = ftanh(in * .5f) * 2;
            bore.push(in);
            out = in + g[K_END] * (.35f + .65f * P) * bore.read(L * .5f - 1);
        } else {
            float be = clampf(g[K_JETR], .04f, .45f);
            float d0 = bore.read(L * be - 1), d1 = bore2.read(L * (1 - be) - 1);
            lz += cLoss * (d0 - lz);
            float tmp = -g[K_REFL] * lz;
            float so = tmp - d1;
            float br = P * (.6f + .3f * g[K_BLOW]) * (1 + turb * g[K_TURB]) ;
            float pd = br - so;
            reedZ += .35f * (pd - reedZ);
            float rt = clampf(.62f + g[K_OFF] + g[K_JETG] * reedZ, -1.f, 1.f);
            bore2.push(tmp);
            float in = br - pd * rt - tmp + click * w * .02f;
            bore.push(ftanh(in * .5f) * 2);
            float heard = so + g[K_DRIVE] * (d0 - so);   /* at the reed / out of the bell */
            dcy = cHp * (dcy + heard - dcx); dcx = heard;
            q = rt; out = dcy;
        }
        /* outside: the holes radiate highs, the body colours, the air at the lips (it breathes with the flow) */
        rl += cRad * (out - rl);
        float s = out + g[K_RAD] * (out - rl);
        s = e2.run(e1.run(s));
        ah += .02f * (nz - ah);
        float air = (nz - ah) * g[K_AIR] * P * std::sqrt(P + .02f) * (1 + .6f * q);
        s = (s + air) * g[K_LEVEL];
        lp6 += cTop * (s - lp6); lp7 += cTop * (lp6 - lp7);
        return lp7;
    }
};
}
