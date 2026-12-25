/* the sound core for the Python tools */
#include "../dsp/panflute.h"
#include "../dsp/scales.h"
using namespace pm::alive;
extern "C" {
struct E { Players p; };
void *mk(float sr) { auto *e = new E; e->p.prepare(sr); return e; } void del(void *e) { delete (E *)e; }
void st(void *e, int i, float x) { auto &p = ((E *)e)->p; auto &s = p.s; switch (i) { case 0: s.inst = (int)x; break; case 1: s.air = x; break; case 2: s.vib = x; break; case 3: s.vibHz = x; break; case 4: s.wood = x; break; case 5: s.slide = x; break; case 6: s.warm = x; break; case 7: s.life = x; break; case 8: p.wheel = x; break; case 9: s.room = x; break; case 10: s.size = x; break; case 11: s.volume = x; break; case 12: s.mono = x > .5f; break; case 13: p.expr = x; break; case 14: p.bendAll = x; break; case 16: s.reed = x; break; case 17: p.pipe = (int)x; break; case 15: p.raw = x > .5f; } }
void steps(void *e, const float *x, int n) { auto &p = ((E *)e)->p; p.nSteps = n; for (int i = 0; i < n; ++i) p.steps[i] = x[i]; }
void on(void *e, int k, float v, float c) { ((E *)e)->p.noteOn(k, v, -1, 1, c); } void off(void *e, int k) { ((E *)e)->p.noteOff(k); }
void rn(void *e, float *l, float *r, int n) { ((E *)e)->p.render(l, r, n); }
int mp(int key, int mode, int scale, int root) { auto t = scales::map(key, mode, scale, root); return t.on ? t.key : -1; } int pp(int scale, int root) { return scales::pipe(scale, root); } int ns() { return scales::NSCALES; } int tn(int s, int i) { return scales::SCALES[s].st[i]; } int nn(int s) { return scales::SCALES[s].n; } const char *nm(int s) { return scales::SCALES[s].name; }
}
