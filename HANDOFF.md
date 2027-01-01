# HANDOFF - PETER MAIER (baritone pan flute, all calculated)

## State (25.12.2026)
- Sound, look and test version 1 approved, 1.0 released 26.12.2026.
- Independent check done. Fixed: a pipe held with the mouse went on when the window closed; two help texts. Left as it is: spacing of the switches and wear on the knobs (approved look), presets without automation gestures (as in all plugins), the shared welcome card.

## Open
- Nothing. New wishes and bugs come through the bug chat.
- Not tried in a real DAW by the builder, nor with an MPE keyboard.

## Decisions
- INIT = listening example 1 (`DEF` in `src/PluginProcessor.h`), GLISS 0, SCALE on, HUAYNO on E.
- The wood follows a photo the owner likes: smoked brown, straight fibres, burnt clouds, charred mouths. Do not change it.
- Send one listening example at a time, with single and bound notes, and say what is before and after.
- Name given by the owner; the trademark register was not looked at.

## Code
- `dsp/panflute.h` the engine: closed pipes, odd overtones (N. H. Fletcher, 2005); slopes, breath and attack are judgement, not measured. The pipes stand in G major, other keys are a tilted pipe (`meri`). `dsp/scales.h` the scales and which siku fits.
- `src/PluginProcessor`: `go` / `nextPipe` = GLISS (a run over the pipes in between, the engine only gets notes), `hand` = the mouse on the pipes.
- `src/PluginEditor`: Control (silver stands still, the stone turns: colour, light and shine are put together per angle), Siku (pipes, sun disc), Mist (breath).
- Pictures: `tools/design/scene.py` with MODE, all five by pushing `art/...` (workflow art, about 23 minutes), then `tools/design/assets.py DIR res/gui` (also writes `src/Keys.h`). `draft.py` = a picture with values, without the plugin.

## Tests
- `cmake -B build -G Ninja -DPM_TOOLS=ON -DPM_FORMATS=VST3`, target `pm_test`: `xvfb-run -a .../pm_test DIR` (all), `DIR panel` (pictures only), `DIR wav FILE` (listening example without and with GLISS). `paint_bench` for the drawing time.
- `tools/build.sh`, `scales_test.py`, `look.py`: the engine alone.

## BREATH (January 2027)
- What blows: AUTO (as before, same sound), aftertouch, or one CC alone from silence to full, with Learn. Shared code: `common/SwtdBreath.h`, test `common/tools/breath_test.h`. Kept with the project (property `breath`), not a parameter, not part of a sound.
- The switch stands where a sixth knob of the lower row would be. A pipe under the mouse sounds without a controller (`byHand`). With a chosen CC the breath does not run out by itself (`ebb`).
- Approved on 1 January 2027, released together with the other seven wind instruments (one shared Discord post).
