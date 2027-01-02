/* the offline manual of PETER MAIER */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "A baritone pan flute with 22 pipes of cane, from G3 to G6. Everything is calculated while you play. Peter Maier is the man who blows it. Nobody knows more about him.", "" },
    { 'H', "A mountain tune in 10 seconds", "" },
    { 'R', "STEP 1 SCALE is on", "The white keys play the scale, tone by tone, and middle C is the root. The black keys are silent, and so are keys far outside the pipes. Switch SCALE off for all twelve tones." },
    { 'R', "STEP 2 Pick the scale", "Click the middle of the sun disc for the scale, a tone around it for the root. BLACK KEYS puts the scale on the black keys instead." },
    { 'R', "STEP 3 Bind the notes", "Hold a key and press the next one: the breath goes on and the old pipe rings out for a moment. Nothing glides, every tone has its own pipe." },
    { 'R', "STEP 4 Turn up GLISS", "A bound leap now runs over all the pipes in between. A little is quick, a lot takes its time." },
    { 'R', "STEP 5 Use the mouse", "Click a pipe and he blows it. Keep the button down and draw across them. The mouse gets every pipe, also those that are not in the scale." },
    { 'R', "STEP 6 Breathe", "BREATH beside VOLUME: click it and choose what blows, aftertouch, mod wheel, breath controller (CC 2), CC 11, or Learn any other. Then it alone decides, from silence to full. AUTO: velocity, with pressure, CC 2 and CC 11 on top. The mod wheel makes him wilder, unless it is the breath." },
    { 'H', "The scales", "" },
    { 'P', "HUAYNO and SIKURI are the five tones of the Andes, from the minor and the major side. BAGUALA has three tones and that is all. TANGO comes from the Rio de la Plata, BAIAO, FREVO and NORDESTE from the north-east of Brazil.", "" },
    { 'H', "Tilted pipes", "" },
    { 'P', "The pipes stand in G major. For another scale he takes another flute, so that as many tones as possible are straight pipes. What is left is played on a tilted pipe: darker and a little unsteady.", "" },
    { 'H', "MPE keyboards", "" },
    { 'P', "Switch MPE on and set the keyboard's bend range to 48. Your bends stay free, only the note you land on belongs to the scale.", "" },
    { 'H', "Another tuning", "" },
    { 'R', "TUNING (A4)", "440 Hz is the standard. Click ? and then Tuning for 432 Hz or any other concert pitch from 400 to 480 Hz. It's saved with your project. While M1CR0 or another MTS-ESP master runs, the master sets the tuning." },
    { 'P', "PETER MAIER follows M1CR0 and every other MTS-ESP master.", "" },
    { 0, nullptr, nullptr },   /* the end: without it the manual reads on behind the list */
};
