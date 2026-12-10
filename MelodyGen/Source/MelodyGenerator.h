#pragma once
#include <JuceHeader.h>
#include <vector>
#include <random>
#include <algorithm>

namespace mg
{
struct GenNote
{
    double start;   // en negras (beats) desde el inicio del loop
    double length;  // en negras
    int note;       // nota MIDI
    float vel;      // 0..1
};

struct GenSettings
{
    int emotion = 0, genre = 0, root = 0, scaleChoice = 0;
    int bars = 8, octave = 0, density = 85, seed = 1;

    bool same (const GenSettings& o) const
    {
        return emotion == o.emotion && genre == o.genre && root == o.root
            && scaleChoice == o.scaleChoice && bars == o.bars && octave == o.octave
            && density == o.density && seed == o.seed;
    }
};

struct Emotion
{
    juce::String name;
    int scale;
    std::vector<int> moves;
    double leap;
    double density;
    std::vector<int> best;   // indices de generos recomendados
    juce::String tip;
};

struct Genre
{
    juce::String name;
    std::vector<std::vector<int>> pats;  // rejillas de 16 pasos
    double gate;
    double swing;
    double vel;
    juce::String bpm;
};

// Indices de genero: 0 Trap, 1 Reggaeton, 2 Pop, 3 Lo-fi, 4 House, 5 EDM, 6 R&B, 7 Rock
inline const std::vector<Genre>& genres()
{
    static const std::vector<Genre> v = {
        { "Trap",      { {0,3,6,10,12}, {0,6,8,11,14}, {0,4,7,12,15} },            0.85, 0.00, 0.80, "130-170 (o 65-85 en half-time)" },
        { "Reggaeton", { {0,3,6,8,11,14}, {0,3,6,10,12,14}, {0,3,8,11} },          0.75, 0.00, 0.80, "88-100" },
        { "Pop",       { {0,4,8,10,12}, {0,2,4,8,12,14}, {0,3,6,8,12} },           0.85, 0.00, 0.75, "100-128" },
        { "Lo-fi",     { {0,6,10}, {0,3,8,12}, {0,5,8,14} },                       0.95, 0.30, 0.60, "70-90" },
        { "House",     { {2,6,10,14}, {0,3,6,10,12}, {0,2,6,8,12,14} },            0.55, 0.10, 0.75, "120-128" },
        { "EDM",       { {0,2,4,6,8,10,12,14}, {0,3,6,8,10,12,14}, {0,2,4,8,10,12} }, 0.50, 0.00, 0.85, "126-150" },
        { "R&B",       { {0,3,7,10,14}, {0,4,6,10,13}, {0,6,8,12} },               0.90, 0.15, 0.65, "60-90" },
        { "Rock",      { {0,4,8,12}, {0,8,10,12}, {0,4,6,8,12,14} },               0.80, 0.00, 0.85, "100-140" }
    };
    return v;
}

// Indices de escala: 0 Mayor, 1 Menor, 2 Dorica, 3 Frigia, 4 Lidia, 5 Menor armonica, 6 Pent menor, 7 Pent mayor
inline const std::vector<std::vector<int>>& scales()
{
    static const std::vector<std::vector<int>> v = {
        {0,2,4,5,7,9,11}, {0,2,3,5,7,8,10}, {0,2,3,5,7,9,10}, {0,1,3,5,7,8,10},
        {0,2,4,6,7,9,11}, {0,2,3,5,7,8,11}, {0,3,5,7,10},     {0,2,4,7,9}
    };
    return v;
}

inline juce::StringArray scaleNames()
{
    return { "Mayor", "Menor", "Dorica", "Frigia", "Lidia", "Menor armonica",
             "Pentatonica menor", "Pentatonica mayor" };
}

inline const std::vector<Emotion>& emotions()
{
    static const std::vector<Emotion> v = {
        { "Feliz", 0, {-1,1,1,2,2,0,-2}, 0.20, 1.00, {2,1,4,5},
          "Brillante y bailable. Funciona con ritmos rapidos y sintes limpios." },
        { "Triste", 1, {-1,-1,-2,0,1,-1}, 0.10, 0.70, {3,6,0},
          "Melodia descendente. Usa piano, pad suave o guitarra con reverb." },
        { "Nostalgico", 2, {-1,1,-1,0,2,-2}, 0.10, 0.75, {3,6,2},
          "Dorica da un menor calido. Prueba piano electrico o sonido vintage." },
        { "Misterioso", 3, {1,-1,0,2,-3,1}, 0.20, 0.70, {0,3,5},
          "Frigia suena oscura y tensa. Funciona con bells, pluck o pads frios." },
        { "Epico", 5, {1,2,2,-1,3,0}, 0.25, 1.00, {5,7,0},
          "Melodia ascendente y dramatica. Dobla la melodia una octava arriba." },
        { "Romantico", 0, {-1,1,0,-1,2,1}, 0.12, 0.65, {6,2,1},
          "Notas largas y suaves. Piano, cuerdas o guitarra limpia." },
        { "Agresivo", 6, {0,-1,3,-3,1,0}, 0.30, 1.00, {0,7,5},
          "Notas repetidas y saltos. Usa sonidos con distorsion o saw duros." },
        { "Tranquilo", 7, {-1,1,0,1,-1,2}, 0.05, 0.50, {3,4,6},
          "Pocas notas y mucho espacio. La pentatonica casi nunca suena mal." }
    };
    return v;
}

template <class V>
inline bool has (const V& v, int x)
{
    return std::find (v.begin(), v.end(), x) != v.end();
}

inline std::vector<GenNote> generateMelody (const GenSettings& s)
{
    std::mt19937 rng ((unsigned) s.seed * 7919u + 17u);
    auto rnd = [&] (double a, double b) { return std::uniform_real_distribution<double> (a, b) (rng); };
    auto pick = [&] (const std::vector<int>& v)
    {
        return v[std::uniform_int_distribution<size_t> (0, v.size() - 1) (rng)];
    };
    auto clampi = [] (int v, int lo, int hi) { return std::max (lo, std::min (hi, v)); };

    const Emotion& emo = emotions()[(size_t) s.emotion];
    const Genre& gen = genres()[(size_t) s.genre];
    const int scaleIdx = s.scaleChoice == 0 ? emo.scale : s.scaleChoice - 1;
    const std::vector<int>& scale = scales()[(size_t) scaleIdx];
    const int root = s.root;
    const int tonicMid = 60 + 12 * s.octave + (root <= 6 ? root : root - 12);

    // Notas disponibles de la escala (3 octavas)
    std::vector<int> pool;
    for (int m = tonicMid - 12; m <= tonicMid + 24; ++m)
        if (has (scale, ((m - root) % 12 + 12) % 12))
            pool.push_back (m);

    const int center = (int) (std::find (pool.begin(), pool.end(), tonicMid) - pool.begin());
    const int lastIdx = (int) pool.size() - 1;

    const int third = has (scale, 3) ? 3 : 4;
    const std::vector<int> chordPcs { root % 12, (root + third) % 12, (root + 7) % 12 };
    const std::vector<int> tonicPcs { root % 12 };
    const std::vector<int> domPcs { (root + 7) % 12 };

    auto snap = [&] (int idx, const std::vector<int>& pcs)
    {
        for (int d = 0; d < (int) pool.size(); ++d)
        {
            const int cands[2] = { idx - d, idx + d };
            for (int j : cands)
                if (j >= 0 && j <= lastIdx && has (pcs, pool[(size_t) j] % 12))
                    return j;
        }
        return idx;
    };

    // Ritmos
    const double dens = std::max (0.25, std::min (1.0, s.density / 100.0 * emo.density));
    auto thin = [&] (const std::vector<int>& p)
    {
        std::vector<int> out;
        for (size_t k = 0; k < p.size(); ++k)
            if (k == 0 || rnd (0.0, 1.0) < dens)
                out.push_back (p[k]);
        if (out.size() < 2)
            out = { p[0], p[1] };
        return out;
    };

    const auto& pats = gen.pats;
    const int i1 = std::uniform_int_distribution<int> (0, (int) pats.size() - 1) (rng);
    int i2 = i1;
    while (i2 == i1)
        i2 = std::uniform_int_distribution<int> (0, (int) pats.size() - 1) (rng);

    const std::vector<int> p1 = thin (pats[(size_t) i1]);
    const std::vector<int> p2 = thin (pats[(size_t) i2]);
    std::vector<int> p3 = p1;
    if (has (p1, 14))
    {
        if (p3.size() > 1)
            p3.pop_back();
    }
    else
    {
        p3.push_back (14);
        std::sort (p3.begin(), p3.end());
    }

    // Motivo (contorno de 8 notas, en grados de la escala)
    std::vector<int> motif { 0 };
    for (int i = 0; i < 7; ++i)
    {
        int step;
        if (rnd (0.0, 1.0) < emo.leap)
            step = pick (std::vector<int> { -4, -3, 3, 4 });
        else
            step = pick (emo.moves);
        motif.push_back (clampi (motif.back() + step, -5, 6));
    }
    std::vector<int> inversion;
    for (int o : motif)
        inversion.push_back (2 * motif[0] - o);

    const int lifts[4] = { 0, 0, 2, 1 };
    std::vector<GenNote> out;

    for (int bar = 0; bar < s.bars; ++bar)
    {
        const int phrase = bar / 4, pos = bar % 4;
        const bool lastBar = (bar == s.bars - 1);
        const std::vector<int>& onsets = pos == 2 ? p2 : (pos == 3 ? p3 : p1);

        std::vector<int> offs;
        int shift = 0;
        if (pos == 0)
            offs = motif;
        else if (pos == 1)
        {
            offs = motif;
            shift = rnd (0.0, 1.0) < 0.5 ? -1 : 1;
        }
        else if (pos == 2)
        {
            offs = inversion;
            shift = 2;
        }
        else
        {
            offs.assign (motif.begin(), motif.begin() + 6);
            offs.push_back (pick (emo.moves) + motif[5]);
            offs.push_back (pick (emo.moves) + motif[5]);
        }

        const int base = center + lifts[phrase % 4] + shift;

        for (size_t i = 0; i < onsets.size(); ++i)
        {
            const int st = onsets[i];
            int idx = clampi (base + offs[i % offs.size()], 0, lastIdx);
            const bool isLastOfBar = (i == onsets.size() - 1);
            const bool finalNote = isLastOfBar && pos == 3;

            if (pos == 0 && i == 0)
                idx = snap (idx, chordPcs);
            if (finalNote)
                idx = snap (idx, (lastBar || phrase % 2 == 1) ? tonicPcs : domPcs);

            const int nxt = (i + 1 < onsets.size()) ? onsets[i + 1] : 16;
            double len = (nxt - st) * 0.25 * gen.gate;
            if (isLastOfBar)
                len = (16 - st) * 0.25 * (lastBar ? 1.0 : 0.9);

            double t = bar * 4.0 + st * 0.25;
            if (st % 2 == 1)
                t += gen.swing * 0.25;

            const double v = gen.vel + (st % 4 == 0 ? 0.10 : 0.0) + rnd (-0.06, 0.06);
            const float vel = (float) std::max (0.3, std::min (1.0, v));

            out.push_back ({ t, std::max (0.05, len), pool[(size_t) idx], vel });
        }
    }
    return out;
}
} // namespace mg
