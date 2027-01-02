/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PETER MAIER) */
/* A siku on Andean cloth: two rows of cane, a woven strap, silver discs round turquoise, a sun disc with the scale.
 * Everything is one rendered picture (tools/design/scene.py); light from inside shows which pipe sounds and what is set, and the breath rises from it. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdGrip.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace pm_ui {
class Panel;
class Control : public juce::Component      /* a knob, and the light under its guard, as far as it is turned */
{
public:
    Control(Panel &p, int index, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    static constexpr int SIDE = 166; const int param; float drawn = -1;
private:
    void make(float value);
    Panel &panel; const int index; float start = 0, shade; bool open = false; swtd::Grip grip; juce::Image body; int madeFor = 0;
};
class Bead : public juce::Component         /* a switch: a red bead, alight when it is on */
{
public:
    Bead(Panel &p, int param, juce::Rectangle<int> area);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    bool on() const;
    const int param;
private:
    Panel &panel;
};
class Siku : public juce::Component        /* the pipes and the sun disc: what is clicked, what is lit */
{
public:
    explicit Siku(Panel &p) : panel(p) {}
    ~Siku() override;                         /* a pipe that is still blown with the mouse stops with the window */
    void paint(juce::Graphics &) override;
    bool hitTest(int x, int y) override { return who({ x, y }) >= 0 || onDisc({ x, y }) != NOWHERE; }
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void step(float dt);
    void fit(const pics::Rgb &still, const pics::Rgb &lit);      /* cuts out every light, at the screen's pixels */
    static int who(juce::Point<int>);        /* the pipe there, 0 = the lowest; -1: none */
    enum Place { NOWHERE, GLASS, RING }; static Place onDisc(juce::Point<int>, int *root = nullptr);
    enum { STONES = 3, LAMPS = pmp::PIPES + STONES };      /* first the pipes, then the stones of the switches */
    float lampAt(int i) const { return lamp[i].v; }
    float toneAt(int i) const { return tone[i]; }
    struct Lamp { juce::Image light; juce::Rectangle<float> box; float v = 0, shown = 0; void draw(juce::Graphics &, float level) const; } lamp[LAMPS];
private:
    void menu();
    void set(int param, int v);
    void light(int i, float to, float dt, float up, float down);
    Panel &panel; int hover = -1, seenDisc = -1; bool blowing = false; float tone[12] {}, toneShown[12] {};
};
class Mist : public juce::Component         /* the breath that rises from the pipe; the mouse does not feel it */
{
public:
    Mist() { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &) override;
    void fit(double scale);
    void step(float dt, float breath, int pipe);
    bool busy() const { return !all.empty(); }
private:
    struct Puff { float x, y, vx, vy, t, life, size, turn, spin, a; int kind; }; std::vector<Puff> all; juce::Image pic[4]; float due = 0; juce::Random r { 7 };
    static juce::Rectangle<int> box(const Puff &);
};
class Breath : public swtd::BreathKey      /* what blows the pipes: its name where a sixth stone would stand, and a thread of light as long as the breath that comes in */
{
public:
    explicit Breath(Panel &);
private:
    void draw(juce::Graphics &, const juce::String &says, float level, bool over) override;
    Panel &panel;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Cup : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(PeterMaierProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale);
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void tick(float dt);
    juce::Font font(float h, float kern = 0) const { return juce::Font(juce::FontOptions(face)).withPointHeight(h).withExtraKerningFactor(kern); }
    void hotText(juce::Graphics &, const juce::String &, juce::Rectangle<float>, float height, float kern, float level) const;      /* writing that glows */
    void write(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float most = 1e6f) const;      /* centred on its capitals */
    PeterMaierProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Bead> beads;
    Siku window; Mist mist;
    float quiet = 0;                                                    /* seconds since the host last asked for sound */
    bool unseen = false;                                                /* (tests: the breath rises without a window) */
    Breath blows;
    Cup kofi; Help help { "peter-maier" };
    juce::Image back; pics::Rgb dark, lit, stones; double px = 0; int knobSize = 0; juce::Typeface::Ptr face;
private:
    void timerCallback() override;
    void menu(); void done(bool keep);
    struct Glow { juce::String key; juce::Image im; uint32_t used = 0; }; mutable Glow glows[48]; mutable uint32_t glowClock = 0;
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0; int beatSeen = -1;
};
}
class PeterMaierEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PeterMaierEditor(PeterMaierProcessor &);
    ~PeterMaierEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0910)); }
    void resized() override;
    void sharp() { stopTimer(); nearBefore = 0; timerCallback(); }
    pm_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card; double nearBefore = 0;
    double wanted() const;
    PeterMaierProcessor &proc; bool ready = false;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PeterMaierEditor)
};
