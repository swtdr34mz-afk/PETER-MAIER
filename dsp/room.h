/* SPDX-License-Identifier: MPL-2.0
 * The room: SAUNA's reverberator */
#pragma once
#include "wind.h"
namespace pk
{
inline float logmap(float x, float lo, float hi) { return lo * std::pow(hi / lo, clampf(x, 0.0f, 1.0f)); }
/* THE REVERBERATOR: a figure-of-eight plate tank (Dattorro's topology) - input diffusion, two cross-fed halves,
   their first allpasses swept by a slow sine AND a slow random wander (SPIN: the detuning that makes it full),
   highs damped inside the loop (TREBLE), lows kept or let go (BASS), SIZE scales every length and the decay. */
struct Reverb {
    static constexpr float BASE = 29761.0f;   /* the lengths below are in samples at this rate */
    Delay pre, in[4], ap1[2], d1[2], ap2[2], d2[2];
    float inG[4] = {0.75f, 0.75f, 0.625f, 0.625f};
    int inLen[4] = {142, 107, 379, 277};
    float k = 1.0f, scale = 1.0f, decay = 0.5f, hiA = 0.5f, loA = 0.01f, loKeep = 1.0f, bw = 0.9995f;
    float bwZ = 0.0f, damp[2] = {}, lo[2] = {}, fb[2] = {};
    float ph[2] = {0.0f, 0.37f}, rate = 0.0f, depth = 0.0f, wander[2] = {}, wanderTo[2] = {}, energy = 0.0f;
    int quiet = 0, wanderTick = 0;
    bool asleep = true;
    Rng rng;
    float L1[2], Ld1[2], L2[2], Ld2[2];   /* the current lengths: they glide to the targets (SIZE turned: no clicks) */
    float tL1[2] = {}, tLd1[2] = {}, tL2[2] = {}, tLd2[2] = {}, tDecay = 0.5f, tDepth = 0.0f, tHiA = 0.5f, glide = 0.0001f;
    bool first = true;
    float tScale = 1.0f, sScale = 1.0f;
    void init(float sr)
    {
        k = sr / BASE;
        const float maxScale = 4.0f;
        pre.init((int)(0.12f * sr) + 8);
        for (int i = 0; i < 4; ++i)
            in[i].init((int)(inLen[i] * k * maxScale) + 8);
        const int a1[2] = {672, 908}, dd1[2] = {4453, 4217}, a2[2] = {1800, 2656}, dd2[2] = {3720, 3163};
        for (int s = 0; s < 2; ++s) {
            ap1[s].init((int)((a1[s] + 64) * k * maxScale) + 8);
            d1[s].init((int)(dd1[s] * k * maxScale) + 8);
            ap2[s].init((int)(a2[s] * k * maxScale) + 8);
            d2[s].init((int)(dd2[s] * k * maxScale) + 8);
        }
        rng.s = 0xdeadbeefu;
    }
    void clear()
    {
        pre.clear();
        for (auto &x : in)
            x.clear();
        for (int s = 0; s < 2; ++s) {
            ap1[s].clear();
            d1[s].clear();
            ap2[s].clear();
            d2[s].clear();
            damp[s] = lo[s] = fb[s] = 0.0f;
        }
        bwZ = 0.0f;
        energy = 0.0f;
        asleep = true;
    }
    void set(float sr, float size, float spin, float low, float high)
    {
        /* SIZE: from a small room to a cathedral and beyond (the original: 2.6 m .. 666 m) */
        scale = logmap(size, 0.4f, 3.9f);
        tScale = scale;
        float t60 = logmap(size, 0.5f, 45.0f);
        const float a1[2] = {672, 908}, dd1[2] = {4453, 4217}, a2[2] = {1800, 2656}, dd2[2] = {3720, 3163};
        float loop = 0.0f;
        for (int s = 0; s < 2; ++s) {
            tL1[s] = a1[s] * k * scale;
            tLd1[s] = dd1[s] * k * scale;
            tL2[s] = a2[s] * k * scale;
            tLd2[s] = dd2[s] * k * scale;
            loop += tL1[s] + tLd1[s] + tL2[s] + tLd2[s];
        }
        /* four decay multipliers per trip round the whole figure of eight */
        tDecay = std::min(std::pow(10.0f, -0.75f * loop / (t60 * sr)), 0.995f);
        tHiA = 1.0f - std::exp(-TAU * logmap(high, 1200.0f, 14000.0f) / sr);
        loA = 1.0f - std::exp(-TAU * 220.0f / sr);
        loKeep = 0.82f + 0.2f * low;   /* how much of the lows survives each pass, against the rest */
        rate = logmap(spin, 0.12f, 0.9f) / sr;
        tDepth = spin * 14.0f * k * std::sqrt(scale);
        glide = 1.0f - std::exp(-1.0f / (0.2f * sr));   /* (200 ms: like a tape slowing, never a jump) */
        if (first) {
            first = false;
            for (int s = 0; s < 2; ++s) {
                L1[s] = tL1[s];
                Ld1[s] = tLd1[s];
                L2[s] = tL2[s];
                Ld2[s] = tLd2[s];
            }
            decay = tDecay;
            sScale = tScale;
            depth = tDepth;
            hiA = tHiA;
        }
        bw = 1.0f - std::exp(-TAU * 11000.0f / sr);
    }
    static float allpass(Delay &d, float x, float len, float g)
    {
        float y = d.read(std::max(1.0f, len - 1.0f));
        float v = x + g * y;
        d.push(v);
        return y - g * v;
    }
    void run(float inL, float inR, float &oL, float &oR, float width)
    {
        /* the input: mono, band-limited, through four short diffusers */
        float x = 0.5f * (inL + inR);
        pre.push(x);
        x = pre.read(std::max(1.0f, 0.012f * k * BASE * std::min(sScale, 2.0f)));
        bwZ += bw * (x - bwZ);
        x = bwZ;
        for (int i = 0; i < 4; ++i)
            x = allpass(in[i], x, inLen[i] * k * std::min(sScale, 1.6f), inG[i]);
        /* SIZE, SPIN, TREBLE gliding */
        for (int s = 0; s < 2; ++s) {
            L1[s] += (tL1[s] - L1[s]) * glide;
            Ld1[s] += (tLd1[s] - Ld1[s]) * glide;
            L2[s] += (tL2[s] - L2[s]) * glide;
            Ld2[s] += (tLd2[s] - Ld2[s]) * glide;
        }
        decay += (tDecay - decay) * glide;
        sScale += (tScale - sScale) * glide;
        depth += (tDepth - depth) * glide;
        hiA += (tHiA - hiA) * glide;
        /* the slow movement */
        for (int s = 0; s < 2; ++s) {
            ph[s] += rate * (s ? 1.13f : 1.0f);
            if (ph[s] >= 1.0f)
                ph[s] -= 1.0f;
            wander[s] += 0.00003f * (wanderTo[s] - wander[s]);
        }
        if (++wanderTick >= 6000) {
            wanderTick = 0;
            for (float &w : wanderTo)
                w = rng.bi();
        }
        float e = 0.0f;
        float cross[2] = {fb[1], fb[0]};
        for (int s = 0; s < 2; ++s) {
            float m = depth * (0.6f * std::sin(TAU * ph[s]) + 0.4f * wander[s]);
            float t = x + cross[s];
            t = allpass(ap1[s], t, L1[s] + m + depth + 2.0f, -0.7f);
            d1[s].push(t);
            t = d1[s].read(Ld1[s] - 1.0f);
            damp[s] += hiA * (t - damp[s]);                    /* treble dies out */
            lo[s] += loA * (damp[s] - lo[s]);
            t = (damp[s] - lo[s]) + lo[s] * loKeep;          /* bass: kept or let go */
            t *= decay;
            t = allpass(ap2[s], t, L2[s], 0.5f);
            d2[s].push(t);
            fb[s] = clampf(d2[s].read(Ld2[s] - 1.0f) * decay, -3.0f, 3.0f);
            e += t * t;
        }
        energy += 0.001f * (e - energy);
        /* the output taps (scaled like the lines) */
        auto T = [&](Delay &d, float n) { return d.read(std::max(1.0f, n * k * sScale)); };
        float yl = T(d1[1], 266) + T(d1[1], 2974) - T(ap2[1], 1913) + T(d2[1], 1996) - T(d1[0], 1990) - T(ap2[0], 187) -
                   T(d2[0], 1066);
        float yr = T(d1[0], 353) + T(d1[0], 3627) - T(ap2[0], 1228) + T(d2[0], 2673) - T(d1[1], 2111) - T(ap2[1], 335) -
                   T(d2[1], 121);
        float mid = 0.5f * (yl + yr), side = 0.5f * (yl - yr) * width;
        oL = (mid + side) * 0.6f;
        oR = (mid - side) * 0.6f;
    }
};
/* THE GUARD: keeps the peaks below its ceiling and is not heard doing it. It looks 2 ms ahead, and it follows the loudest
 * peak of the last 40-80 ms instead of every single wave: a gain that trembles with the wave is distortion (1.0 scratched). */
struct Guard {
    std::vector<float> d[2]; int at = 0, count = 0, win = 1920; float now = 1, before = 1, to = 1, g = 1, rel = .0001f, ceil = .7f;
    void prepare(float sr, float ceiling) { d[0].assign((size_t)std::max(8.f, sr * .002f), 0.f); d[1] = d[0]; at = count = 0; win = (int)(sr * .04f); now = before = to = g = 1; rel = 1 - std::exp(-1 / (.30f * sr)); ceil = ceiling; }
    void clear() { std::fill(d[0].begin(), d[0].end(), 0.f); std::fill(d[1].begin(), d[1].end(), 0.f); }
    void run(float &l, float &r) {
        const float pk = std::max(std::fabs(l), std::fabs(r)), need = pk > ceil ? ceil / pk : 1.f; now = std::min(now, need); if (++count >= win) { count = 0; before = now; now = need; }
        const float want = std::min(now, before); to = want < to ? want : to + (want - to) * rel; g += (to - g) * .035f;
        std::swap(l, d[0][(size_t)at]); std::swap(r, d[1][(size_t)at]); if (++at >= (int)d[0].size()) at = 0; l *= g; r *= g; }
};
}
