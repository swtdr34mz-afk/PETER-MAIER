/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PETER MAIER) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Keys.h"
using namespace pm_ui; using namespace pmp; using juce::Colour;

/* the layout is that of tools/design/scene.py and assets.py */
namespace {
const Colour GLOW(0xff25d9c4), INK(0xffa8fff0), WOOL(0xffd9cfba), NIGHT(0xff0b0910);      /* one light for everything that shines: turquoise; what is written is the cream of the wool */
const juce::Rectangle<int> DISPLAY(1185, 16, 287, 42), PREV(1186, 16, 46, 42), NEXT(1378, 16, 38, 42), SAVE(1415, 16, 56, 42), NAME(1234, 16, 144, 42);
constexpr float RTONE = 156, RGLASS = 100; constexpr int CELL = 72;
inline float sm(float a, float b, float x) { x = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return x * x * (3 - 2 * x); }
/* the grading of the pictures (tools/design/assets.py), for what is worked out here */
inline float film(float z) { z = 1.1f * juce::jmax(0.0f, z); return 255 * std::pow(juce::jlimit(0.0f, 1.0f, (z * (2.51f * z + .03f)) / (z * (2.43f * z + .59f) + .14f)), 1 / 2.2f); }
/* a picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, juce::Point<float> at, float size, float opacity)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); g.setOpacity(opacity);
    if (std::abs((float)im.getWidth() - size * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(at));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(size / (float)im.getWidth()).translated(at));
}
const auto SMOOTH =
#if JUCE_LINUX
    juce::Graphics::lowResamplingQuality;      /* (no graphics card at work there: every pixel is counted) */
#else
    juce::Graphics::mediumResamplingQuality;
#endif
}

Control::Control(Panel &p, int i, int pr) : param(pr), panel(p), index(i), shade(0.94f + 0.10f * (float)((pr * 37 + 11) % 26) / 25.0f) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ SIDE * .5f, SIDE * .5f }) < 76.0f; }
/* The silver stands still, the turquoise turns with all its veins and its silver-set slit of light, while the lamp and the shine on it stay where they are: three small pictures
 * of every stone (its colour, the light on it, the shine) are put together for exactly this angle. The light under the silver goes as far as the value. */
void Control::make(float v)
{
    drawn = v; const int n = madeFor = panel.knobSize; const auto &S = panel.dark, &B = panel.lit, &T = panel.stones; if (n < 4 || S.w < 4 || B.w < 4 || T.w < 4) return;
    constexpr float HALF = SIDE * .5f; const float KX = KNOB_X[index], KY = KNOB_Y[index], u = (float)SIDE / (float)n, sx = (float)S.w / 1500, sy = (float)S.h / 960, tx = (float)T.w / (11 * CELL), ty = (float)T.h / (3 * CELL);
    const float turn = juce::degreesToRadians(v * 270.0f - 135.0f), cs = std::cos(turn), sn = std::sin(turn), ax = AXIS_X[index] - KX, ay = AXIS_Y[index] - KY, dim = VIGNETTE[index];
    struct Hair { float x, y, c, s, l, a; } hair[7]; juce::Random r(param * 7919 + 13); for (auto &h : hair) { const float q = 26 * std::sqrt(r.nextFloat()), a = r.nextFloat() * 6.28f, w = r.nextFloat() * 6.28f; h = { q * std::cos(a), q * std::sin(a), std::cos(w), std::sin(w), 4 + 9 * r.nextFloat(), .010f + .020f * r.nextFloat() }; }
    auto b = pics::blank(n, n);
    auto tap = [](const pics::Rgb &im, float x, float y, float *o) { x = juce::jlimit(0.0f, (float)im.w - 1.01f, x); y = juce::jlimit(0.0f, (float)im.h - 1.01f, y); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im.p[(size_t)((j * im.w + i) * 3)], *c = a + im.w * 3; for (int z = 0; z < 3; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + 3] * p) * (1 - q) + ((float)c[z] * (1 - p) + (float)c[z + 3] * p) * q; };
    auto map = [&](int row, float x, float y, float most, float *o) { constexpr float e = CELL * .5f - 1; tap(T, ((float)(index * CELL) + CELL * .5f + juce::jlimit(-e, e, x)) * tx - .5f, ((float)(row * CELL) + CELL * .5f + juce::jlimit(-e, e, y)) * ty - .5f, o); for (int z = 0; z < 3; z++) { const float q = o[z] / 255; o[z] = q * q * most; } };
    {
        const juce::Image::BitmapData bd(b, juce::Image::BitmapData::writeOnly); const float any = sm(0, .02f, v);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            const float dx = ((float)x + .5f) * u - HALF, dy = ((float)y + .5f) * u - HALF, d = std::sqrt(dx * dx + dy * dy); if (d > 82.5f) continue;
            float k[3], q0[3], l[3]; const float X = (KX + dx) * sx - .5f, Y = (KY + dy) * sy - .5f; tap(S, X, Y, q0); tap(B, X, Y, l); for (int z = 0; z < 3; z++) k[z] = q0[z];
            /* the light under the silver: from the lower left round to the value */
            const float at = (std::atan2(dx, -dy) * 57.29578f + 135) / 270, soft = .006f + .030f * sm(68, 80, d), on = any * sm(-soft, soft, v - at) * sm(-.03f, .004f, at) * (1 - sm(75, 82.5f, d)) * sm(33, 36, d); float most = 0; for (int z = 0; z < 3; z++) { const float e = juce::jmax(0.0f, l[z] - q0[z]) * on; most = juce::jmax(most, e); k[z] += e; }
            const float ex = dx - ax, ey = dy - ay, e = std::sqrt(ex * ex + ey * ey);
            if (e < 32) {
                const float qx = ex * cs + ey * sn, qy = ey * cs - ex * sn; float c[3], li[3], sh[3]; map(0, qx, qy, 1, c); map(1, ex, ey, MOST_LIGHT, li); map(2, ex, ey, MOST_SHINE, sh); for (auto &q : sh) q = q / (1 + 1.6f * q);      /* (the lamp's mirror image must not look like the pointer) */
                float worn = 0; for (auto &h : hair) { const float zx = qx - h.x, zy = qy - h.y, w = zx * h.c + zy * h.s, g = zy * h.c - zx * h.s; if (w > 0 && w < h.l) worn += h.a * std::exp(-g * g * 9) * (1 - w / h.l); }
                /* the slit: its silver frame, the light in it, what falls out on the stone */
                auto edge = [](float x_, float y_, float w, float h, float rad) { const float a = std::abs(x_) - w + rad, q = std::abs(y_) - h + rad; return std::hypot(juce::jmax(0.0f, a), juce::jmax(0.0f, q)) + juce::jmin(0.0f, juce::jmax(a, q)) - rad; };
                const float py = qy + 19.5f, frame = edge(qx, py, 3.6f, 9.2f, 2.0f), slit = edge(qx, py, 1.55f, 7.0f, 1.3f), fr = 1 - sm(-.5f, .5f, frame), sl = 1 - sm(-.5f, .5f, slit), shade = sm(0, 2.4f, frame) , fall = .30f * std::exp(-juce::jmax(0.0f, slit) / 4.2f);
                const float nx = edge(qx + .5f, py, 3.6f, 9.2f, 2.0f) - edge(qx - .5f, py, 3.6f, 9.2f, 2.0f), ny = edge(qx, py + .5f, 3.6f, 9.2f, 2.0f) - edge(qx, py - .5f, 3.6f, 9.2f, 2.0f), wx = nx * cs - ny * sn, wy = nx * sn + ny * cs, bevel = juce::jlimit(.0f, 1.0f, sm(-2.2f, -.3f, frame)), lamp = .50f - .62f * bevel * (wx * .62f + wy * .78f);
                static const float SILV[3] = { .74f, .70f, .64f }, LIT[3] = { .012f, .62f, .52f }; const float in = 1 - sm(29.3f, 30.9f, e);
                for (int z = 0; z < 3; z++) { float o = c[z] * li[z] * (.62f + .38f * shade) + sh[z] + worn * li[z]; o += (SILV[z] * juce::jmax(.04f, lamp) * li[z] * .95f + .30f * sh[z] - o) * fr; o += LIT[z] * fall; o += (LIT[z] * 2.2f + .13f - o) * sl; k[z] += (film(o * dim) - k[z]) * in; } }
            const float A = juce::jmax(1 - sm(74, 76, d), juce::jmin(1.0f, most / 16)); if (A < .004f) continue; const int a8 = juce::roundToInt(255 * A); int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, a8, juce::roundToInt(k[z] * A)); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)o[0], (uint8_t)o[1], (uint8_t)o[2]); }
    }
    body = pics::finished(b);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(); if (std::abs(n - drawn) > 1e-5f || madeFor != panel.knobSize) make(n);
    if (body.isValid()) exact(g, body, {}, SIDE, 1);
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(INK); g.drawEllipse(SIDE * .5f - 78, SIDE * .5f - 78, 156, 156, 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); repaint(); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); repaint(); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; grip.take(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Bead::Bead(Panel &p, int pr, juce::Rectangle<int> area) : param(pr), panel(p) { setBounds(area); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(shownAs(pr, 1)); }
bool Bead::on() const { return panel.proc.value(param) > .5f; }
void Bead::paint(juce::Graphics &g)
{
    const auto c = juce::Point<float>(16, (float)getHeight() * .5f); if (isMouseOver()) { g.setColour(WOOL.withAlpha(.65f)); g.drawEllipse(c.x - 14, c.y - 14, 28, 28, 1.3f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(INK); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Bead::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(on() ? 0.0f : 1.0f); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

/* ---- the siku. There are two pictures: everything dark, and everything alight. Each light is cut out of the second one and laid over the first, as strong as it shines. */
namespace {
float toMouth(int i, float x, float y) { const float dx = (x - MOUTH_X[i]) / MOUTH_R[i], dy = (y - MOUTH_Y[i]) / (MOUTH_R[i] * (y < MOUTH_Y[i] ? .62f : .50f)); return std::sqrt(dx * dx + dy * dy); }      /* 1 = its rim; the lip at the back stands higher */
}
void Siku::fit(const pics::Rgb &a, const pics::Rgb &b)
{
    const float s = (float)a.w / 1500.0f; std::vector<juce::Image> made((size_t)LAMPS);
    pics::each(LAMPS, [&](int l) {
        const bool pipe = l < PIPES; const juce::Point<float> c = pipe ? juce::Point<float>(MOUTH_X[l], MOUTH_Y[l]) : juce::Point<float>(STONE_X[l - PIPES], STONE_Y); const float R = pipe ? MOUTH_R[l] : 0;
        const auto r = (pipe ? juce::Rectangle<float>(c.x - 1.55f * R, juce::jmax(66.0f, c.y - 1.05f * R), 3.1f * R, 2.1f * R) : juce::Rectangle<float>(70, 60).withCentre(c)).getIntersection({ 0, 4, 1500, 556 });
        const auto q = r.transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, a.w, a.h }); auto im = pics::blank(q.getWidth(), q.getHeight()); lamp[l].box = q.toFloat() / s; { const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) {
            const size_t i = (size_t)(((y + q.getY()) * a.w + x + q.getX()) * 3); const uint8_t *A = &a.p[i], *B = &b.p[i]; const int most = juce::jmax(B[0] - A[0], B[1] - A[1], B[2] - A[2]); if (most < 3) continue;
            const float X = ((float)(x + q.getX()) + .5f) / s, Y = ((float)(y + q.getY()) + .5f) / s; float w;
            if (pipe) { const float d = toMouth(l, X, Y); float other = 9; for (int j = juce::jmax(0, l - 3); j <= juce::jmin(PIPES - 1, l + 3); j++) if (j != l) other = juce::jmin(other, toMouth(j, X, Y));      /* what lies nearer to another mouth is that one's light; the front row stands before the back row */
                const bool front = (l & 1) == 0; const float share = other / (d + other + 1e-4f); w = (1 - sm(1.12f, 1.62f, d)) * (front ? sm(.40f, .52f, share) : sm(.48f, .60f, share)); }
            else w = 1 - sm(12, 29, std::hypot(X - c.x, Y - c.y));
            const float on = sm(2, 22, (float)most) * w; const int A8 = juce::jlimit(0, 255, juce::roundToInt(255 * on)); ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, (int)((float)B[0] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[1] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[2] * on))); } }
        made[(size_t)l] = im; });
    for (int i = 0; i < LAMPS; i++) lamp[i].light = pics::finished(made[(size_t)i]);
}
void Siku::Lamp::draw(juce::Graphics &g, float v) const { if (v >= .004f && light.isValid()) exact(g, light, box.getPosition(), box.getWidth(), juce::jmin(1.0f, v)); }
/* the front row down to the strap, the back row where it looks out between them */
int Siku::who(juce::Point<int> p)
{
    const float x = (float)p.x, y = (float)p.y; if (y > 312) return -1;
    for (int row = 0; row < 2; row++) for (int i = row; i < PIPES; i += 2) if (toMouth(i, x, y) < 1.04f || (std::abs(x - MOUTH_X[i]) < MOUTH_R[i] && y > MOUTH_Y[i])) return i;
    return -1;
}
Siku::Place Siku::onDisc(juce::Point<int> p, int *root)
{
    const float x = (float)p.x - SUN_X, y = (float)p.y - SUN_Y, r = std::hypot(x, y); if (r < RGLASS) return GLASS; if (r > 194) return NOWHERE;
    if (root != nullptr) *root = (juce::roundToInt(std::atan2(x, -y) / juce::MathConstants<float>::twoPi * 12) + 12) % 12;
    return RING;
}
void Siku::set(int pr, int v) { auto *p = panel.proc.param(pr); const float to = p->convertTo0to1((float)v); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); } panel.say(juce::String(DEF[pr].name) + "   " + shownAs(pr, (float)v)); }
void Siku::mouseMove(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root); const int h = at == NOWHERE ? who(e.getPosition()) : at == GLASS ? 100 : 200 + root; if (h == hover) return;
    hover = h; setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (h >= 200) panel.say(juce::String("ROOT   ") + noteName(root), 900); else if (h == 100) panel.say("SCALE   " + shownAs(KIND, panel.proc.value(KIND)), 900);
    else if (h >= 0) { const bool on = panel.proc.value(SCALE) > .5f; const int k = pipeTone(h) + (on ? scales::pipe(juce::roundToInt(panel.proc.value(KIND)), juce::roundToInt(panel.proc.value(ROOT))) : 0); panel.say("PIPE   " + juce::String(noteName(k)) + juce::String(k / 12 - 1), 900); }
}
void Siku::mouseExit(const juce::MouseEvent &) { hover = -1; }
void Siku::menu()
{
    juce::PopupMenu m; const int now = juce::roundToInt(panel.proc.value(KIND)); for (int i = 0; i < scales::NSCALES; i++) m.addItem(1 + i, scales::SCALES[i].name, true, i == now);
    juce::Component::SafePointer<Siku> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(120, 60).withCentre({ (int)SUN_X, (int)SUN_Y }))), [me](int r) { if (me != nullptr && r > 0) me->set(KIND, r - 1); });
}
void Siku::mouseDown(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root);
    if (e.mods.isPopupMenu()) { if (at != NOWHERE) swtd::MidiLearn::showMenuFor(*this, panel.proc.param(at == GLASS ? KIND : ROOT)); return; }
    if (at == GLASS) menu(); else if (at == RING) set(ROOT, root); else if (const int i = who(e.getPosition()); i >= 0) { blowing = true; panel.proc.touch(i); }
}
void Siku::mouseDrag(const juce::MouseEvent &e) { if (!blowing) return; if (const int i = who({ e.x, juce::jlimit(130, 300, e.y) }); i >= 0) panel.proc.touch(i); }
Siku::~Siku() { if (blowing) panel.proc.touch(-1); }
void Siku::mouseUp(const juce::MouseEvent &) { if (blowing) panel.proc.touch(-1); blowing = false; }
void Siku::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    const auto at = onDisc(e.getPosition()); if (at == NOWHERE) return; const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    const int pr = at == GLASS ? KIND : ROOT, n = pr == KIND ? scales::NSCALES : 12; set(pr, ((juce::roundToInt(panel.proc.value(pr)) + (s > 0 ? 1 : -1)) % n + n) % n);
}
void Siku::light(int i, float to, float dt, float up, float down)
{
    auto &l = lamp[i]; l.v += (to - l.v) * juce::jmin(1.0f, dt * (to > l.v ? up : down)); if (std::abs(l.v - to) < 0.004f) l.v = to;
    if (std::abs(l.v - l.shown) > 0.008f || (l.v == to && l.shown != to)) { l.shown = l.v; repaint(l.box.getSmallestIntegerContainer().expanded(1)); }
}
void Siku::step(float dt)
{
    const bool alive = panel.quiet < .6f; const int f = alive ? panel.proc.fingered() : -1, now = f < 0 ? -1 : pipeOf(f); const float blow = alive ? juce::jmin(1.0f, .55f + .60f * panel.proc.breath()) * (1 + .10f * panel.proc.trembling()) : 0;
    for (int i = 0; i < PIPES; i++) light(i, i == now ? juce::jmin(1.0f, blow) : 0.0f, dt, 30, 9);
    for (int i = 0; i < STONES; i++) light(PIPES + i, panel.beads[i]->on() ? 1.0f : 0.0f, dt, 16, 16);
    const uint32_t t = alive ? panel.proc.sounding() : 0; for (int i = 0; i < 12; i++) { const float to = (t >> i & 1) ? 1.0f : 0.0f; tone[i] += (to - tone[i]) * juce::jmin(1.0f, dt * (to > tone[i] ? 24.f : 7.f)); if (std::abs(tone[i] - to) < .01f) tone[i] = to; if (std::abs(tone[i] - toneShown[i]) > .02f || (tone[i] == to && toneShown[i] != to)) { toneShown[i] = tone[i]; const float a = (float)i * juce::MathConstants<float>::twoPi / 12; repaint(juce::Rectangle<float>(62, 62).withCentre({ SUN_X + RTONE * std::sin(a), SUN_Y - RTONE * std::cos(a) }).getSmallestIntegerContainer()); } }
    const int d = juce::roundToInt(panel.proc.value(ROOT)) + 16 * juce::roundToInt(panel.proc.value(KIND)) + (panel.proc.value(SCALE) > .5f ? 4096 : 0) + (panel.proc.value(BLACK) > .5f ? 8192 : 0); if (d != seenDisc) { seenDisc = d; repaint(juce::Rectangle<float>(396, 396).withCentre({ SUN_X, SUN_Y }).getSmallestIntegerContainer()); }
}
void Siku::paint(juce::Graphics &g)
{
    const auto clip = g.getClipBounds().toFloat(); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    for (int i = 1; i < PIPES; i += 2) if (lamp[i].shown > .004f && clip.intersects(lamp[i].box)) lamp[i].draw(g, lamp[i].shown);
    for (int i = 0; i < LAMPS; i++) if ((i >= PIPES || !(i & 1)) && lamp[i].shown > .004f && clip.intersects(lamp[i].box)) lamp[i].draw(g, lamp[i].shown);
    if (!clip.intersects(juce::Rectangle<float>(396, 396).withCentre({ SUN_X, SUN_Y }))) return;
    /* the twelve stones: the tones of the scale alight, a ring round the root, a bright one round what sounds */
    const auto &sc = scales::SCALES[juce::roundToInt(panel.proc.value(KIND))]; const int root = juce::roundToInt(panel.proc.value(ROOT)); const bool on = panel.proc.value(SCALE) > .5f; uint32_t in = 0; for (int i = 0; i < sc.n; i++) in |= 1u << ((root + sc.st[i]) % 12);
    const Colour pale(0xff5c8480);
    for (int i = 0; i < 12; i++) {
        const float a = (float)i * juce::MathConstants<float>::twoPi / 12; const juce::Point<float> c(SUN_X + RTONE * std::sin(a), SUN_Y - RTONE * std::cos(a)); const auto r = juce::Rectangle<float>(62, 62).withCentre(c); if (!clip.intersects(r)) continue; const bool yes = !on || (in >> i & 1);
        const float ring = juce::jmax(on && i == root ? .45f : 0.0f, toneShown[i]); if (ring > .01f) { for (float w = 7; w > 1.5f; w -= 1.4f) { g.setColour(GLOW.withAlpha(.11f * ring)); g.drawEllipse(juce::Rectangle<float>(33, 33).withCentre(c), w); } g.setColour(GLOW.interpolatedWith(INK, .4f).withAlpha(ring)); g.drawEllipse(juce::Rectangle<float>(33, 33).withCentre(c), 1.8f); }
        if (yes) panel.hotText(g, noteName(i), r, 19.5f, .01f, on ? 1.0f : .62f); else { g.setColour(pale); panel.write(g, noteName(i), c, 19.5f, .01f); } }
    if (!clip.intersects(juce::Rectangle<float>(200, 200).withCentre({ SUN_X, SUN_Y }))) return;
    panel.hotText(g, sc.name, juce::Rectangle<float>(176, 60).withCentre({ SUN_X, SUN_Y - (on ? 20.f : 12.f) }), 45, .045f, on ? 1.0f : .45f); panel.hotText(g, on ? "ON " + juce::String(noteName(root)) : "SCALE OFF", juce::Rectangle<float>(150, 40).withCentre({ SUN_X, SUN_Y + (on ? 22.f : 28.f) }), 23, .07f, on ? 1.0f : .8f); if (on) { g.setColour(pale.brighter(.25f)); panel.write(g, panel.proc.value(BLACK) > .5f ? "BLACK KEYS" : "WHITE KEYS", { SUN_X, SUN_Y + 51 }, 16, .08f); }
}

/* ---- the breath: soft puffs that rise from the mouth, spread and are gone */
void Mist::fit(double scale)
{
    const int n = juce::jlimit(32, 192, juce::roundToInt(96 * scale)); for (int k = 0; k < 4; k++) {
        juce::Random q(k * 911 + 5); float g[8][8][3]; for (auto &a : g) for (auto &b : a) for (auto &c : b) c = q.nextFloat(); auto im = pics::blank(n, n);
        auto noise = [&](float x, float y, int o) { const int i = (int)x, j = (int)y; const float u = sm(0, 1, x - (float)i), v = sm(0, 1, y - (float)j); auto z = [&](int a, int b) { return g[a & 7][b & 7][o]; }; return (z(i, j) * (1 - u) + z(i + 1, j) * u) * (1 - v) + (z(i, j + 1) * (1 - u) + z(i + 1, j + 1) * u) * v; };
        { const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const float X = ((float)x + .5f) / (float)n, Y = ((float)y + .5f) / (float)n, d = 2 * std::hypot(X - .5f, Y - .5f), m = .5f * noise(X * 3, Y * 3, 0) + .32f * noise(X * 5.7f, Y * 5.7f, 1) + .18f * noise(X * 6.9f, Y * 6.9f, 2), a = std::pow(1 - sm(.05f, 1, d), 1.2f) * sm(.22f, .74f, m); const int A = (int)(255 * a); ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A, (uint8_t)(A * 70 / 255), (uint8_t)(A * 226 / 255), (uint8_t)(A * 208 / 255)); } }
        pic[k] = pics::finished(im); }
}
juce::Rectangle<int> Mist::box(const Puff &p) { return juce::Rectangle<float>(p.size * 1.5f, p.size * 1.5f).withCentre({ p.x, p.y }).getSmallestIntegerContainer().expanded(1); }
void Mist::step(float dt, float breath, int pipe)
{
    for (auto &p : all) { repaint(box(p)); p.t += dt; p.vx += dt * 14 * std::sin(p.y * .05f + p.turn); p.vy *= 1 - .55f * dt; p.x += p.vx * dt; p.y += p.vy * dt; p.size += 40 * dt; p.turn += p.spin * dt; repaint(box(p)); }
    all.erase(std::remove_if(all.begin(), all.end(), [](const Puff &p) { return p.t > p.life; }), all.end());
    if (pipe < 0 || breath < .05f) { due = 0; return; }
    due += dt * (6 + 9 * breath); while (due > 1 && all.size() < 40) { due -= 1; const float R = MOUTH_R[pipe]; all.push_back({ MOUTH_X[pipe] + R * .5f * (r.nextFloat() - .5f), MOUTH_Y[pipe] - 6 - 8 * r.nextFloat(), 26 * (r.nextFloat() - .42f), -(58 + 62 * breath) * (.7f + .6f * r.nextFloat()), 0, .9f + .6f * r.nextFloat(), R * (.62f + .3f * r.nextFloat()), 6.28f * r.nextFloat(), .8f * (r.nextFloat() - .5f), .15f + .22f * breath, r.nextInt(4) }); }
}
void Mist::paint(juce::Graphics &g)
{
    const auto clip = g.getClipBounds(); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    for (auto &p : all) { const float z = p.t / p.life, a = p.a * sm(0, .16f, z) * (1 - sm(.30f, 1, z)) * sm(66, 92, p.y - p.size * .25f); if (a < .004f || !clip.intersects(box(p)) || !pic[p.kind].isValid()) continue;
        g.setOpacity(a); const auto &im = pic[p.kind]; const float s = p.size / (float)im.getWidth(), h = .5f * (float)im.getWidth(); g.drawImageTransformed(im, juce::AffineTransform::translation(-h, -h).scaled(s).rotated(p.turn).translated(p.x, p.y)); }
}

Breath::Breath(Panel &p) : swtd::BreathKey(p.proc.blower, "WHAT BLOWS THE PIPES"), panel(p) {}
void Breath::draw(juce::Graphics &g, const juce::String &says, float level, bool over)
{
    const float x = (float)getWidth() * .5f; g.setColour(WOOL.withAlpha(over ? 1.f : .96f)); panel.write(g, "BREATH", { x, 14 }, 21, .05f);
    panel.hotText(g, says, juce::Rectangle<float>((float)getWidth() - 8, 40).withCentre({ x, 104.f }), 25, .05f, 1); if (level >= 0) thread(g, { x - 52, 104.f + 24, 104, 2.4f }, level, WOOL.withAlpha(.20f), GLOW, INK);
}
Panel::Panel(PeterMaierProcessor &p) : proc(p), window(*this), blows(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("BarlowCondensedBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    window.setBounds(0, 0, W, 870); addAndMakeVisible(window);
    auto bead = [&](int pr, juce::Rectangle<int> r) { addAndMakeVisible(beads.add(new Bead(*this, pr, r))); }; bead(SCALE, { 820, 20, 84, 34 }); bead(BLACK, { 920, 20, 128, 34 }); bead(MPE, { 1056, 20, 68, 34 });
    for (int i = 0; i < 11; i++) { auto *c = controls.add(new Control(*this, i, i)); c->setBounds((int)KNOB_X[i] - Control::SIDE / 2, (int)KNOB_Y[i] - Control::SIDE / 2, Control::SIDE, Control::SIDE); addAndMakeVisible(c); }
    help.withTuning(proc.tuning).withZoom().withManual(kManual, "PETER MAIER"); help.setBounds(301, 22, 30, 30); addAndMakeVisible(help); kofi.setBounds(339, 22, 30, 30); addAndMakeVisible(kofi);
    blows.setBounds((int)KNOB_X[10] + 166 - 64, 672, 128, 150); addAndMakeVisible(blows);
    mist.setBounds(0, 0, W, 330); addAndMakeVisible(mist);
    entry.setBounds(NAME.reduced(2, 4)); entry.setFont(font(21)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", GLOW.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff061312)); entry.setColour(juce::TextEditor::outlineColourId, GLOW.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, GLOW); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, GLOW.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry); mist.toFront(false); entry.toFront(false);
    startTimerHz(60);
}
/* the knobs in three groups: a click on their names brings them near */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; auto add = [&](int a, int b) { const float x = KNOB_X[a] - 82, w = KNOB_X[b] - KNOB_X[a] + 164, y = KNOB_Y[a]; v.push_back({ { x, y - 111, w, 198 }, { x + 4, y - 107, w - 8, 24 } }); }; add(0, 2); add(3, 5); add(6, 10);
    return v;
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](double v) { return juce::jmax(1, juce::roundToInt(v * s)); }; const int w = at(W), h = at(H), cell = at(Control::SIDE);
    pics::each(3, [&](int i) { if (i == 0) dark = pics::sized("panel_jpg", w, h); else if (i == 1) lit = pics::sized("lit_jpg", w, h); else stones = pics::sized("stones_png", at(11 * CELL), at(3 * CELL)); });
    knobSize = cell; window.fit(dark, lit); mist.fit(s); back = pics::finished(pics::image(dark)); for (auto *k : controls) k->drawn = -1; repaint();
}
void Panel::write(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float most) const
{
    auto f = font(h, kern); float w = juce::GlyphArrangement::getStringWidth(f, t) - kern * h; if (w > most) { f = f.withHeight(f.getHeight() * most / w); h *= most / w; w = most; }
    juce::GlyphArrangement a; a.addLineOfText(f, t, c.x - w * .5f, c.y + .35f * h); a.draw(g);
}
void Panel::hotText(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float h, float kern, float level) const
{
    auto f = font(h, kern); const float w = juce::GlyphArrangement::getStringWidth(f, t); if (w > r.getWidth()) f = f.withHeight(f.getHeight() * juce::jmax(.5f, r.getWidth() / w)); g.setFont(f);
    /* its glow: the writing twice out of focus, kept until it says something else */
    const float k = juce::jlimit(.5f, 1.5f, (float)px * .5f), rim = 16; const juce::String key = t + "/" + juce::String(f.getHeight(), 1) + "/" + juce::String(k, 2); auto *at = &glows[0]; for (auto &q : glows) { if (q.key == key) { at = &q; break; } if (q.used < at->used) at = &q; }
    if (at->key != key) {
        const int gw = juce::roundToInt((juce::jmin(w, r.getWidth()) + 2 * rim) * k), gh = juce::roundToInt((h + 2 * rim) * k); auto soft = pics::blank(gw, gh); { juce::Graphics q(soft); q.addTransform(juce::AffineTransform::scale(k)); q.setFont(f); q.setColour(juce::Colours::white); q.drawText(t, juce::Rectangle<float>(0, 0, (float)gw / k, (float)gh / k), juce::Justification::centred, false); }
        const size_t n = (size_t)(gw * gh); std::vector<float> a(n), sum(n); juce::Image::BitmapData b(soft, juce::Image::BitmapData::readWrite); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) a[(size_t)(y * gw + x)] = (float)b.getPixelPointer(x, y)[juce::PixelARGB::indexA];
        auto blur = [&](float sigma) { std::vector<float> c((size_t)(2 * (int)(3 * sigma) + 1)), z(n); const int R = (int)c.size() / 2; float all = 0; for (int i = -R; i <= R; i++) all += c[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sigma * sigma)); for (auto &v : c) v /= all;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, gw - 1 - x); i++) v += c[(size_t)(i + R)] * a[(size_t)(y * gw + x + i)]; z[(size_t)(y * gw + x)] = v; }
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, gh - 1 - y); i++) v += c[(size_t)(i + R)] * z[(size_t)((y + i) * gw + x)]; sum[(size_t)(y * gw + x)] += v * (sigma < 3 * k ? .75f : 1.05f); } }; blur(1.7f * k); blur(5.0f * k);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const int v = (int)juce::jmin(255.0f, sum[(size_t)(y * gw + x)]); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)v, (uint8_t)(v * 14 / 255), (uint8_t)(v * 214 / 255), (uint8_t)(v * 190 / 255)); }
        at->key = key; at->im = pics::finished(soft); }
    at->used = ++glowClock; g.setOpacity(level); g.drawImage(at->im, juce::Rectangle<float>((float)at->im.getWidth() / k, (float)at->im.getHeight() / k).withCentre(r.getCentre()));
    g.setColour(INK.interpolatedWith(juce::Colours::white, .30f).withAlpha(level)); g.drawText(t, r, juce::Justification::centred, false);
}
void Panel::paint(juce::Graphics &g)
{
    if (back.isValid()) exact(g, back, {}, W, 1); else g.fillAll(NIGHT);
    if (!g.getClipBounds().intersects(DISPLAY)) return;
    hotText(g, shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName(), NAME.toFloat().reduced(1, 0), 25, 0.06f, 1);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 7, c.x - d * 5, c.y + 7, c.x + d * 6, c.y); g.setColour(GLOW.withAlpha(.042f)); for (float w = 1.5f; w < 17; w += 1.5f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved)); g.setColour(INK); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1); hotText(g, entry.isVisible() ? "OK" : "SAVE", SAVE.toFloat(), 18, 0.05f, .95f);
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
/* the two helpers are woollen like the writing */
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(GLOW.withAlpha(.30f)); g.fillEllipse(c); }
    g.setColour(WOOL.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.8f); if (auto *p = dynamic_cast<Panel *>(getParentComponent())) p->write(g, "?", c.getCentre(), 20, 0);
}
void Cup::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(GLOW.withAlpha(.30f)); g.fillEllipse(c); } g.setColour(WOOL.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f);
    const float w = c.getWidth() * .54f, h = w * 14 / 16; const auto b = c.withSizeKeepingCentre(w, h).translated(.6f, .6f); const auto tf = juce::AffineTransform::scale(w / 16, h / 14).translated(b.getX(), b.getY()); juce::Path cup, handle;
    cup.startNewSubPath(1.2f, 3.6f); cup.lineTo(11.8f, 3.6f); cup.lineTo(11.8f, 8.0f); cup.quadraticTo(11.8f, 12.2f, 8.0f, 12.2f); cup.lineTo(5.0f, 12.2f); cup.quadraticTo(1.2f, 12.2f, 1.2f, 8.0f); cup.closeSubPath(); cup.addRoundedRectangle(0.4f, 2.4f, 12.2f, 1.5f, 0.75f);
    handle.startNewSubPath(12, 4.8f); handle.lineTo(13.2f, 4.8f); handle.quadraticTo(15.0f, 4.8f, 15.0f, 6.4f); handle.quadraticTo(15.0f, 8.1f, 13.2f, 8.1f); handle.lineTo(12, 8.1f); g.fillPath(cup, tf); g.strokePath(handle, juce::PathStrokeType(1.7f * w / 16), tf);
}
void Panel::tick(float dt)
{
    if (const int b = proc.beat(); b != beatSeen) { beatSeen = b; quiet = 0; } else quiet += dt;      /* the host stopped asking for sound in the middle of a tone: nobody plays */
    window.step(dt); blows.tick(); if (isShowing() || unseen) { const int f = quiet < .6f ? proc.fingered() : -1; mist.step(dt, f < 0 ? 0.0f : proc.breath(), f < 0 ? -1 : pipeOf(f)); }
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

PeterMaierEditor::PeterMaierEditor(PeterMaierProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, INK, NIGHT), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "peter-maier", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<pm_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<pm_ui::Bead *>(&c)) f.label = DEF[b->param].name;
        else if (&c == &panel.window) f.label = Siku::onDisc(at) != Siku::NOWHERE ? "THE SUN" : "THE PIPES";
        else if (&c == &panel.blows) f.label = "BREATH";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("PETER MAIER", false);
    if (welcome::pending("PETER MAIER")) {
        welcome::Card::Info i; i.plugin = "PETER MAIER"; i.title = "PETER MAIER"; i.signature = { "CONDOR AT DAWN", "ALTIPLANO", "PEDESTRIAN ZONE" }; i.glow = GLOW;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<PeterMaierEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
PeterMaierEditor::~PeterMaierEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double PeterMaierEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void PeterMaierEditor::timerCallback()      /* also when the window moves to a screen with other pixels; under a section zoom the pictures are made larger, once it has arrived */
{
    const double s = wanted(), at = zoom.zoomedSection() < 0 ? s : juce::jlimit(s, juce::jmax(s, 2.0), s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth()));
    if (std::abs(at - nearBefore) < 1e-4 || nearBefore <= 0) panel.fit(at);
    nearBefore = at; startTimer(150);
}
void PeterMaierEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
