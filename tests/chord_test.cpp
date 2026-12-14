/* CHORD MODE without the engine: keys to chords, the melody following, the voicing */
#include "../src/ChordMode.h"
#include <cstdio>
#include <set>
using namespace chordmode;
static int fails = 0;
#define CHECK(c, msg) do { if (! (c)) { std::printf ("FAIL: %s\n", msg); ++fails; } } while (0)

int main()
{
    /* split C4 (60): C3 .. B3 are chords 1..7, B2 the 8th, black keys nothing */
    CHECK (slotOf (48, 60) == 0, "C3 -> 1");
    CHECK (slotOf (50, 60) == 1, "D3 -> 2");
    CHECK (slotOf (59, 60) == 6, "B3 -> 7");
    CHECK (slotOf (47, 60) == 7, "B2 -> 8");
    CHECK (slotOf (49, 60) == -1, "C#3 -> none");
    /* Am, A minor key: every melody key lands on A C E (chord tones) or in A minor (scale) */
    Chord am { 9, 1 };
    for (int n = 60; n < 84; ++n)
    {
        const int t = follow (n, am, 9, true, chordTones) % 12;
        CHECK (t == 9 || t == 0 || t == 4, "chord tones of Am");
        const int sc = follow (n, am, 9, true, scale) % 12;
        CHECK (sc != 1 && sc != 3 && sc != 6 && sc != 8 && sc != 10, "A minor scale");
        CHECK (std::abs (follow (n, am, 9, true, scale) - n) <= 1, "scale moves a key at most one step");
    }
    /* E major in A minor: out of the key, its own mode - G# allowed, G not */
    Chord e { 4, 0 };
    CHECK (follow (68, e, 9, true, scale) == 68, "G# fits E major");
    CHECK (follow (67, e, 9, true, scale) != 67, "G moves over E major");
    /* voicing: three notes plus the bass, all different, root lowest */
    auto v = voice ({ 0, 0 }, 60, false, true);
    CHECK (v.size() == 4, "C major + bass = 4 notes");
    CHECK (*std::min_element (v.begin(), v.end()) % 12 == 0, "bass is the root");
    CHECK (std::set<int> (v.begin(), v.end()).size() == v.size(), "no doubled notes");
    /* a take: key C3 (chord 1 of EMOTIONAL = C), then E4 melody -> C chord (+bass) and a C-chord tone */
    auto take = renderTake ({ { 0, 4, 48, 100 }, { 1, 1, 65, 90 } }, builtInSets()[0], 60, chordTones, 60, false, true, 0);
    CHECK (take.size() == 5, "chord (3 + bass) + one melody note");
    const int mel = take.back().note % 12;
    CHECK (mel == 0 || mel == 4 || mel == 7, "the melody note is a tone of C");
    /* every built-in set: eight chords, names that parse back */
    for (auto& s : builtInSets()) CHECK (s.chords.size() == 8 && ! s.name.empty(), "set complete");
    std::printf (fails == 0 ? "chord mode: all good\n" : "chord mode: %d failed\n", fails);
    return fails == 0 ? 0 : 1;
}
