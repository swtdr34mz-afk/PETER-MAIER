/* SPDX-License-Identifier: MPL-2.0
 * PETER MAIER - the pan flute player. The breathing, wandering soul of a held tone is that of the players in PUSTEKUCHEN, WUESTENWIND and HATSCHI; the instrument is another one:
 * - every tone has a pipe of its own, closed at the bottom: the odd overtones carry the sound, the even ones are nearly missing at the bottom (20 to 50 dB below their
 *   neighbours), nearer in the middle (10 to 20 dB) and level with them at the top (N. H. Fletcher, Acoustics of the panpipes, 2005)
 * - the breath rings in the pipe too: noise in humps on the odd overtones, never a flat hiss
 * - a tone begins with the breath hitting the edge, the twelfth speaks before the ground tone, deep pipes take longer
 * - a bound line goes from pipe to pipe: the old one rings out for a moment while the breath already fills the next. Nothing glides
 * - what is not in G major is a pipe tilted towards the lip: darker, veiled, a little unsteady */
#pragma once
#include "room.h"
namespace pm
{
namespace alive
{
using namespace pk;
enum { BARITONE, NA };
static const char *const NAME[NA] = {"BARITONE"};
static const int BOTTOM[NA] = {55};      /* G3, three octaves of pipes */
static const float SHIFT[NA] = {5};
constexpr int K = 48, CB = 64;
constexpr float WA = 2.0f, WB = 2.6f, WC = 5.5f, JM = 5.5f, EBB = .26f;      /* how far the overtones (slow, middle, fast, dB) and the pitch (cents) wander */
struct Seat { float centre = 0, perOctave = .45f, key = 57, most = .65f; float at(float k) const { return clampf(centre + clampf((k - key) / 12 * perOctave, -most, most), -.85f, .85f); } };
struct Sheet { float lv[K], ph[K], air[6]; };
inline float dB(float x) { return std::exp(x * .11512925f); }
/* 0 = the bottom note (slow broad air), 1 = the top (thin fast air) */
inline float height(int in, float key) { return clampf((key - BOTTOM[in]) / 36.f, 0, 1); }
/* the pipes stand in G major; the other keys are a pipe tilted towards the lip */
inline float meri(int in, float key) { static const float M[12] = {0, .55f, 0, .50f, 0, 0, .0f, 0, .55f, 0, .50f, 0}; const int k = (int)std::floor(key + .5f) - BOTTOM[in]; return ((k % 12) + 12) % 12 == 6 ? .55f : M[((k % 12) + 12) % 12]; }
/* one key's colour at one strength of breath */
inline void sheet(int in, float key, float dyn, float reed, Sheet &o, int) {
    const float h = clampf((key - BOTTOM[in]) / 36.f, -.35f, 1.1f), up = std::max(0.f, h), soft = 1 - dyn;
    for (int k = 0; k < K; ++k) {
        const int n = k + 1; const float oct = std::log2((float)n); float lv;
        /* the odd ones fall about 10 dB per octave at the bottom, blown strongly, and much faster higher up or softly */
        const float fallOff = 9.0f + 11.f * up + 6.5f * soft, bend = (.55f + 1.1f * up + .5f * soft) * std::max(0.f, (float)n - 5); lv = -fallOff * oct - bend;
        if (n == 3) lv += 2.2f * (1 - up) * dyn; if (n == 5) lv += 1.2f * (1 - up) * dyn;
        if (!(n & 1)) lv -= (n == 2 ? 21.f : 17.f) * std::pow(std::max(0.f, 1 - .92f * h), 1.25f) * (1 - .22f * dyn) - 1.5f * up;      /* the even ones: only as much as the breath misses the middle of the edge */
        o.lv[k] = std::max(lv, -110.f); o.ph[k] = std::fmod(2.4f * k * k + .7f * k, TAU); }
    /* EDGE: the breath meets the edge harder: the overtones between 900 and 2500 Hz step forward */
    { const float hz1 = mtof(key); for (int k = 1; k < K; ++k) { const float x = std::log2(hz1 * (float)(k + 1) / 1400.f) / 1.05f; o.lv[k] += (reed - .5f) * 16.f * std::exp(-x * x) * (.6f + .5f * dyn); } }
    static const float AIR[6] = {-40, -34, -30, -29.5f, -33.5f, -43}; for (int b = 0; b < 6; ++b) o.air[b] = AIR[b] - 2.f * up * (b < 3) + 2.f * up * (b > 3);
    float s = 1e-9f; for (int k = 0; k < K; ++k) s += std::pow(10.f, o.lv[k] / 10); s = 10 * std::log10(s); for (int k = 0; k < K; ++k) o.lv[k] -= s;
}
struct Band { float g = 0, k = 1, z1 = 0, z2 = 0; void set(float hz, float sr) { g = std::tan(PI * std::min(hz, sr * .4f) / sr); k = 1.0f; } float run(float x) { float hp = (x - (g + k) * z1 - z2) / (1 + g * (g + k)), bp = g * hp + z1; z1 = g * hp + bp; float lp = g * bp + z2; z2 = g * bp + lp; return bp; } };
struct Solo {
    bool on = false, gate = false; int in = 0, key = 60; float vel = .7f, f = 262, fFrom = 262, glide = 1, glideT = .02f, t = 0, tRel = 0, tNote = 0, env = 0, pan = 0; uint32_t age = 0;
    double ph = 0; float a[K]{}, da[K]{}, c0[K]{}, s0[K]{}, w1[K]{}, w2[K]{}, slope[K]{}, lag[K]{};
    /* what makes it one certain tone and no other (measured inside held tones of real neys, tools/recorded/inner.py): overtones do not move together, the breath
     * trembles in each of them up to 45 times a second, the same key never has the same colour twice, the overtones speak before the ground tone */
    float w3[K]{}, y2[K]{}, y3[K]{}, z3[K]{}, tint[K]{}, vg[K]{}, jf = 0, jm = 0, jy = 0, jz = 0, speak = 0, first = 0, half = 0, halfTo = 0, growl = 0, growlTo = 0; bool odd = false; Sheet from, to; float x = 1, xT = .02f;
    float vph = 0, vRate = 1, vDep = 1, slow = 0, slowTo = 0, mid = 0, jit = 0, jit2 = 0, ag[6]{}, inc = 0, press = 0, dip = 0, chiff = 0, thump = 0, thz = 0, thv = 0, curDyn = .7f; float pulse = .1f, aw[6]{}, af[6]{}, gust = 0, gustTo = 0, pre = 0, tongue = 0, lungs = 1, leapUp = 0, inh = 0, inhT = -1, hand = -1, veil = 0, leapN = 0; bool sliding = false; int att = 0, ch = 1; float ebb = 0, sn = 0, snT = 99, snA = 0, snUp = .25f, snDown = .3f, scoop = 0, scoopT = .05f, dinc = 0, veiled = 0; bool hush = false; int tick = 0; Band bd[6]; Delay tube;
    /* SAG, the breath that has to build up first, every note its own: how late, how long, which curve, how far below; owe: a key let go before it spoke still gets its length. cut: CLEAN UP, dB */
    float tune0 = 0; /* the scale's offset this note began with */ float heavy = 0, wait = 0, held = 0, owe = 0, rise = 0, curve = 0, under = 0, cut = -1; bool leave = false, ring = false, bound = false; float takes = 0;
    float tl = 0, breathIn = 0, bz = 0; Rng r;
    /* what he does inside a held note */
    int eKind = -1, eLast = -1; float eAt = 1, eT = .1f, eA = 0, eP = 1, eWait = 0, soul = 0, soulDb = 0, crack = 0, crackTo = 0, fall = 0, fallT = .1f, rub1 = 0, rub2 = 0, rub3 = 0;
    /* the breath comes in pushes and sinks in between, never an even stream; dB around its place */
    struct Push { float t = 99, a = 0, up = .2f, hold = .1f, down = .5f; } push[3]; int pushAt = 0; float reedAt = -1, leanAt = 1.5f, breath = 0, wet = 0, vin = 0;
    float u() { return .5f + .5f * r.bi(); } float un(float a, float b) { return a + (b - a) * u(); }
    void blowIn(float a) { Push &q = push[pushAt = (pushAt + 1) % 3]; q.t = 0; q.a = a; q.up = un(.10f, .24f); q.hold = un(.05f, .20f); q.down = un(.25f, .70f); }
    void quiet() { eKind = -1; eAt = un(.75f, 1.6f); soul = 0; fall = 0; }
    int pick(const float *q, int n, int before) { float w[7], sum = 0; for (int i = 0; i < n; ++i) sum += w[i] = std::max(0.f, q[i]) * (i == before ? .25f : 1.f); float x = u() * sum; for (int i = 0; i < n; ++i) if ((x -= w[i]) <= 0) return i; return n - 1; }
};
struct Hall {   /* where the player stands: a dozen reflections, each a little duller. They comb the moving tone, as a room does */
    Delay d; float z[2]{}; int n[2][9]; float g[2][9]; float sr = 48000;
    void init(float s) { sr = s; d.init((int)(s * .12f)); static const float ms[2][9] = {{6.1f, 11.3f, 14.9f, 21.7f, 27.1f, 34.3f, 41.9f, 53.3f, 67.7f}, {7.9f, 9.7f, 17.3f, 19.9f, 29.3f, 37.1f, 46.1f, 57.7f, 71.3f}}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 9; ++i) { n[c][i] = (int)(ms[c][i] * .001f * s); g[c][i] = .42f * std::exp(-ms[c][i] / 38.f) * ((i * 5 + c * 3) % 7 < 3 ? -1.f : 1.f); } }
    void run(float x, float &l, float &r) { d.push(x); float o[2]{}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 9; ++i) o[c] += g[c][i] * d.tap(n[c][i]); for (int c = 0; c < 2; ++c) z[c] += .35f * (o[c] - z[c]); l = z[0]; r = z[1]; }
};
struct Knobs { int inst = BARITONE; float air = .5f, vib = .5f, vibHz = 4.6f, life = .5f, wood = .5f, reed = .65f, room = 0, size = .45f, volume = .8f, legato = .5f, slide = 0, warm = .5f, inhale = 0, sag = 0, cleanUp = 0, sneeze = 0;      /* (the shakuhachi's bursts of breath: not this one's way) */ bool mono = true; Seat seat; };
/* CLEAN UP: how much of its ground a note leaves to the lowest one that sounds */
inline float room(float key) { const float x = clampf((62 - key) / 12, 0, 1); return 6.5f * x * x * (3 - 2 * x); }
/* SLIDE: how a wind player slides, not how a synth does. 0..1 along the way -> how far the pitch is.
 * First the lip leans on the old note, then the fingers roll off the holes; every semitone on the way catches a little,
 * and the new note is found from just below, not hit. */
inline float slidePath(float x, float leap) {
    x = clampf(x, 0, 1); float y = std::pow(x, 1.25f); y = y * y * (3 - 2 * y); const float n = std::max(1.f, std::fabs(leap));
    return y - (n > 1.5f ? .55f : .15f) * std::sin(TAU * y * n) / (TAU * n); }
struct Players {
    static constexpr int N = 10; Solo v[N]; Knobs s; Hall hall[3]; Reverb rev; float sr = 48000, expr = 1; uint32_t clock = 0; float rest = 9; float press[17]{}, bend[17]{}, pushKey = 0, bendAll = 0; bool mpe = true; int still = 0; bool clean = false; int lowest = 999; Rng dice; Biquad body[2][3]; float woodNow = -1, wheel = 0, hz1[2]{}, hz2[2]{}; bool raw = false;
    /* the tones a finger may brush: those of the scale (semitones from C), or without a scale those that were just played */
    float steps[8]{}, recent[8]{}; int nSteps = 0, nRecent = 0; float turn = 0;
    int pipe = 0;             /* a longer (-) or shorter (+) pipe, semitones from the one in D: scales.h */
    bool across = false;      /* SPLIT: a bound line may go on to another ney, in the same breath and with the same fingers' quickness; only the colour is the other tube's */
    Guard guard; const float *semis = nullptr;      /* another tuning (MTS-ESP): what to add to every key */
    int sneezes = 0;          /* counts them, for the picture */
    /* no two notes of a chord get the same place in time: steps of the golden section, a little shaken */
    float next() { turn += .618034f + .08f * dice.bi(); turn -= std::floor(turn); return turn; } float roll() { return .5f + .5f * dice.bi(); }
    static float halfHole(float off) { return smooth((std::fabs(off) - .22f) / .18f); }      /* a quarter tone is a hole covered by half: duller, airier, less steady */
    float shut(int in, float key, float off) const { return std::max(halfHole(off), meri(in, key - (float)pipe)); }
    static float full(const Solo &p) { return p.heavy > 0 ? 1 - .42f * p.heavy * (1 - smooth(p.t / (2.2f * p.rise + .02f))) : 1.f; }
    void prepare(float x) { sr = x; for (int i = 0; i < N; ++i) { v[i].r.s = 0x1f3du * (uint32_t)(i * 31 + 7); v[i].tube.init((int)(x / 14)); static const float hz[6] = {250, 500, 1000, 2000, 4000, 7600}; for (int b = 0; b < 6; ++b) v[i].bd[b].set(hz[b], x); } for (auto &h : hall) h.init(x); rev.init(x); guard.prepare(x, .7f); }
    void colour(Solo &p, bool bound) {
        if (bound) { float m = smooth(p.x); for (int k = 0; k < K; ++k) p.from.lv[k] = p.from.lv[k] + (p.to.lv[k] - p.from.lv[k]) * m; for (int b = 0; b < 6; ++b) p.from.air[b] += (p.to.air[b] - p.from.air[b]) * m; }
        const float own = std::min(1.f, 1.7f * s.life), h = height(p.in, (float)p.key + p.tune0 - (float)pipe); Rng q; q.s = 7919u * (uint32_t)(p.key * 8 + p.in + 1); for (int i = 0; i < 6; ++i) q.bi();
        for (int k = 0; k < K; ++k) {
            p.tint[k] = q.bi() * std::min(2.2f, .35f * k) + own * (k ? std::min(4.2f, 1.6f + .45f * k) : .3f) * (p.r.bi() + .6f * p.r.bi());      /* the hole's colour, and this one time's */
            p.vg[k] = k ? 5.2f + 2.6f * p.r.bi() : 6.5f; if (!bound) { const float lowS = std::min(5.2f, 1 + 1.35f * k), hiS = std::min(3.f, 1.6f + .3f * k); p.slope[k] = k == 0 ? 1 : .55f * (lowS + (hiS - lowS) * clampf(h * 2.6f, 0, 1)) + p.r.bi() * .9f; } p.lag[k] = k ? p.r.bi() * .22f : 0; }
        paint(p, p.to); }
    void paint(const Solo &p, Sheet &o) const { sheet(p.in, (float)p.key + p.tune0, p.curDyn, s.reed, o, pipe); for (int k = 0; k < K; ++k) o.lv[k] += p.tint[k] - 2.2f * p.halfTo * (k > 1);
        /* another colour is not another loudness, heard through the cane's own voice */
        float a = 1e-9f; const float hz = mtof((float)p.key + p.tune0), q = std::exp2(-SHIFT[p.in] / 30); auto hill = [&](float f, float c, float g) { const float x = std::log2(f / (c * q)) / .42f; return g * s.wood * std::exp(-x * x); };
        for (int k = 0; k < K; ++k) { const float f = hz * (float)(k + 1); a += dB(2 * (o.lv[k] + hill(f, 430, 4) + hill(f, 1180, 13) + hill(f, 2450, 10))); } a = 10 * std::log10(a) - 6.f * s.wood; for (int k = 0; k < K; ++k) o.lv[k] -= .85f * a; }
    /* how hard it is blown right now: the key's velocity, the breath (expr), and pressure on the key on top */
    /* BREATH (common/SwtdBreath.h), what one chosen controller says. blown 0..1: it alone is how hard (the key's velocity no longer counts), hush: near zero it fades into silence; touchOnly: pressure on the key alone */
    float blown = -1, hush = 1; bool touchOnly = false;
    float blow(int ch, float vel) const { if (blown >= 0) return blown; if (touchOnly) return .22f + .78f * clampf(std::max(pushKey, mpe && ch > 1 ? press[ch] : 0.f), 0, 1); float v = clampf(vel * expr, 0, 1), q = std::max(pushKey, mpe && ch > 1 ? press[ch] : 0.f); return v + (1.02f - v) * q * .85f > 1 ? 1.f : v + (1.02f - v) * q * .85f; }
    float bent(int ch) const { return bendAll + (mpe && ch > 1 ? bend[ch] : 0.f); }
    float wild() const { return clampf(.75f * s.life + wheel, 0, 1.15f); }
    float much() const { return std::min(1.f, 2 * s.life) * (s.mono ? 1.f : .6f); }
    float near(float k, bool up) const {
        float best = 99; auto see = [&](float pc) { float d = std::fmod((up ? pc - k : k - pc) + 1200.f, 12.f); if (d < .45f) d += 12; best = std::min(best, d); };
        if (nSteps) { for (int i = 0; i < nSteps; ++i) see(steps[i]); } else { for (int i = 0; i < std::min(nRecent, 8); ++i) see(recent[i]); if (best > 3.1f) best = 2; }
        return up ? std::min(best, 3.f) : -std::min(best, 3.f); }
    /* a held note tries to break out: over or under the pitch, a finger brushes the next tone, the breath sags, the octave */
    void event(Solo &p) {
        const float W = wild(), at = (float)p.key + p.tune0, q[7] = {.10f, .20f, .05f + .10f * W, .36f, 0.f, 0.f, p.curDyn > .55f ? (.05f + .22f * W) * often() : 0.f}; p.eKind = p.eLast = p.pick(q, 7, p.eLast); p.crackTo = p.growlTo = 0;
        switch (p.eKind) { case 0: case 1: p.eT = p.un(.07f, .19f); p.eA = p.un(.24f, .56f) * (.6f + .8f * W) * (p.eKind ? -1.f : 1.f); p.eP = p.un(.7f, 1.35f); break; case 2: p.eT = p.un(.045f, .075f); p.eA = near(at, p.u() < .75f); break; case 3: p.eT = p.un(.55f, 1.15f); p.eA = -p.un(.22f, .48f) * (1 + .5f * W); break;
            case 6: p.eT = .5f; p.eA = 0; sneeze(p, p.un(.55f, .95f) * much() * hard(), false); break;
            case 5: p.eT = p.un(.18f, .50f); p.eA = p.un(-.10f, .12f); p.growlTo = p.un(.07f, .13f + .09f * std::min(1.f, W)) * much() * (.5f + .5f * p.curDyn); break;      /* the throat joins in */
            default: p.eT = p.un(.06f, .15f); p.eA = p.un(-.25f, .35f); p.crackTo = p.un(.35f, .5f + .5f * std::min(1.f, W)) * much(); }
        p.eWait = p.eT + p.un(.6f, 2.2f) * (1 - .6f * std::min(1.f, W)) + .15f; }
    /* where the held note is right now, semitones and dB beside its place. At a change nothing of this is left: that belongs to the fingers */
    void soul(Solo &p, float dt) {
        float to = 0, db = 0, cr = 0; const float M = much();
        if (p.gate && p.x >= 1 && p.tNote >= p.eAt && M > .01f) { if (p.eKind < 0) event(p); const float z = p.tNote - p.eAt, h = std::sin(PI * clampf(z / p.eT, 0, 1));
            switch (p.eKind) { case 0: case 1: { const float y = std::sin(PI * std::pow(clampf(z / p.eT, 0, 1), p.eP)); to = p.eA * y * y; db = 1.4f * y; break; }
                case 2: to = p.eA * smooth(z / .014f) * (1 - smooth((z - p.eT) / .016f)); db = -2.2f * smooth(z / .010f) * (1 - smooth((z - p.eT - .02f) / .03f)); break;
                case 3: to = p.eA * h * h; db = -2.5f * h; break;
                case 6: break;
                case 5: to = p.eA * h; if (z > p.eT) p.growlTo = 0; break;
                default: to = p.eA * h; cr = p.crackTo * smooth(z / .010f) * (1 - smooth((z - p.eT) / .025f)); }
            if (z >= p.eWait) { p.eAt = p.tNote; p.eKind = -1; } }
        p.crack += (cr - p.crack) * (1 - std::exp(-dt / .004f)); p.soulDb += (db - p.soulDb) * (1 - std::exp(-dt / .006f));
        if (p.gate) p.soul = M * to; else if (p.fall != 0) p.soul += (p.fall * smooth(p.tRel / p.fallT) - p.soul) * (1 - std::exp(-dt / .006f)); }
    /* THE SNEEZE (muraiki): the breath bursts through the tone. a = how hard */
    float often() const { const float x = s.sneeze; return x < .5f ? 2 * x : 1 + 5 * (2 * x - 1) * (2 * x - 1); }      /* the SNEEZE knob: never, the approved player in the middle, all the time */
    float hard() const { return s.sneeze < .5f ? .6f + .8f * s.sneeze : 1 + .4f * (s.sneeze - .5f); }
    void sneezeNow(float a) { for (auto &p : v) if (p.on && p.gate) { sneeze(p, a, true); p.snUp = .045f; p.snDown = .30f; p.ebb *= .25f; } }      /* the red seal: one that lasts, with fresh breath */
    float burst() const { float x = 0; for (auto &p : v) if (p.on) x = std::max(x, p.sn * std::min(1.f, p.env)); return x; }
    void sneeze(Solo &p, float a, bool atOnce) { ++sneezes; p.snT = 0; p.snA = a; p.snUp = atOnce ? .012f : p.un(.16f, .30f); p.snDown = atOnce ? p.un(.10f, .16f) : p.un(.14f, .26f); }
    void allOff() { for (auto &p : v) p.gate = false; }
    static float way(const Solo &p) { return p.sliding ? slidePath(p.glide, p.leapN) : smooth(p.glide); }
    /* like leaning into the next key on an MPE keyboard: the pressure hurries or holds back the slide (0..1), it never stops on the way */
    void lean(int in, float x) { for (auto &p : v) if (p.on && p.gate && p.in == in && p.sliding) p.hand = clampf(x, 0, 1); }
    static float smooth(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
    void noteOn(int key, float vel, int in = -1, int ch = 1, float cents = 0) {
        if (in < 0) in = s.inst; ++clock; const float off = cents / 100, hz = mtof((float)key + off); recent[nRecent < 8 ? nRecent : clock & 7] = std::fmod((float)key + off, 12.f); nRecent = std::min(nRecent + 1, 8);
        float most = 9; if (s.mono) for (auto &p : v) if (p.on && p.wait > 0) { most = p.wait; p.on = false; }      /* not spoken yet: it simply begins on the new key */
        Solo *before = nullptr; if (s.mono) for (auto &p : v) if (p.on && !p.ring && (p.gate || p.tRel < .05f) && p.inhT < 0) before = &p;
        if (s.mono) for (auto &q : v) if (q.on && (&q == before || !q.gate)) { q.gate = false; q.leave = false; q.fall = 0; if (&q == before) { q.ring = true; q.tRel = 0; } else if (!q.ring) q.hush = true; }      /* one breath, one tone */
        Solo *p = nullptr; for (auto &q : v) if (!q.on && &q != before) { p = &q; break; }
        if (!p) { p = &v[0]; for (auto &q : v) if ((q.gate ? 1e9f : 0) + (float)q.age < (p->gate ? 1e9f : 0) + (float)p->age) p = &q; }
        p->on = p->gate = true; p->ch = ch; p->hand = -1; p->sliding = false; p->veil = 0; p->in = in; p->key = key; p->tune0 = off; p->halfTo = shut(in, (float)key, off); p->half = p->halfTo; p->growl = p->growlTo = 0; { const float fresh = smooth((rest - .06f) / .30f); p->speak = fresh; p->first = fresh * std::min(1.f, 1.7f * s.life) * (2.8f + 2.8f * p->r.bi()); }      /* only after a rest, inside a line a note is there at once */ p->quiet(); for (auto &q : p->push) q.t = 99; p->blowIn(p->un(6, 10)); p->leanAt = p->un(.9f, 1.8f); p->breath = p->vin = 0; p->soul = 0; p->fall = 0; p->vel = vel; p->curDyn = blow(ch, vel); p->f = p->fFrom = hz; p->glide = p->x = 1; p->t = p->tRel = p->tNote = 0; p->env = 0; p->age = clock; p->ph = 0; p->inc = 0; p->tick = 0; p->dip = 0; p->chiff = .75f + .35f * p->r.bi(); p->leapUp = 0; p->lungs = 1; p->inhT = -1; p->inh = 0; { float u = p->r.bi() * .5f + .5f; p->att = p->vel > .78f ? 0 : u < .45f ? 1 : u < .8f ? 0 : 2; } /* t, d, h: three ways to start a note */ p->pre = (p->att == 2 ? .055f : p->att == 1 ? .030f : .018f) * std::sqrt(clampf(262.f / hz, .5f, 4.f)) * (false ? .4f : 1); p->heavy = s.sag; p->wait = p->held = p->owe = p->rise = p->curve = p->under = 0; p->cut = -1; p->leave = false;
        if (s.sag > 0) { const float h = s.sag, weak = 1.25f - .5f * vel, lip = false ? .65f : 1.f; p->wait = std::min(most, h * (.003f + .050f * next()) * weak); p->rise = h * (.03f + .13f * roll()) * weak * lip; p->curve = h * 1.3f * roll(); p->under = h * (4 + 14 * roll()) * lip * (roll() < .15f ? -.5f : 1.f); p->pre *= 1 + 1.4f * h * roll(); p->chiff *= 1 + h * (.9f * roll() - .6f); p->curDyn *= full(*p); }
        p->ring = false; p->bound = before != nullptr; p->hush = false; p->veiled = .5f * p->halfTo; p->dinc = 0; p->ebb = 0; p->sn = 0; p->snT = 99; p->scoop = 0; p->scoopT = .03f; if (p->speak > .3f) { const float z = p->u(); p->scoop = z < .5f ? p->un(18, 55) : z < .8f ? -p->un(25, 80) : 0; p->scoop *= .4f + s.life; p->scoopT = p->un(.030f, .060f); }
        if (s.sneeze > .02f && vel > .90f - std::max(0.f, s.sneeze - .5f) * .4f && rest > .12f) sneeze(*p, clampf((vel - .84f) * 5, .3f, .75f) * much() * hard(), true);
        p->thump = .6f; p->vph = .25f * p->r.bi() + .5f; p->pan = s.mono ? 0 : s.seat.at((float)key);
        std::fill(p->a, p->a + K, 0.f); std::fill(p->da, p->da + K, 0.f); std::fill(p->ag, p->ag + 6, 0.f); p->tube.clear(); p->tl = p->press = 0;
        colour(*p, false); p->from = p->to;
        for (int k = 0; k < K; ++k) { p->w1[k] = p->r.bi() * 1.5f; p->w2[k] = 0; float th = p->to.ph[k]; p->c0[k] = std::cos(th); p->s0[k] = std::sin(th); }
        if (before) {      /* the same breath goes on */
            const Solo &b = *before; const int leap = std::abs(key - b.key); p->vph = b.vph; p->vRate = b.vRate; p->vDep = b.vDep; p->vin = b.vin * .75f; p->t = std::max(.3f, b.t); p->tNote = 0; p->pre = 0; p->lungs = b.lungs; p->slow = b.slow; p->slowTo = b.slowTo; p->gust = b.gust; p->gustTo = b.gustTo; p->breath = b.breath; p->ebb = .4f * b.ebb; p->press = b.press; p->sn = b.sn; p->jit2 = b.jit2;
            for (int q = 0; q < 3; ++q) p->push[q] = b.push[q]; p->pushAt = b.pushAt; for (int q = 0; q < 6; ++q) { p->aw[q] = b.aw[q]; p->af[q] = b.af[q]; p->ag[q] = b.ag[q]; } p->speak = .30f; p->first = 0; p->scoop = 0; p->thump = .2f;
            p->env = 0; p->takes = (.016f + .0016f * std::min(12, leap)) * (.7f + .6f * s.legato) * clampf(std::pow(262.f / hz, .35f), .7f, 1.5f); p->chiff = (.16f + .02f * std::min(12, leap)) * (.5f + .7f * vel); p->dip = 0; }
        step(*p); }
    void noteOff(int key, int in = -1) { for (auto &p : v) if (p.on && p.gate && p.key == key && (in < 0 || p.in == in)) { const float need = p.heavy > 0 ? p.pre + 1.5f * p.rise + .05f : 0.f;      /* however short the key: the note gets its moment */
        if (p.leave) continue; if (p.wait > 0 || p.t < need) { p.leave = true; p.owe = std::max(p.wait > 0 ? p.held : 0.f, need - p.t); } else { p.gate = false; p.tRel = 0; p.fall = 0;
            if (p.tNote > .7f && p.u() < much() * (.25f + .45f * wild())) { p.fall = near((float)p.key + p.tune0, false) * p.un(.35f, .75f); p.fallT = p.un(.22f, .40f); } } } }
    void step(Solo &p) {
        const float dt = CB / sr; if (p.wait > 0) { p.wait -= dt; p.held += dt; if (!p.gate) p.on = false; if (p.wait > 0) return; } if (p.leave && (p.owe -= dt) <= 0) { p.leave = p.gate = false; p.tRel = 0; }
        const bool reed = false; p.t += dt; p.tNote += dt; if (!p.gate) p.tRel += dt; const bool speaks = p.t >= p.pre; const float H = height(p.in, (float)p.key + p.tune0 - (float)pipe);
        const float low = clampf(std::pow(262.f / p.f, .5f), .55f, 2.6f), life = .4f + 1.2f * s.life;
        soul(p, dt);
        /* the breath */
        { float to = -4.5f; for (auto &q : p.push) if (q.t < 6) { q.t += dt; to += q.a * smooth(q.t / q.up) * std::exp(-std::max(0.f, q.t - q.hold) / q.down); }
          if (p.gate && p.tNote > p.leanAt) { p.blowIn(p.un(3, 8)); p.leanAt = p.tNote + p.un(.7f, 2.1f); }
          p.wet += p.r.bi() * .9f - p.wet * dt * 26; const float k = std::min(1.f, .4f + 1.2f * s.life); p.breath += (k * (to + .55f * p.wet) - p.breath) * (1 - std::exp(-dt / .02f)); }
        float rise = p.bound ? p.takes : .042f * low * (1.7f - 1.1f * p.vel) + .6f * p.rise; if (p.curve > 0) p.curve *= std::exp(-dt / (2.5f * p.rise + .02f));
        if (p.gate && !speaks) p.env *= .9f; else if (p.gate) p.env += (1 - p.env) * (1 - std::exp(-dt / rise)); else p.env -= p.env * (1 - std::exp(-dt / (p.hush ? .020f : p.ring ? .024f * std::sqrt(low) : (p.tNote > 1.2f ? .20f : p.tNote > .6f ? .12f : .055f) * std::sqrt(low))));
        if (p.r.bi() > 1 - 2 * dt * 1.8f) p.slowTo = p.r.bi(); p.slow += (p.slowTo - p.slow) * (1 - std::exp(-dt / .3f));
        p.mid += p.r.bi() * .22f - p.mid * dt * 24; p.jit += p.r.bi() * .20f - p.jit * dt * 30; p.jit2 += p.r.bi() * .05f - p.jit2 * dt * 2; p.jm += p.r.bi() * .42f - p.jm * dt * 60; p.jf += p.r.bi() * .70f - p.jf * dt * 160; p.jy += .30f * (p.jm + 1.6f * p.jf - p.jy); p.jz += .30f * (p.jy - p.jz);
        p.speak *= std::exp(-dt / (p.gate ? .16f : .008f)); p.first *= std::exp(-dt / (.045f * std::sqrt(low))); p.half += (p.halfTo - p.half) * (1 - std::exp(-dt / .02f)); p.veiled += (p.halfTo - p.veiled) * (1 - std::exp(-dt / (p.halfTo > p.veiled ? .16f : .07f))); p.growl += ((p.gate ? p.growlTo : 0.f) - p.growl) * (1 - std::exp(-dt / .025f));
        /* vibrato: from the belly, comes in late, every wave its own depth and length */
        p.vph += dt * s.vibHz * p.vRate * (.74f + .30f * clampf((p.tNote - .6f) / 1.8f, 0, 1)); if (p.vph >= 1) { p.vph -= 1; p.vRate = 1 + .09f * p.r.bi() * life; p.vDep = 1 + .30f * p.r.bi() * life; }
        p.vin += (smooth((p.tNote - .55f) / 1.1f) * smooth((p.t - .5f) / 1.f) - p.vin) * (1 - std::exp(-dt / .025f)); float vin = p.vin, sv = s.vib * vin * p.vDep, vb = std::sin(TAU * p.vph) + .18f * std::sin(2 * TAU * p.vph + .7f);
        /* the colour glides from note to note */
        if (false) {} else { float push = p.sliding ? .8f + .45f * p.curDyn + .25f * p.gust * life * .5f : 1; if (p.sliding && p.hand >= 0) push *= .65f + .9f * p.hand; p.x = std::min(1.f, p.x + dt / p.xT * push); p.glide = std::min(1.f, p.glide + dt / p.glideT * push); }
        { float vt = p.sliding && p.glide < 1 ? std::sin(PI * clampf(p.glide, 0, 1)) : 0; vt = std::sqrt(vt) * clampf(.45f + .08f * std::fabs(p.leapN), 0, 1); p.veil += (vt - p.veil) * (1 - std::exp(-dt / .03f)); if (p.sliding && p.glide >= .999f && p.hand < 0 && p.veil < .01f) p.sliding = false; } p.dip *= std::exp(-dt / (.024f * low));
        if (p.gate) p.ebb += (clampf((p.tNote - .5f) / 1.2f, 0, 1) * (blown >= 0 ? 0.f : 1 - std::max(wheel, std::max(pushKey, mpe && p.ch > 1 ? press[p.ch] : 0.f))) - p.ebb) * (1 - std::exp(-dt / 1.7f)); float want = blow(p.ch, p.vel) * full(p) * (1 - EBB * p.ebb); if (mpe && p.ch > 1 && p.sliding) p.hand = press[p.ch]; if (std::fabs(want - p.curDyn) > .015f || std::fabs(s.reed - p.reedAt) > .01f) { p.reedAt = s.reed; p.curDyn += clampf(want - p.curDyn, -.04f, .04f); Sheet o; paint(p, o); std::memcpy(p.to.lv, o.lv, sizeof o.lv); std::memcpy(p.to.air, o.air, sizeof o.air); }
        /* loudness of this moment in dB around the note */
        { float y = 0; if (p.snT < 4) { p.snT += dt; y = p.snA * (p.snT < p.snUp ? smooth(p.snT / p.snUp) : std::exp(-(p.snT - p.snUp) / p.snDown)); } const float hand = p.gate ? smooth((wheel - .12f) / .88f) : 0.f; y = std::max(y, hand); p.sn += (y - p.sn) * (1 - std::exp(-dt / .008f)); }
        float body = .12f * p.breath + life * (.55f * p.slow + .10f * p.mid) + p.soulDb + 1.5f * p.sn - 5.f * p.dip * (p.x < 1 ? 1 : .4f) - 1.2f * (1 - std::exp(-p.t / .5f)) * .5f;
        const float alive = life * (1 + .22f * p.half), fast = 1 + .035f * clampf(p.breath, -6, 8); float base = -20 + 19 * p.curDyn + (hush < 1 ? 20 * std::log10(std::max(1e-5f, hush)) : 0.f), m = smooth(p.x), e = p.env; float nyq = std::min(15000.f, sr * .42f);
        const float hzNow = p.fFrom * std::pow(p.f / p.fFrom, way(p));
        for (int k = 0; k < K; ++k) {
            p.w1[k] += p.r.bi() * .19f - p.w1[k] * dt * 9; p.w2[k] += p.r.bi() * .42f - p.w2[k] * dt * 55; p.w3[k] += p.r.bi() * .70f - p.w3[k] * dt * 150; p.y2[k] += .16f * (p.w2[k] - p.y2[k]); p.y3[k] += .30f * (p.w3[k] - p.y3[k]); p.z3[k] += .30f * (p.y3[k] - p.z3[k]);      /* three walks of its own; nothing faster than 45 Hz, that would be noise */
            float wide = k == 0 ? .30f : std::min(1.f, .62f + .07f * k), vk = std::sin(TAU * (p.vph + p.lag[k]));
            float lv = p.from.lv[k] + (p.to.lv[k] - p.from.lv[k]) * m + base + body * p.slope[k] + sv * vk * p.vg[k] + alive * (k < 7 ? 1.f : std::max(.45f, 1 - .08f * (k - 6))) * (wide * (WA * p.w1[k] + WB * p.y2[k]) + fast * (k ? std::min(1.f, .45f + .10f * k) : .10f) * WC * p.z3[k]) + p.first * (k > 1 && k < 9 ? 1.f : k ? .3f : -1.2f) - (k ? 12.f * p.ebb * std::min(1.5f, .6f + .10f * k) : 0.f) - 1.6f * s.warm * std::log2(1.f + k) * .5f - p.veil * (reed ? .55f : 1.f) * ((k == 0 ? 1.f : 2.2f + 3.2f * std::log2((float)k + 1)) + 1.6f * p.w2[k]);
            /* the tone builds from the bottom: the more breath, the more overtones have joined */
            float ek = std::pow(std::max(e, 1e-5f), 1 + p.curve + (p.gate ? .16f : .34f) * k + p.speak * (k ? -.42f - .16f * k + .02f * std::min(k, 8) : .35f)); if (k == 2) ek += .75f * std::exp(-std::max(0.f, p.t - p.pre) / (.03f * low)) * p.vel * e;
            float g = std::pow(10.f, lv / 20) * ek, hz = hzNow * (k + 1); if (p.cut > .01f && hz < 480) g *= std::pow(10.f, -p.cut * smooth((480 - hz) / 280) / 20); g *= clampf((nyq - hz) / 2500, 0, 1);
            { const float c = p.sn * (.55f + .45f * p.slow); if (p.sn > .004f) { g *= k == 0 ? 1 - .30f * c : (k & 1) ? 1 + .3f * c : 1 + 1.0f * c; if (k == 2) g += .16f * c * p.a[0]; } }
            if (p.crack > .002f) g *= k % 3 == 2 ? 1 + 1.2f * p.crack : 1 - .6f * p.crack; if (p.crack > .002f && k == 2) g += .40f * p.crack * p.a[0]; p.da[k] = (g - p.a[k]) / CB; }
        /* pitch: in tune, alive */
        float cents = 100 * p.soul + std::min(alive, 1.2f) * JM * (1 + .9f * p.half) * p.jz + life * (2.6f * p.jit + 4.5f * p.slow + .8f * clampf(p.jit2, -2, 2)) + (24.f + 8 * std::min(1.f, wheel)) * sv * vb - (reed ? 14 : 22) * std::exp(-std::max(0.f, p.t - p.pre) / (.026f * low)) * (1.2f - .6f * p.vel) - p.scoop * std::exp(-std::max(0.f, p.t - p.pre) / p.scoopT) - (p.under != 0 ? p.under * std::exp(-std::max(0.f, p.t - p.pre) / (.8f * p.rise + .02f)) : 0.f) - 9 * p.dip * .5f + (p.gate ? 0 : -9 * (1 - e)) + p.veil * life * (5.f * p.jit + 6.f * p.w1[1]);
        { const float to = hzNow * std::exp2(cents / 1200 + (bent(p.ch) + (semis ? semis[p.key & 127] : 0.f)) / 12) / sr; if (p.inc <= 0) { p.inc = to; p.dinc = 0; } else p.dinc = (to - p.inc) / CB; }
        /* THE AIR. It is there before the tone. Low notes: lips wide, slow broad air, much of it misses the edge. High notes:
           a small opening, thin fast air, brighter and less of it. It never stands still: gusts, a slow drift per colour,
           it swells with the vibrato and it runs out towards the end of a long breath */
        p.press += ((p.gate ? 1.f : 0.f) - p.press) * (1 - std::exp(-dt / (p.gate ? (p.att == 2 ? .030f : .010f) : p.ring ? .012f : .06f))); const float ts = std::max(0.f, p.t - p.pre); p.chiff *= std::exp(-dt / ((p.att == 0 ? .036f : p.att == 1 ? .035f : .060f) * std::sqrt(low)));
        p.lungs = std::max(0.f, p.lungs - dt * (.075f + .07f * p.curDyn) * (reed ? .45f : 1.f + .5f * (1 - H))); const float tired = clampf((.42f - p.lungs) / .42f, 0, 1);
        if (p.r.bi() > 1 - 2 * dt * 3.2f) p.gustTo = p.r.bi() * (p.r.bi() > .55f ? 1.7f : .8f); p.gust += (p.gustTo - p.gust) * (1 - std::exp(-dt / .085f)); p.leapUp *= std::exp(-dt / (.055f * std::sqrt(low)));
        for (int b = 0; b < 6; ++b) {
            p.aw[b] += p.r.bi() * .17f - p.aw[b] * dt * 7; p.af[b] += p.r.bi() * .40f - p.af[b] * dt * 60;
            const float col = (b - 2.f), wide = reed ? 0 : (1 - H) * (1 - H);
            float lv = p.from.air[b] + (p.to.air[b] - p.from.air[b]) * m + base + 18 * (s.air - .5f) + (reed ? (false ? -6 : (b >= 2 && b <= 4 ? -1.5f : -4)) : 0) + (b == 5 ? -3 * s.warm : 0);
            lv += reed ? 0 : 6.5f * wide - 2.f * col * wide + 1.6f * col * clampf(H - .45f, 0, 1) * 2 - 2.5f * clampf(1 - std::fabs(H - .45f) * 3, 0, 1);    /* the register */
            lv += p.breath * (.75f + .12f * b) + p.veiled * (b < 2 ? 2.f : b == 2 ? 6.f : b < 5 ? 12.f : 8.f); lv += 1.5f * std::min(3.f, std::max(-4.f, body)) + life * (1.5f * p.gust * (b > 0) + 1.7f * p.aw[b] + 2.2f * p.af[b]);                                          /* never still */
            { static const float SN[6] = {8, 14, 23, 29, 29, 25}; lv += p.sn * SN[b] * (.85f + .15f * p.af[b]); }
            lv += p.veil * (reed ? 5.f : 6.5f) * (b > 0 && b < 5 ? 1 : .4f) + tired * (2.5f + 1.2f * col) + p.leapUp * (p.leapUp > 0 ? 2.5f + 1.8f * col : 1.6f * col - 1.f) * (reed ? .3f : 1);                                         /* the last of the breath; a leap */
            static const float TC[3][6] = {{0, .2f, .7f, 1, 1, .5f}, {.2f, .6f, 1, .9f, .5f, .2f}, {.4f, .9f, 1, .6f, .3f, .1f}};
            float hit = (reed ? (false ? 6.f : 9.f) : 21.f) * p.chiff * TC[p.att][b] * (.45f + .7f * p.vel) + 4.5f * p.dip * (reed ? .4f : 1);
            float open = speaks ? .45f + .55f * std::max(e, std::min(1.f, 1.6f * p.chiff)) : .40f + .60f * std::min(1.f, 1.6f * p.chiff); p.ag[b] += (std::pow(10.f, std::min(lv + hit, base - 5 + 9 * p.sn) / 20) * p.press * open - p.ag[b]) * .4f; }
        /* a long phrase is over: the player takes a breath */
        if (!p.gate && p.inhT < 0 && p.lungs < .72f && p.tRel > .07f && s.inhale > .01f) p.inhT = 0;
        if (p.inhT >= 0) { p.inhT += dt; const float T = .20f + .20f * (1 - p.lungs), u = p.inhT / T; float g = u < 1 ? std::sin(PI * std::pow(u, 1.35f)) : 0; g *= g; float w = .012f * s.inhale * (1.3f - p.lungs) * (1 + .25f * p.af[2]);
            const float IC[6] = {.1f, .5f, 1.f, 1.15f, .45f, .12f}; for (int b = 0; b < 6; ++b) p.ag[b] = std::max(p.ag[b] * .9f, 0.f); p.inh = g * w; for (int b = 0; b < 6; ++b) p.aw[b] = p.aw[b]; for (int b = 0; b < 6; ++b) p.ag[b] += (p.inh * IC[b] - p.ag[b]) * .5f; if (u >= 1.1f) { p.inhT = 99; } }
        p.pulse = clampf(.06f + .34f * p.curDyn * (1 - H), 0, .4f) * e;   /* only low, loud notes chop their air audibly */
        const bool drawing = p.inhT >= 0 && p.inhT < 50;
        if (!p.gate && !drawing && p.tRel > .15f && e < 2e-5f && p.press < 1e-3f) p.on = false;
        (void)ts;
    }
    float tick(Solo &p) {
        if (++p.tick >= CB) { p.tick = 0; step(p); if (!p.on) return 0; } if (p.wait > 0) return 0;
        p.inc += p.dinc; p.ph += p.inc; if (p.ph >= 1) { p.ph -= 1; p.odd = !p.odd; } float w = TAU * (float)p.ph, c1 = std::cos(w), s1 = std::sin(w), c = c1, sn = s1, o = 0;
        for (int k = 0; k < K; ++k) { p.a[k] += p.da[k]; o += p.a[k] * (c * p.c0[k] - sn * p.s0[k]); float cn = c * c1 - sn * s1; sn = sn * c1 + c * s1; c = cn; }
        if (p.growl > .001f) o *= 1 + p.growl * std::sin(PI * ((float)p.ph + (p.odd ? 1 : 0)));
        /* turbulence: rides on the wave, rings in the tube (peaks near the overtones, never a flat hiss) */
        float n = p.r.bi(), q = 0; for (int b = 0; b < 6; ++b) q += p.bd[b].run(n) * p.ag[b] * (float)(b < 2 ? 3.2f - b : 1.6f - .2f * b) * 1.3f * AIRN[b];
        p.bz += .80f * (q - p.bz); p.breathIn += .80f * (p.bz - p.breathIn); q = p.breathIn;
        q *= 1 + p.pulse * c1; float back = p.tube.read(std::max(2.f, .5f / std::max(p.inc, 1e-5f) - 1)); p.tl += .62f * (back - p.tl); const float in = q - .80f * p.tl; p.tube.push(in); q = .30f * q + .42f * in;
        p.rub1 += .11f * (n - p.rub1); p.rub3 += .22f * (p.rub1 - p.rub3); p.rub2 += .03f * (p.rub3 - p.rub2); q += (p.rub3 - p.rub2) * o * rough;      /* the breath rubs on the raw cane, with the wave */
        /* pads closing */
        p.thump *= .9988f; p.thv += (p.thump * n * .02f * hush - p.thz * .0011f - p.thv * .02f); p.thz += p.thv; 
        return o * 1.414f + q + p.thz * .02f * p.vel * (1 + 3 * s.wood); }
    float rough = .1f, low1 = 0, low2 = 0;      /* the room behind them is wide in its shimmer, its deep part stays in the middle */
    static constexpr float SIDE = .25f;      /* the near walls colour the tone, they must not throw it from side to side. Both sides added are the same as ever */
    static constexpr float AIRN[6] = {2.6f, 1.7f, 1.3f, 2.4f, 2.6f, .55f};
    void render(float *L, float *R, int n) {
        /* nothing sounds and the room is empty: nothing to compute */
        bool any = false; for (auto &p : v) any |= p.on; if (any) still = 0; else if (still > (int)(sr * .4f)) { rest = 9; if (!clean) { rev.clear(); for (auto &h : hall) { std::fill(h.d.b.begin(), h.d.b.end(), 0.f); h.z[0] = h.z[1] = 0; } guard.clear(); clean = true; } std::fill(L, L + n, 0.f); std::fill(R, R + n, 0.f); return; }
        clean = false; { bool held = false; for (auto &p : v) held |= p.on && p.gate; rest = held ? 0 : rest + (float)n / sr; }
        for (auto &p : v) if (p.on) { const float to = s.cleanUp > 0 && p.key > lowest ? s.cleanUp * room((float)p.key + p.tune0) : 0.f; p.cut = p.cut < 0 ? to : p.cut + (to - p.cut) * std::min(1.f, (float)n / (.08f * sr)); }
        rough = .062f * (s.wood < .5f ? 4 * s.wood * s.wood : dB(14 * (s.wood - .5f)));
        if (std::fabs(s.wood - woodNow) > .004f) { woodNow = s.wood; const float q = std::exp2(-SHIFT[s.inst] / 30); for (auto &b : body) { b[0].peak(430 * q, 1.6f, 4 * s.wood, sr); b[1].peak(1180 * q, 2.0f, 13 * s.wood, sr); b[2].peak(2450 * q, 1.7f, 10 * s.wood, sr); } }      /* the cane's own voice */
        const float hc = 1 - std::exp(-TAU * 55 / sr); rev.set(sr, s.size, .25f, .5f, .34f); const float dry = std::cos(s.room * PI / 2), wet = std::sin(s.room * PI / 2), ka = 1 - std::exp(-TAU * 2600 / sr);
        for (int i = 0; i < n; ++i) { float l = 0, r = 0, g[3]{};
            for (int j = 0; j < N; ++j) if (v[j].on) { float x = tick(v[j]); if (!std::isfinite(x)) { v[j].on = false; x = 0; } l += x * std::sqrt(.5f * (1 - v[j].pan)); r += x * std::sqrt(.5f * (1 + v[j].pan)); g[s.mono ? j % 3 : 0] += x;      /* the room's first answer comes from the same walls for every key */ }
            { float *y[2] = {&l, &r}; for (int c = 0; c < 2; ++c) { float &z = *y[c]; hz1[c] += hc * (z - hz1[c]); z -= hz1[c]; hz2[c] += hc * (z - hz2[c]); z -= hz2[c]; for (auto &b : body[c]) z = b.run(z); } }
            if (raw) { L[i] = l; R[i] = r; continue; }
            float el = 0, er = 0; for (int h = 0; h < 3; ++h) { float a, b; hall[h].run(g[h], a, b); if (h & 1) std::swap(a, b); el += a; er += b; }
            { const float mid = .5f * (el + er), side = .5f * SIDE * (el - er); el = mid + side; er = mid - side; }
            l += el * std::min(1.f, 2.4f * s.room); r += er * std::min(1.f, 2.4f * s.room); float wl, wr; rev.run(l, r, wl, wr, 1);
            { float side = .5f * (wl - wr); const float mid = .5f * (wl + wr); low1 += ka * (side - low1); low2 += ka * (low1 - low2); side -= .8f * low2; wl = mid + side; wr = mid - side; }
            l = (l * dry + wl * wet) * s.volume; r = (r * dry + wr * wet) * s.volume;
            guard.run(l, r); L[i] = l; R[i] = r; if (std::fabs(L[i]) + std::fabs(R[i]) > 2e-6f) still = 0; else ++still; } }
};
}
}
