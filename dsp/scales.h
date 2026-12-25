/* SPDX-License-Identifier: MPL-2.0
 * SCALE: only tones of a South American scale come out of the keyboard. Three, five or seven tones; semitones from the root.
 * The pipes stand in one major key. For another root or scale a player takes a siku in another key: `pipe` finds the one on which
 * the most tones of the scale are straight pipes (the others are tilted, see `meri` in panflute.h). */
#pragma once
namespace scales
{
enum { OFF, WHITE, BLACK };   /* off / the white keys are the scale, tone by tone / the black keys are */
struct Scale { const char *name; int n; int st[7]; };
static const Scale SCALES[] = {
    {"HUAYNO",   5, {0, 3, 5, 7, 10}},          /* the minor pentatonic of the Andes */
    {"SIKURI",   5, {0, 2, 4, 7, 9}},           /* the same tones from the major side */
    {"BAGUALA",  3, {0, 4, 7}},                 /* north-west Argentina: three tones, nothing else */
    {"TANGO",    7, {0, 2, 3, 5, 7, 8, 11}},    /* harmonic minor, Rio de la Plata */
    {"BAIAO",    7, {0, 2, 4, 6, 7, 9, 10}},    /* the Brazilian north-east: raised fourth, low seventh */
    {"FREVO",    7, {0, 2, 4, 5, 7, 9, 10}},    /* its everyday form, mixolydian */
    {"NORDESTE", 7, {0, 2, 3, 5, 7, 9, 10}},    /* and the minor one, dorian */
};
constexpr int NSCALES = (int)(sizeof(SCALES) / sizeof(SCALES[0]));
struct Tone { bool on; int key; int degree; };
inline int floorDiv(int a, int b) { return (a >= 0 ? a : a - b + 1) / b; }
inline int mod12(int a) { return ((a % 12) + 12) % 12; }
/* which siku: semitones from the one in G, -5..+6 */
inline int pipe(int scale, int root) {
    static const bool MAJOR[12] = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1}; const Scale &s = SCALES[scale]; int best = 99, at = 0;
    for (int d : {0, -1, 1, -2, 2, -3, 3, -4, 4, -5, 5, 6}) { int off = 0; for (int i = 0; i < s.n; ++i) off += !MAJOR[mod12(root + s.st[i] - 7 - d)]; if (off < best) { best = off; at = d; } }
    return at; }
/* middle C (white) or the black key beside it is the root, the first one from G3 upwards */
inline Tone map(int key, int mode, int scale, int root) {
    if (mode == OFF) return {true, key, -1};
    static const int W[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6}, B[12] = {-1, 0, -1, 1, -1, -1, 2, -1, 3, -1, 4, -1};
    const Scale &s = SCALES[scale]; const int oct = floorDiv(key, 12), n = (mode == WHITE ? W : B)[key - 12 * oct]; if (n < 0) return {false, key, -1};
    const int step = (mode == WHITE ? 7 : 5) * (oct - 5) + n, o = floorDiv(step, s.n);
    const int to = 55 + mod12(root - 7) + 12 * o + s.st[step - s.n * o]; return {to >= 36 && to <= 103, to, step - s.n * o}; }      /* three tones run off the pipes quickly: beyond them silence */
}
