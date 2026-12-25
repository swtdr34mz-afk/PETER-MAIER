/* SPDX-License-Identifier: GPL-3.0-or-later
 * How long one picture takes while the petals fly, drawn the way the system draws a window (Windows: Direct2D). */
#include "../src/PluginEditor.h"
#include <iostream>
int main()
{
    juce::ScopedJuceInitialiser_GUI gui; PeterMaierProcessor p; p.setPlayConfigDetails(0, 2, 48000, 800); p.prepareToPlay(48000, 800); auto now = [] { return juce::Time::getMillisecondCounterHiRes(); };
    double t = now(); std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); std::cout << "opening: " << now() - t << " ms" << std::endl; auto &ed = dynamic_cast<PeterMaierEditor &>(*e); ed.panel.unseen = true;
    for (int w : { 1050, 1500, 2250, 3000 }) {
        t = now(); e->setSize(w, w * 960 / 1500); ed.sharp(); const double fit = now() - t; juce::AudioBuffer<float> b(2, 800); juce::MidiBuffer m; m.addEvent(juce::MidiMessage::noteOn(1, 62, .95f), 0); m.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 1);
        juce::Image target(juce::Image::ARGB, w, e->getHeight(), true); double sum = 0, worst = 0; int n = 0;
        for (int i = 0; i < 160; i++) {
            for (int k = 0; k < 3; k++) { p.processBlock(b, m); m.clear(); }
            const double t0 = now(); ed.panel.tick(1.0f / 25); { juce::Graphics g(target); e->paintEntireComponent(g, true); } (void)target.getPixelAt(w / 2, 200);      /* (waits until it is really drawn) */
            const double q = now() - t0; if (i >= 60) { sum += q; worst = juce::jmax(worst, q); n++; } }
        std::cout << "window " << w << ": " << sum / n << " ms a picture, worst " << worst << "; new size " << fit << " ms" << std::endl;
        m.addEvent(juce::MidiMessage::noteOff(1, 62), 0); for (int i = 0; i < 200; i++) { p.processBlock(b, m); m.clear(); }
    }
    return 0;
}
