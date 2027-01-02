/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PETER MAIER) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "panflute.h"
#include "scales.h"
#include "SwtdMidiLearn.h"
#include "SwtdBreath.h"
#include "SwtdTuning.h"

namespace pmp {
enum Param { EDGE, AIR, WOOD, WARM, LIFE, GLISS, VIB, RATE, ROOM, SIZE, VOL, MPE, SCALE, BLACK, KIND, ROOT, NPARAM };
inline bool isSwitch(int p) { return p == MPE || p == SCALE || p == BLACK; }
constexpr int PIPES = 22, LOW = 55;      /* one pipe for every tone of G major, G3 to G6 */
inline int pipeTone(int i) { static const int M[7] = { 0, 2, 4, 5, 7, 9, 11 }; return LOW + M[i % 7] + 12 * (i / 7); }
/* the pipe a tone is blown on (semitones above the lowest): its own, or the next higher one, tilted */
inline int pipeOf(int semi) { for (int i = 0; i < PIPES; i++) if (pipeTone(i) - LOW >= semi) return i; return PIPES - 1; }
inline const char *noteName(int pc) { static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return N[((pc % 12) + 12) % 12]; }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p < VOL; }        /* the scale and its root belong to the piece, not to the sound */
struct Def { const char *id, *name; float lo, hi, def; const char *unit; };
/* the start values = INIT = the first listening example, the approved sound (25.12.2026) */
inline const Def DEF[NPARAM] = {
    { "edge", "EDGE", 0, 1, .50f, "" }, { "air", "AIR", 0, 1, .50f, "" }, { "wood", "WOOD", 0, 1, .22f, "" }, { "warm", "WARM", 0, 1, .40f, "" }, { "life", "LIFE", 0, 1, .50f, "" }, { "gliss", "GLISS", 0, 1, 0, "" },
    { "vib", "VIBRATO", 0, 1, .55f, "" }, { "rate", "RATE", 2.5f, 7, 4.9f, "Hz" }, { "room", "ROOM", 0, 1, .34f, "" }, { "size", "SIZE", 0, 1, .64f, "" }, { "vol", "VOLUME", -30, 12, 0, "dB" },
    { "mpe", "MPE", 0, 1, 1, "" }, { "scale", "SCALE", 0, 1, 1, "" }, { "black", "BLACK KEYS", 0, 1, 0, "" }, { "kind", "SCALE KIND", 0, scales::NSCALES - 1, 0, "" }, { "root", "ROOT", 0, 11, 4, "" } };
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", { { SCALE, 1 } } },
        /* a slow line over a valley: much breath, a wide room, a deep vibrato that takes its time */
        { "CONDOR AT DAWN", { { EDGE, .42f }, { AIR, .64f }, { WOOD, .30f }, { WARM, .48f }, { LIFE, .62f }, { GLISS, 0 }, { VIB, .68f }, { RATE, 4.4f }, { ROOM, .48f }, { SIZE, .74f } } },
        /* the deep pipes, close and round, nearly a hum */
        { "ALTIPLANO", { { EDGE, .30f }, { AIR, .56f }, { WOOD, .40f }, { WARM, .66f }, { LIFE, .40f }, { GLISS, 0 }, { VIB, .38f }, { RATE, 4.1f }, { ROOM, .40f }, { SIZE, .68f } } },
        /* he stands between two shops and gives everything: bright, near, runs over the pipes into every leap */
        { "PEDESTRIAN ZONE", { { EDGE, .68f }, { AIR, .46f }, { WOOD, .16f }, { WARM, .20f }, { LIFE, .68f }, { GLISS, .42f }, { VIB, .66f }, { RATE, 5.5f }, { ROOM, .24f }, { SIZE, .36f } } } };
    return p;
}
}
class PeterMaierProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    PeterMaierProcessor();
    ~PeterMaierProcessor() override = default;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PETER MAIER"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int)pmp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? pmp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    uint32_t sounding() const { return tones.load(); }               /* the tones that sound right now, one bit each, C = 0 */
    int fingered() const { return fingers.load(); }                    /* semitones above the lowest pipe, -1: nobody plays */
    float breath() const { return breathShown.load(); }                /* how hard he blows, 0 to 1 */
    float trembling() const { return vibShown.load(); }                /* the vibrato, -1 to 1 */
    void touch(int pipe) { finger = pipe; }                            /* a click on a pipe blows it as long as the mouse is down; -1: let go */
    int beat() const { return blocks.load(); }                         /* counts the blocks: a host that stops asking for sound leaves everything else as it was */
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    swtd::Breath blower;      /* what blows: velocity and everything on top, or one chosen controller */
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void press(int note, float vel, int ch); void lift(int note);
    void play(int note, float vel, int ch); void stop(int note);
    /* GLISS: a bound leap runs over the pipes in between */
    void go(int key, float vel, int ch, bool bound); void nextPipe(); void hush(); struct Way { int key; float vel; } way[40]; int nway = 0, iway = 0, wayCh = 1; double wayLeft = 0, wayStep = 0; int sounds = -1;
    void silence(); void hand(); void controls(); void render(float *, float *, int);
    void tellScale();
public:
    pm::alive::Players solo; swtd::Tuning tuning; std::atomic<int> finger { -1 }; int fingerNow = -1; scales::Tone tone[128] {}; std::atomic<uint32_t> tones { 0 };
private:
    struct Down { int note = 0; float vel = 0; int ch = 1; };
    Down held[32]; int nheld = 0; bool pedal = false, waits[128] {}, isDown[128] {}; int soloNote = -1;
    float cc2 = 1, cc11 = 1, wheel = 0, press1 = 0, vol = 1, exprNow = 1, ease = 1; int untilControls = 0; bool byHand = false;
    juce::RangedAudioParameter *params[pmp::NPARAM] {}; std::atomic<float> *raw[pmp::NPARAM] {};
    std::atomic<float> breathShown { 0 }, vibShown { 0 }; std::atomic<int> blocks { 0 }, fingers { -1 };
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PeterMaierProcessor)
};
