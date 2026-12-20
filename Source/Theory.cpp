#include "Theory.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <tuple>

namespace theory
{
namespace
{
constexpr int letterPc[7] = { 0, 2, 4, 5, 7, 9, 11 };   // C D E F G A H

// Halbtonabstand vom Grundton -> Buchstabenabstand, wie in der Dur-Bezugsleiter (♭2, ♭3, ♯4, ♭6, ♭7).
constexpr int degreeLetter[12] = { 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6 };

int wrapAccidental (int semitones)
{
    const int d = pc (semitones);
    return d > 6 ? d - 12 : d;
}

int naturalLetter (int pitchClass)
{
    for (int l = 0; l < 7; ++l)
        if (letterPc[l] == pitchClass)
            return l;
    return -1;
}

PcMask maskOf (std::initializer_list<int> degrees)
{
    PcMask m = 0;
    for (const int d : degrees)
        m |= 1 << d;
    return m;
}

void setSimple (Spelling& s, int pitchClass, bool preferFlat)
{
    const auto p = (size_t) pitchClass;
    if (const int l = naturalLetter (pitchClass); l >= 0)
    {
        s.letter[p] = l;
        s.accidental[p] = 0;
    }
    else
    {
        s.letter[p] = naturalLetter (pc (pitchClass + (preferFlat ? 1 : -1)));
        s.accidental[p] = preferFlat ? -1 : 1;
    }
}
} // namespace

PcMask rotate (PcMask relative, int root)
{
    PcMask absolute = 0;
    for (int d = 0; d < 12; ++d)
        if (has (relative, d))
            absolute |= 1 << pc (root + d);
    return absolute;
}

int countTones (PcMask mask)
{
    int n = 0;
    for (int d = 0; d < 12; ++d)
        n += has (mask, d) ? 1 : 0;
    return n;
}

const std::vector<Scale>& factoryScales()
{
    static const std::vector<Scale> scales = []
    {
        const auto dia  = utf8 ("Ableton · Diatonisch");
        const auto sym  = utf8 ("Ableton · Symmetrisch");
        const auto pent = utf8 ("Ableton · Pentatonik & Blues");
        const auto var  = utf8 ("Ableton · Varianten");
        const auto asia = utf8 ("Ableton · Japanisch & Indonesisch");

        std::vector<Scale> s {
            { "Major",             dia,  maskOf ({ 0, 2, 4, 5, 7, 9, 11 }) },
            { "Minor",             dia,  maskOf ({ 0, 2, 3, 5, 7, 8, 10 }) },
            { "Dorian",            dia,  maskOf ({ 0, 2, 3, 5, 7, 9, 10 }) },
            { "Mixolydian",        dia,  maskOf ({ 0, 2, 4, 5, 7, 9, 10 }) },
            { "Lydian",            dia,  maskOf ({ 0, 2, 4, 6, 7, 9, 11 }) },
            { "Phrygian",          dia,  maskOf ({ 0, 1, 3, 5, 7, 8, 10 }) },
            { "Locrian",           dia,  maskOf ({ 0, 1, 3, 5, 6, 8, 10 }) },
            { "Whole Tone",        sym,  maskOf ({ 0, 2, 4, 6, 8, 10 }) },
            { "Half-whole Dim.",   sym,  maskOf ({ 0, 1, 3, 4, 6, 7, 9, 10 }) },
            { "Whole-half Dim.",   sym,  maskOf ({ 0, 2, 3, 5, 6, 8, 9, 11 }) },
            { "Minor Blues",       pent, maskOf ({ 0, 3, 5, 6, 7, 10 }) },
            { "Minor Pentatonic",  pent, maskOf ({ 0, 3, 5, 7, 10 }) },
            { "Major Pentatonic",  pent, maskOf ({ 0, 2, 4, 7, 9 }) },
            { "Harmonic Minor",    var,  maskOf ({ 0, 2, 3, 5, 7, 8, 11 }) },
            { "Harmonic Major",    var,  maskOf ({ 0, 2, 4, 5, 7, 8, 11 }) },
            { "Dorian #4",         var,  maskOf ({ 0, 2, 3, 6, 7, 9, 10 }) },
            { "Phrygian Dominant", var,  maskOf ({ 0, 1, 4, 5, 7, 8, 10 }) },
            { "Melodic Minor",     var,  maskOf ({ 0, 2, 3, 5, 7, 9, 11 }) },
            { "Lydian Augmented",  var,  maskOf ({ 0, 2, 4, 6, 8, 9, 11 }) },
            { "Lydian Dominant",   var,  maskOf ({ 0, 2, 4, 6, 7, 9, 10 }) },
            { "Super Locrian",     var,  maskOf ({ 0, 1, 3, 4, 6, 8, 10 }) },
            { "8-Tone Spanish",    var,  maskOf ({ 0, 1, 3, 4, 5, 6, 8, 10 }) },
            { "Bhairav",           var,  maskOf ({ 0, 1, 4, 5, 7, 8, 11 }) },
            { "Hungarian Minor",   var,  maskOf ({ 0, 2, 3, 6, 7, 8, 11 }) },
            { "Hirajoshi",         asia, maskOf ({ 0, 2, 3, 7, 8 }) },
            { "In-Sen",            asia, maskOf ({ 0, 1, 5, 7, 10 }) },
            { "Iwato",             asia, maskOf ({ 0, 1, 5, 6, 10 }) },
            { "Kumoi",             asia, maskOf ({ 0, 2, 3, 7, 9 }) },
            { "Pelog Selisir",     asia, maskOf ({ 0, 1, 3, 7, 8 }) },
            { "Pelog Tembung",     asia, maskOf ({ 0, 1, 5, 7, 8 }) },
            { "Messiaen 3",        sym,  maskOf ({ 0, 2, 3, 4, 6, 7, 8, 10, 11 }) },
            { "Messiaen 4",        sym,  maskOf ({ 0, 1, 2, 5, 6, 7, 8, 11 }) },
            { "Messiaen 5",        sym,  maskOf ({ 0, 1, 5, 6, 7, 11 }) },
            { "Messiaen 6",        sym,  maskOf ({ 0, 2, 4, 5, 6, 8, 10, 11 }) },
            { "Messiaen 7",        sym,  maskOf ({ 0, 1, 2, 3, 5, 6, 7, 8, 9, 11 }) },
        };

        for (size_t i = 0; i < s.size(); ++i)
            s[i].factoryIndex = (int) i;
        return s;
    }();
    return scales;
}

Spelling spell (int root, PcMask relative)
{
    root = pc (root);
    relative |= 1;
    const bool heptatonic = countTones (relative) == 7;

    // Grundton auf weißer Taste: Stammton. Auf schwarzer Taste: b- und Kreuz-Schreibweise probieren,
    // b zuerst, damit sie bei Gleichstand gewinnt (Ges-Dur statt Fis-Dur, es-Moll statt dis-Moll).
    std::vector<int> tonicLetters;
    if (const int l = naturalLetter (root); l >= 0)
        tonicLetters = { l };
    else
        tonicLetters = { naturalLetter (pc (root + 1)), naturalLetter (pc (root - 1)) };

    // Zuerst entscheidet die Vorzeichnung der Bezugstonart (Dur oder natürliches Moll auf diesem Grundton),
    // erst danach die Vorzeichen der Skala selbst: gis-Moll harmonisch (5 #) statt as-Moll harmonisch (7 b).
    const bool minorish = has (relative, 3) && ! has (relative, 4);
    const PcMask reference = minorish ? factoryScales()[1].mask : factoryScales()[0].mask;
    const auto keySignature = [&] (int tonic)
    {
        int n = 0, step = 0;
        for (int d = 0; d < 12; ++d)
            if (has (reference, d))
                n += std::abs (wrapAccidental (pc (root + d) - letterPc[(tonic + step++) % 7]));
        return n;
    };

    Spelling best;
    int bestScore = INT_MAX;

    for (const int tonic : tonicLetters)
    {
        Spelling s;
        int score = keySignature (tonic) * 100, step = 0;

        for (int d = 0; d < 12; ++d)
        {
            const int p = pc (root + d);
            const bool inScale = has (relative, d);
            // Siebentönige Skalen: jeder Buchstabe genau einmal. Sonst: Buchstabe nach Abstand vom Grundton.
            const int letter = (inScale && heptatonic) ? (tonic + step++) % 7
                                                       : (tonic + degreeLetter[d]) % 7;
            const int accidental = wrapAccidental (p - letterPc[letter]);
            s.letter[(size_t) p] = letter;
            s.accidental[(size_t) p] = accidental;

            if (inScale)
                score += std::abs (accidental) > 2 ? 10000 : std::abs (accidental);
        }

        if (score < bestScore)
        {
            best = s;
            bestScore = score;
        }
    }

    int flats = 0, sharps = 0;
    for (int d = 0; d < 12; ++d)
        if (has (relative, d))
        {
            const int a = best.accidental[(size_t) pc (root + d)];
            flats += a < 0 ? 1 : 0;
            sharps += a > 0 ? 1 : 0;
        }

    // Leiterfremde Töne schlicht schreiben: weiße Tasten als Stammton (E statt Fes in es-Moll),
    // schwarze mit einem # oder b; Doppelvorzeichen gibt es nur für Skalentöne.
    for (int d = 0; d < 12; ++d)
    {
        const int p = pc (root + d);
        const bool inScale = has (relative, d);
        if ((! inScale && (naturalLetter (p) >= 0 || std::abs (best.accidental[(size_t) p]) > 1))
            || std::abs (best.accidental[(size_t) p]) > 2)
            setSimple (best, p, flats > sharps);
    }
    return best;
}

juce::String noteName (int pitchClass, const Spelling& s, bool german)
{
    const auto p = (size_t) pc (pitchClass);
    const int letter = s.letter[p];
    const int accidental = s.accidental[p];

    if (! german)
        return juce::String::charToString ((juce::juce_wchar) "CDEFGAB"[letter])
             + juce::String::repeatedString (accidental > 0 ? "#" : "b", std::abs (accidental));

    if (letter == 6 && accidental < 0)
        return accidental == -1 ? "B" : "Heses";

    const auto name = juce::String::charToString ((juce::juce_wchar) "CDEFGAH"[letter]);
    if (accidental > 0)
        return name + juce::String::repeatedString ("is", accidental);
    if (accidental < 0)   // E und A: Es/As statt Ees/Aes
        return name + ((letter == 2 || letter == 5) ? "s" : "es") + juce::String::repeatedString ("es", -accidental - 1);
    return name;
}

std::vector<Triad> findTriads (PcMask active)
{
    std::vector<Triad> result;
    for (int r = 0; r < 12; ++r)
        for (const bool minor : { false, true })
            if ((active & triadMask ({ r, minor })) == triadMask ({ r, minor }))
                result.push_back ({ r, minor });
    return result;
}

std::vector<Triad> findShapes (PcMask active)
{
    auto result = findTriads (active);
    if (result.empty())
        for (int r = 0; r < 12; ++r)
            for (const auto& edge : { Triad { r, false, Triad::fifth }, Triad { r, false, Triad::third }, Triad { r, true, Triad::third } })
                if ((active & triadMask (edge)) == triadMask (edge))
                    result.push_back (edge);
    if (result.empty())
        for (int r = 0; r < 12; ++r)
            if (has (active, r))
                result.push_back ({ r, false, Triad::tone });
    return result;
}

PcMask triadMask (Triad t)
{
    PcMask mask = 1 << pc (t.root);
    if (t.part == Triad::whole || t.part == Triad::third)
        mask |= 1 << pc (t.root + (t.minor ? 3 : 4));
    if (t.part == Triad::whole || t.part == Triad::fifth)
        mask |= 1 << pc (t.root + 7);
    return mask;
}

juce::String chordName (Triad t, const Spelling& s, bool german)
{
    const auto root = noteName (t.root, s, german);
    if (german)
        return t.minor ? root.toLowerCase() + "-Moll" : root + "-Dur";
    return t.minor ? root + "m" : root;
}

juce::String chordSymbol (Triad t, const Spelling& s, bool german)
{
    const auto root = noteName (t.root, s, german);
    if (t.part == Triad::tone)
        return utf8 ("\xe2\x99\xaa") + root;   // ♪ unterscheidet den Einzelton C vom Dreiklang C
    if (t.part != Triad::whole)
        return root + utf8 ("\xe2\x80\x93") + noteName (t.root + (t.part == Triad::fifth ? 7 : t.minor ? 3 : 4), s, german);
    if (german)
        return t.minor ? root.toLowerCase() : root;
    return t.minor ? root + "m" : root;
}

juce::String describeNotes (const std::vector<int>& notes, const Spelling& s, bool german)
{
    PcMask mask = 0;
    for (const int n : notes)
        mask |= 1 << pc (n);
    if (notes.size() == 3)
        if (const auto triads = findTriads (mask); triads.size() == 1 && triadMask (triads[0]) == mask)
            return chordSymbol (triads[0], s, german);
    if (notes.size() == 1)
        return noteNameWithOctave (notes[0], s, german);
    juce::StringArray names;
    for (const int n : notes)
        names.add (noteName (n, s, german));
    return names.joinIntoString (utf8 ("\xe2\x80\x93"));
}

juce::String romanNumeral (Triad t, int keyRoot)
{
    static const char* const names[12] = { "I", "\xe2\x99\xadII", "II", "\xe2\x99\xadIII", "III", "IV",
                                           "\xe2\x99\xafIV", "V", "\xe2\x99\xadVI", "VI", "\xe2\x99\xadVII", "VII" };
    const auto name = utf8 (names[pc (t.root - keyRoot)]);
    return t.minor ? name.toLowerCase() : name;
}

namespace
{
const double latticeRowHeight = std::sqrt (3.0) * 0.5;

std::vector<std::pair<int, int>> cornersOf (const PathChord& c)
{
    const auto part = c.triad.part;
    std::vector<std::pair<int, int>> corners { { c.a, c.b } };
    if (part == Triad::whole || part == Triad::fifth)
        corners.push_back ({ c.a + 1, c.b });
    if (part == Triad::whole || part == Triad::third)
        corners.push_back (c.triad.minor ? std::pair (c.a + 1, c.b - 1) : std::pair (c.a, c.b + 1));
    return corners;
}

double distance (LatticePoint p, LatticePoint q)
{
    return std::hypot (p.x - q.x, p.y - q.y);
}
} // namespace

int fifthIndex (int pitchClass)
{
    const int a = pc (7 * pitchClass);   // 7 · 7 = 49 ≡ 1: die Quinte ist ihr eigenes Inverses modulo 12
    return a > 6 ? a - 12 : a;
}

LatticePoint latticeCentre (const PathChord& c)
{
    const auto corners = cornersOf (c);
    LatticePoint centre;
    for (const auto& [a, b] : corners)
    {
        centre.x += ((double) a + (double) b * 0.5) / (double) corners.size();
        centre.y += (double) b * latticeRowHeight / (double) corners.size();
    }
    return centre;
}

bool inWindow (const PathChord& c, int keyRoot)
{
    const int rootA = fifthIndex (keyRoot);
    for (const auto& [a, b] : cornersOf (c))
        if (std::abs (b) > 2 || std::abs ((double) (a - rootA) + (double) b * 0.5) > 5.0)
            return false;
    return true;
}

PathChord nearestChord (Triad t, int keyRoot, LatticePoint near)
{
    const int rootA = fifthIndex (keyRoot);
    std::optional<PathChord> best;
    double bestDistance = 0.0;
    for (const bool window : { true, false })   // ohne Fenster nur als Rückfall; das Fenster enthält jeden Dreiklang
    {
        for (int b = -6; b <= 6; ++b)
            for (int a = rootA - 14; a <= rootA + 14; ++a)
            {
                const PathChord c { t, a, b };
                if (pc (7 * a + 4 * b) != pc (t.root) || (window && ! inWindow (c, keyRoot)))
                    continue;
                if (const double d = distance (latticeCentre (c), near); ! best || d < bestDistance)
                {
                    best = c;
                    bestDistance = d;
                }
            }
        if (best)
            return *best;
    }
    return { t, rootA, 0 };
}

std::vector<PathChord> centrePath (std::vector<PathChord> chords, int keyRoot)
{
    if (chords.empty())
        return chords;

    // Perioden des Gitters: (0, 3) = drei große Terzen, (4, -1) = vier Quinten minus eine große Terz; beides 0 Halbtöne.
    const LatticePoint rootPoint { (double) fifthIndex (keyRoot), 0.0 };
    std::tuple<int, double, int> bestScore { -1, 0.0, 0 };
    std::pair<int, int> bestShift;
    for (int m = -4; m <= 4; ++m)
        for (int n = -4; n <= 4; ++n)
        {
            const int da = 4 * n, db = 3 * m - n;
            int visible = 0;
            LatticePoint mean;
            for (auto c : chords)
            {
                c.a += da;
                c.b += db;
                visible += inWindow (c, keyRoot) ? 1 : 0;
                mean.x += latticeCentre (c).x / (double) chords.size();
                mean.y += latticeCentre (c).y / (double) chords.size();
            }
            // möglichst viele Akkorde im Fenster, dann möglichst nah an der Mitte, dann möglichst kleine Verschiebung
            const std::tuple<int, double, int> score { visible, -distance (mean, rootPoint), -(std::abs (da) + std::abs (db)) };
            if (std::get<0> (bestScore) < 0 || score > bestScore)
            {
                bestScore = score;
                bestShift = { da, db };
            }
        }

    for (auto& c : chords)
    {
        c.a += bestShift.first;
        c.b += bestShift.second;
    }
    return chords;
}

const std::vector<Triad>& PathInput::update (PcMask active, unsigned noteOns, bool atOnce)
{
    const bool steady = active == observed || atOnce;   // zwei Abfragen lang unverändert: der Akkord steht
    observed = active;
    if (steady)
    {
        // Nur losgelassen und nichts neu angeschlagen: Der Rest eines Akkords ist kein neuer Eintrag.
        if (active == 0 || (active & ~settled) != 0 || noteOns != settledNoteOns)
            shapes = findShapes (active);
        settled = active;
        settledNoteOns = noteOns;
    }
    return shapes;
}

bool ChordPath::update (const std::vector<Triad>& sounding, const std::vector<PathChord>& hints, int keyRoot)
{
    bool changed = false;
    keyRoot = pc (keyRoot);
    if (keyRoot != root)   // Tonartwechsel: dieselben Akkorde, neu um den neuen Grundton gelegt
    {
        root = keyRoot;
        if (! chords.empty())
        {
            chords = centrePath (chords, root);
            changed = true;
        }
    }

    if (sounding == lastSounding)
        return changed;

    for (const auto& t : sounding)   // nur neu hinzugekommene Akkorde kommen in den Pfad
    {
        if (std::find (lastSounding.begin(), lastSounding.end(), t) != lastSounding.end()
            || (! chords.empty() && chords.back().triad == t))
            continue;

        const auto hint = std::find_if (hints.begin(), hints.end(), [&t] (const PathChord& h) { return h.triad == t; });
        if (hint != hints.end())
            chords.push_back (*hint);
        else
            chords.push_back (nearestChord (t, root, chords.empty() ? LatticePoint { (double) fifthIndex (root), 0.0 }
                                                                    : latticeCentre (chords.back())));
        changed = true;
    }

    lastSounding = sounding;
    while (chords.size() > maxLength)
        chords.erase (chords.begin());
    return changed;
}

std::optional<Key> detectKey (const std::array<float, 12>& histogram)
{
    // Krumhansl-Kessler-Profile: wie stark jede Stufe in Dur bzw. Moll empfunden wird.
    static constexpr double majorProfile[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
    static constexpr double minorProfile[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };

    double total = 0;
    for (const float v : histogram)
        total += v;
    if (total <= 0)
        return std::nullopt;

    const auto correlation = [&histogram] (const double* profile, int root)
    {
        double meanX = 0, meanY = 0;
        for (int i = 0; i < 12; ++i)
        {
            meanX += histogram[(size_t) i];
            meanY += profile[pc (i - root)];
        }
        meanX /= 12;
        meanY /= 12;

        double num = 0, dx = 0, dy = 0;
        for (int i = 0; i < 12; ++i)
        {
            const double x = histogram[(size_t) i] - meanX, y = profile[pc (i - root)] - meanY;
            num += x * y;
            dx += x * x;
            dy += y * y;
        }
        return num / std::sqrt (dx * dy + 1e-12);
    };

    Key best;
    double bestR = -2;
    for (int root = 0; root < 12; ++root)
        for (const bool minor : { false, true })
            if (const double r = correlation (minor ? minorProfile : majorProfile, root); r > bestR)
            {
                bestR = r;
                best = { root, minor };
            }
    return best;
}

std::optional<PcMask> parseFormula (const juce::String& text)
{
    juce::StringArray tokens;
    tokens.addTokens (text, " ,;-", "");
    tokens.removeEmptyStrings();
    if (tokens.isEmpty())
        return std::nullopt;

    std::vector<int> values;
    for (const auto& t : tokens)
    {
        if (! t.containsOnly ("0123456789") || t.length() > 2)
            return std::nullopt;
        values.push_back (t.getIntValue());
    }

    PcMask mask = 1;
    if (values.front() == 0)   // Stufen: 0 2 3 5 …
    {
        for (const int d : values)
        {
            if (d > 11)
                return std::nullopt;
            mask |= 1 << d;
        }
        return mask;
    }

    int position = 0;          // Schritte: 2-1-2 … (der Schritt zurück zum Grundton darf fehlen)
    for (size_t i = 0; i < values.size(); ++i)
    {
        position += values[i];
        if (values[i] < 1 || position > 12 || (position == 12 && i + 1 != values.size()))
            return std::nullopt;
        if (position < 12)
            mask |= 1 << position;
    }
    return mask;
}

juce::String formatSteps (PcMask mask)
{
    juce::StringArray steps;
    int previous = 0;
    for (int d = 1; d <= 12; ++d)
        if (d == 12 || has (mask, d))
        {
            steps.add (juce::String (d - previous));
            previous = d;
        }
    return steps.joinIntoString ("-");
}

juce::String noteNameWithOctave (int note, const Spelling& s, bool german)
{
    const int natural = note - s.accidental[(size_t) pc (note)];   // Tonhöhe des Stammtons
    const int octave = (natural >= 0 ? natural / 12 : (natural - 11) / 12) - 2;
    return noteName (note, s, german) + juce::String (octave);
}

std::optional<int> parseNote (const juce::String& text, bool german)
{
    auto t = text.trim().toLowerCase();
    if (t.isEmpty())
        return {};

    const auto first = t[0];
    int pitch = 0;
    if (first == 'h')
        pitch = 11;
    else if (first == 'b')
        pitch = german ? 10 : 11;   // deutsches B = englisches Bb
    else if (const int l = juce::String ("cdefga").indexOfChar (first); l >= 0)
        pitch = letterPc[l];
    else
        return {};

    t = t.substring (1);
    int accidental = 0;
    for (;;)
    {
        if (t.startsWith ("#"))                                 { ++accidental; t = t.substring (1); }
        else if (t.startsWith ("is"))                           { ++accidental; t = t.substring (2); }
        else if (t.startsWith ("es"))                           { --accidental; t = t.substring (2); }
        else if (t.startsWith ("s") && (first == 'a' || first == 'e')) { --accidental; t = t.substring (1); }   // As, Es
        else if (t.startsWith ("b"))                            { --accidental; t = t.substring (1); }
        else break;
    }

    const bool negative = t.startsWith ("-");
    const auto digits = negative ? t.substring (1) : t;
    if (std::abs (accidental) > 2 || digits.isEmpty() || digits.length() > 2 || ! digits.containsOnly ("0123456789"))
        return {};

    const int note = 12 * ((negative ? -1 : 1) * digits.getIntValue() + 2) + pitch + accidental;
    if (note < 0 || note > 127)
        return {};
    return note;
}

const std::vector<Tuning>& guitarTunings()
{
    static const std::vector<Tuning> tunings {
        { "standard", { 40, 45, 50, 55, 59, 64 } },
        { "dropD", { 38, 45, 50, 55, 59, 64 } },
        { "halfStepDown", { 39, 44, 49, 54, 58, 63 } },
        { "dadgad", { 38, 45, 50, 55, 57, 62 } },
        { "openG", { 38, 43, 50, 55, 59, 62 } },
        { "openD", { 38, 45, 50, 54, 57, 62 } },
        { "sevenString", { 35, 40, 45, 50, 55, 59, 64 } },
        { "bass4", { 28, 33, 38, 43 } },
        { "bass5", { 23, 28, 33, 38, 43 } },
    };
    return tunings;
}

std::optional<std::vector<int>> parseTuning (const juce::String& text, bool german)
{
    juce::StringArray tokens;
    tokens.addTokens (text, " ,;", "");
    tokens.removeEmptyStrings();
    if (tokens.isEmpty() || tokens.size() > 10)
        return {};

    std::vector<int> notes;
    for (const auto& token : tokens)
    {
        const auto note = parseNote (token, german);
        if (! note)
            return {};
        notes.push_back (*note);
    }
    return notes;
}

juce::String stringName (int note, bool german)
{
    static const Spelling plain = spell (0, factoryScales()[0].mask);   // C-Dur: Stammtöne sowie Des Es Fis As B
    return noteNameWithOctave (note, plain, german);
}

juce::String formatTuning (const std::vector<int>& notes, bool german)
{
    juce::StringArray names;
    for (const int n : notes)
        names.add (stringName (n, german));
    return names.joinIntoString (" ");
}

juce::String formatDegrees (PcMask mask)
{
    juce::StringArray degrees;
    for (int d = 0; d < 12; ++d)
        if (d == 0 || has (mask, d))
            degrees.add (juce::String (d));
    return degrees.joinIntoString (" ");
}
} // namespace theory
