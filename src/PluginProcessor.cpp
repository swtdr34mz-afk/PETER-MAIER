/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PETER MAIER) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace pmp;
namespace al = pm::alive;

juce::String pmp::shownAs(int p, float v)
{
    if (isSwitch(p)) return v > .5f ? "ON" : "OFF";
    if (p == KIND) return scales::SCALES[juce::jlimit(0, scales::NSCALES - 1, juce::roundToInt(v))].name;
    if (p == ROOT) return noteName(juce::roundToInt(v));
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (p == RATE) return juce::String(v, 1) + " Hz";
    return juce::String(juce::roundToInt(v * 100));
}
juce::AudioProcessorValueTreeState::ParameterLayout PeterMaierProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (p >= MPE) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL || p == RATE ? 1.f : .01f); })));
    }
    return l;
}
PeterMaierProcessor::PeterMaierProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "PETERMAIER", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
}
bool PeterMaierProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void PeterMaierProcessor::prepareToPlay(double sr, int block)
{
    solo = al::Players();
    solo.prepare((float)sr); solo.s.mono = true;
    solo.s.volume = .24f; solo.semis = tuning.semis; sounds = fingerNow = -1; nway = iway = 0;
    nheld = 0; soloNote = -1; pedal = false; for (auto &t : tone) t = { false, 0, -1 }; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false);
    cc2 = cc11 = 1; wheel = press1 = 0; ease = 1; untilControls = 0; vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples((int)(sr * .003));
}
void PeterMaierProcessor::controls()
{
    auto g = [](float &a, float b) { a += (b - a) * .10f; };
    if (soloNote >= 0) byHand = false;      /* (a pipe under the mouse: no controller is needed for that) */
    blower.step(); const float turned = blower.wheel() ? 0.f : wheel;      /* (the mod wheel blows: it does nothing else then) */
    g(exprNow, blower.chosen() ? 1.f : juce::jlimit(0.f, 1.f, cc2 * cc11));
    tellScale(); { auto *q = &solo; auto &s = q->s; g(s.air, value(AIR)); g(s.life, value(LIFE)); g(s.vib, value(VIB)); g(q->wheel, turned); g(s.vibHz, value(RATE)); g(s.wood, value(WOOD)); g(s.reed, value(EDGE)); g(s.warm, value(WARM)); g(s.room, value(ROOM)); g(s.size, value(SIZE)); q->expr = exprNow; q->blown = byHand ? -1 : blower.blown(); q->hush = swtd::Breath::fade(q->blown); q->touchOnly = blower.touch() && !byHand; q->pushKey = press1; q->mpe = value(MPE) > .5f; }
}
/* which neighbours a finger may brush: the tones of the scale; without one the player goes by what was just played */
void PeterMaierProcessor::tellScale()
{
    const bool on = value(SCALE) > .5f; const auto &sc = scales::SCALES[juce::jlimit(0, scales::NSCALES - 1, juce::roundToInt(value(KIND)))]; const int root = juce::roundToInt(value(ROOT));
    solo.nSteps = on ? sc.n : 0; for (int i = 0; i < sc.n; i++) solo.steps[i] = (float)((root + sc.st[i]) % 12);
}
/* a pipe under the mouse: it is blown while nobody plays keys; drawn over the pipes it is a run */
void PeterMaierProcessor::hand()
{
    const int f = finger.load(); if (f == fingerNow) return; fingerNow = f; if (soloNote >= 0) return;
    if (f < 0) { hush(); return; }
    const bool bound = sounds >= 0; const int key = pipeTone(juce::jlimit(0, PIPES - 1, f)) + (value(SCALE) > .5f ? scales::pipe(juce::roundToInt(value(KIND)), juce::roundToInt(value(ROOT))) : 0); solo.pipe = key - pipeTone(juce::jlimit(0, PIPES - 1, f)); nway = iway = 0; juce::ignoreUnused(bound); sounds = key; byHand = true; if (blower.chosen()) controls(); solo.noteOn(key, .74f, 0, 1);
}
void PeterMaierProcessor::hush() { nway = iway = 0; if (sounds >= 0) solo.noteOff(sounds); sounds = -1; }
/* the way to a tone. Bound and with GLISS up: over every pipe in between (with SCALE on over the tones of the scale), quick at first and slower towards the end, as a head comes to rest */
void PeterMaierProcessor::go(int key, float v, int ch, bool bound)
{
    const float gl = value(GLISS); nway = iway = 0; const int from = sounds;
    if (bound && from >= 0 && gl > .005f && std::abs(key - from) > 1) {
        uint32_t in = 0; if (value(SCALE) > .5f) { const auto &sc = scales::SCALES[juce::jlimit(0, scales::NSCALES - 1, juce::roundToInt(value(KIND)))]; const int root = juce::roundToInt(value(ROOT)); for (int i = 0; i < sc.n; i++) in |= 1u << ((root + sc.st[i]) % 12); } else for (int i = 0; i < 7; i++) in |= 1u << ((pipeTone(i) + solo.pipe) % 12);
        const int d = key > from ? 1 : -1; for (int k = from + d; k != key && nway < 38; k += d) if (in >> (((k % 12) + 12) % 12) & 1) { way[nway] = { k, 0 }; nway++; }
        for (int i = 0; i < nway; i++) way[i].vel = v * (.88f + .08f * (float)(i + 1) / (float)(nway + 1));
        if (nway > 0) { way[nway++] = { key, v }; wayCh = ch; wayStep = getSampleRate() * (.020 + .085 * gl); wayLeft = 0; nextPipe(); return; } }
    sounds = key; solo.noteOn(key, v, 0, ch);
}
void PeterMaierProcessor::nextPipe() { const auto &w = way[iway++]; sounds = w.key; solo.noteOn(w.key, w.vel, 0, wayCh); wayLeft += wayStep * (.80 + .55 * (double)iway / nway); if (iway >= nway) nway = iway = 0; }
void PeterMaierProcessor::silence() { solo.allOff(); sounds = -1; nway = iway = 0; nheld = 0; soloNote = -1; for (auto &t : tone) t.on = false; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); }
/* one line that is bound: the last key wins, letting it go returns to the one still held */
void PeterMaierProcessor::press(int n, float v, int ch) { lift(-1 - n); if (nheld == 32) { for (int i = 1; i < 32; i++) held[i - 1] = held[i]; nheld--; } held[nheld++] = { n, v, ch }; }
void PeterMaierProcessor::lift(int code) { const int n = code < 0 ? -1 - code : code; int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k; }
/* SCALE: the key becomes a tone of the scale here, once, when it goes down; what already sounds keeps its tone */
void PeterMaierProcessor::play(int n, float v, int ch)
{
    if (tuning.skips(n)) return;
    const bool on = value(SCALE) > .5f; const int root = juce::roundToInt(value(ROOT)); const auto t = scales::map(n, on ? (value(BLACK) > .5f ? scales::BLACK : scales::WHITE) : scales::OFF, juce::roundToInt(value(KIND)), root); tone[n] = t; if (!t.on) return;
    solo.pipe = on ? scales::pipe(juce::roundToInt(value(KIND)), root) : 0; const bool bound = soloNote >= 0; press(n, v, ch); soloNote = n; if (byHand && blower.chosen()) controls(); go(t.key, v, ch, bound);
}
void PeterMaierProcessor::stop(int n)
{
    if (!tone[n].on) return;
    tone[n].on = false;
    lift(n); if (n != soloNote) return;
    if (nheld > 0) { const auto h = held[nheld - 1]; soloNote = h.note; const auto &t = tone[h.note]; if (t.key != tone[n].key) go(t.key, h.vel, h.ch, true); } else { hush(); soloNote = -1; }
}
void PeterMaierProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); isDown[n] = true; waits[n] = false; play(n, m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { const int n = m.getNoteNumber(); isDown[n] = false; if (pedal) waits[n] = true; else stop(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) solo.bend[ch] = 48 * x; else solo.bendAll = 2 * x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) solo.press[ch] = x; else press1 = x; }
    else if (m.isAftertouch()) press1 = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = .05f + 1.05f * x; break; case 11: cc11 = x; break;
        case 121:   /* all controllers back: the pedal is up */
        case 64: pedal = m.getControllerNumber() == 64 && x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (waits[n]) { waits[n] = false; if (!isDown[n]) stop(n); } break; default: break; } }
}
void PeterMaierProcessor::render(float *l, float *r, int n)
{
    float a[2][32];
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 32; }
        if (nway > 0 && wayLeft <= 0) nextPipe(); int k = juce::jmin(n, untilControls); if (nway > 0) { k = juce::jlimit(1, k, (int)std::ceil(wayLeft)); wayLeft -= k; } solo.render(a[0], a[1], k); const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
        const float up = 1 - std::exp(-1.f / (.0004f * (float)getSampleRate())), down = 1 - std::exp(-1.f / (.35f * (float)getSampleRate()));
        for (int i = 0; i < k; i++) {
            vol += (to - vol) * .002f; const float x = vol * a[0][i], y = vol * a[1][i];
            /* a loud tone is eased down, slowly back; the bend at the top is only the last net */
            const float pk = juce::jmax(std::abs(x), std::abs(y)), want = pk > .74f ? .74f / pk : 1.f; ease += (want - ease) * (want < ease ? up : down);
            auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; };
            l[i] = safe(x * ease); r[i] = safe(y * ease); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; ease = 1; } }
        l += k; r += k; n -= k; untilControls -= k; }
}
void PeterMaierProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (L.empty()) return; ++blocks;
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    tuning.update(); hand(); int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; /* (SysEx: nothing here, and copying it would need memory) */ const auto m = meta.getMessage(); const bool blew = blower.take(m); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1) && !blew) handle(m); }
    if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    float e = 0, tremble = 0; uint32_t t = 0, newest = 0; int f = -1;
    for (auto &q : solo.v) if (q.on && q.gate) { e = juce::jmax(e, juce::jlimit(0.f, 1.f, q.env * q.curDyn)); t |= 1u << (((q.key % 12) + 12) % 12); if (q.age >= newest) { newest = q.age; f = juce::jmax(0, q.key - solo.pipe - LOW); tremble = q.vin * std::sin(6.2832f * q.vph); } }
    tones = t; fingers = f; vibShown = tremble; breathShown = e;
}
void PeterMaierProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; bool named[NPARAM] {}; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) { v[s.p] = s.v; named[s.p] = true; }
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p) || named[p]) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void PeterMaierProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); blower.save(st); midiLearn.save(st, *this); tuning.save(st);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void PeterMaierProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); blower.load(t); midiLearn.load(t, *this); tuning.load(t);
        apvts.replaceState(t); }
}
juce::AudioProcessorEditor *PeterMaierProcessor::createEditor() { return new PeterMaierEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new PeterMaierProcessor(); }
