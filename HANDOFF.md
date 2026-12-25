# HANDOFF - PETER MAIER (baritone pan flute, all calculated)

## State (25.12.2026)
- Sound, look and test version 1 approved, released as 1.0 (26.12.2026: "can go out"). It only waits for its repo.
- Independent check done. Fixed: a pipe held with the mouse went on when the window closed; two help texts. Left as it is: spacing of the switches and wear on the knobs (approved look), presets without automation gestures (as in all plugins), the shared welcome card.
- This lies on the branch `peter-maier` of the HATSCHI repo, with a history of its own, until the repo PETER-MAIER exists. No PR here (automerge would put it into HATSCHI).

## Next steps
1. The empty public repo PETER-MAIER (the owner makes it).
2. `main` = one commit with `.github`, VERSION 0.0.0, CHANGES.md without the notes, `.gitignore`, LICENSE; take `peter-maier` out of `.github/workflows/build.yml` (push, WANT_MAC, concurrency). Everything else as the first PR ([major] is in CHANGES.md): it merges and releases 1.0 by itself.
3. When the release has all files: open the PR from the homepage branch `peter-maier-card` (card, manual, picture are ready there; bring it up to `main` first). Discord and P0RT4L follow from the card.
4. Delete `peter-maier` and `art/peter-maier` in HATSCHI.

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
