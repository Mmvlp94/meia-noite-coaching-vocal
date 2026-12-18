#pragma once
#include <JuceHeader.h>

// =============================================================================
//  Estatisticas do take: afinacao, tendencia, tom, extensao e notas para treinar
// =============================================================================
namespace vocal
{
    inline juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

    inline juce::String pcName (int pc)
    {
        static const char* n[] = { "D\xc3\xb3", "D\xc3\xb3#", "R\xc3\xa9", "R\xc3\xa9#", "Mi", "F\xc3\xa1",
                                   "F\xc3\xa1#", "Sol", "Sol#", "L\xc3\xa1", "L\xc3\xa1#", "Si" };
        return u8 (n[((pc % 12) + 12) % 12]);
    }

    // MIDI 60 = Do4 (do central)
    inline juce::String noteName (int midi) { return pcName (midi) + juce::String (midi / 12 - 1); }

    inline juce::String keyName (int key) // 0-11 maior, 12-23 menor
    {
        if (key < 0) return "-";
        return pcName (key % 12) + (key < 12 ? " maior" : " menor");
    }

    inline bool inScale (int midi, int key)
    {
        if (key < 0) return true;
        static const int major[] = { 0, 2, 4, 5, 7, 9, 11 };
        static const int minor[] = { 0, 2, 3, 5, 7, 8, 10 };
        const int root = key % 12;
        const int rel = (((midi - root) % 12) + 12) % 12;
        for (int i = 0; i < 7; ++i)
            if ((key < 12 ? major[i] : minor[i]) == rel) return true;
        return false;
    }

    inline juce::String formatTime (double t)
    {
        if (t < 0) return "--:--";
        const int s = (int) t;
        return juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2);
    }

    struct Moment
    {
        int note = -1;
        double time = -1.0;
        float cents = 0.0f;
        float dur = 0.0f;
    };

    class Stats
    {
    public:
        void reset() { *this = Stats(); }

        // Um quadro com voz (pitch ja suavizado, em MIDI fracionado)
        void addVoiced (float midi, double dt, double songTime, float tolerance)
        {
            // histerese: continua na mesma nota ate +/-70 cents (nota desafinada com
            // vibrato nao e confundida com a nota vizinha). So depois de 80 ms estavel,
            // para notas de passagem (glissando) nao prenderem a nota)
            int n = (int) std::lround (midi);
            if (seg.note >= 0 && seg.dur >= 0.08f && silenceRun < 0.06 && std::abs (midi - (float) seg.note) < 0.7f)
                n = seg.note;
            if (n < 0 || n > 127) return;
            const float c = (midi - (float) n) * 100.0f;

            noteDur[(size_t) n] += (float) dt;
            noteCents[(size_t) n] += c * (float) dt;
            if (std::abs (c) <= tolerance) noteInTune[(size_t) n] += (float) dt;
            pcDur[(size_t) (n % 12)] += (float) dt;
            totalVoiced += dt;
            if (std::abs (c) <= tolerance) totalInTune += dt;

            // segmentacao em notas
            if (seg.note == n && silenceRun < 0.06)
            {
                seg.dur += (float) dt;
                segSum += c * (float) dt;
            }
            else
            {
                closeSegment();
                seg.note = n;
                seg.time = songTime;
                seg.dur = (float) dt;
                segSum = c * (float) dt;
            }
            silenceRun = 0.0;
        }

        void addSilence (double dt)
        {
            silenceRun += dt;
            if (silenceRun >= 0.06) closeSegment();
        }

        // ---- leitura ----
        double getVoicedSeconds() const { return totalVoiced; }
        float inTunePercent() const      { return totalVoiced > 0 ? (float) (100.0 * totalInTune / totalVoiced) : 0.0f; }

        float meanCents() const
        {
            double s = 0, t = 0;
            for (int i = 0; i < 128; ++i) { s += noteCents[(size_t) i]; t += noteDur[(size_t) i]; }
            return t > 0 ? (float) (s / t) : 0.0f;
        }

        // nota no percentil p (0..1) da distribuicao de tempo
        int percentileNote (float p) const
        {
            double total = 0; for (auto v : noteDur) total += v;
            if (total <= 0) return -1;
            double acc = 0;
            for (int i = 0; i < 128; ++i)
            {
                acc += noteDur[(size_t) i];
                if (acc >= total * p) return i;
            }
            return 127;
        }

        // notas extremas com pelo menos 0,3 s cantadas (evita erros soltos)
        int lowestNote() const  { for (int i = 0; i < 128; ++i)  if (noteDur[(size_t) i] >= 0.3f) return i; return -1; }
        int highestNote() const { for (int i = 127; i >= 0; --i) if (noteDur[(size_t) i] >= 0.3f) return i; return -1; }

        // media de cents e % afinado numa faixa de notas
        void regionStats (int lo, int hi, float& mean, float& inTune, double& dur) const
        {
            double s = 0, t = 0, it = 0;
            for (int i = juce::jmax (0, lo); i <= juce::jmin (127, hi); ++i)
            { s += noteCents[(size_t) i]; t += noteDur[(size_t) i]; it += noteInTune[(size_t) i]; }
            mean = t > 0 ? (float) (s / t) : 0.0f;
            inTune = t > 0 ? (float) (it / t) : 0.0f;
            dur = t;
        }

        // Tom por correlacao com perfis de Krumhansl-Kessler
        int detectKey (float* confidence = nullptr) const
        {
            if (totalVoiced < 4.0) { if (confidence) *confidence = 0; return -1; }
            static const double maj[] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
            static const double mnr[] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
            auto corr = [this] (const double* prof, int root)
            {
                double mx = 0, my = 0;
                for (int i = 0; i < 12; ++i) { mx += pcDur[(size_t) ((i + root) % 12)]; my += prof[i]; }
                mx /= 12; my /= 12;
                double sxy = 0, sxx = 0, syy = 0;
                for (int i = 0; i < 12; ++i)
                {
                    const double x = pcDur[(size_t) ((i + root) % 12)] - mx, y = prof[i] - my;
                    sxy += x * y; sxx += x * x; syy += y * y;
                }
                return (sxx > 0 && syy > 0) ? sxy / std::sqrt (sxx * syy) : 0.0;
            };
            int best = -1; double bestR = -2;
            for (int r = 0; r < 12; ++r)
            {
                const double a = corr (maj, r), b = corr (mnr, r);
                if (a > bestR) { bestR = a; best = r; }
                if (b > bestR) { bestR = b; best = 12 + r; }
            }
            if (confidence) *confidence = (float) bestR;
            return best;
        }

        const std::array<Moment, 5>& getWorst() const { return worst; }

        // ---- salvar / restaurar no projeto ----
        juce::ValueTree toTree() const
        {
            juce::ValueTree t ("STATS");
            t.setProperty ("voiced", totalVoiced, nullptr);
            t.setProperty ("intune", totalInTune, nullptr);
            juce::String nd, nc, ni;
            for (int i = 0; i < 128; ++i)
            {
                nd << juce::String (noteDur[(size_t) i], 4) << ",";
                nc << juce::String (noteCents[(size_t) i], 4) << ",";
                ni << juce::String (noteInTune[(size_t) i], 4) << ",";
            }
            t.setProperty ("nd", nd, nullptr);
            t.setProperty ("nc", nc, nullptr);
            t.setProperty ("ni", ni, nullptr);
            for (auto& m : worst)
                if (m.note >= 0)
                {
                    juce::ValueTree w ("W");
                    w.setProperty ("n", m.note, nullptr); w.setProperty ("t", m.time, nullptr);
                    w.setProperty ("c", m.cents, nullptr); w.setProperty ("d", m.dur, nullptr);
                    t.appendChild (w, nullptr);
                }
            return t;
        }

        void fromTree (const juce::ValueTree& t)
        {
            reset();
            if (! t.isValid()) return;
            totalVoiced = t.getProperty ("voiced", 0.0);
            totalInTune = t.getProperty ("intune", 0.0);
            auto load = [&] (const char* key, std::array<float, 128>& arr)
            {
                juce::StringArray parts; parts.addTokens (t.getProperty (key).toString(), ",", "");
                for (int i = 0; i < 128 && i < parts.size(); ++i) arr[(size_t) i] = parts[i].getFloatValue();
            };
            load ("nd", noteDur); load ("nc", noteCents); load ("ni", noteInTune);
            for (int i = 0; i < 128; ++i) pcDur[(size_t) (i % 12)] += noteDur[(size_t) i];
            int k = 0;
            for (auto w : t)
                if (w.hasType ("W") && k < 5)
                    worst[(size_t) k++] = { (int) w.getProperty ("n"), (double) w.getProperty ("t"),
                                            (float) w.getProperty ("c"), (float) w.getProperty ("d") };
        }

    private:
        void closeSegment()
        {
            if (seg.note >= 0 && seg.dur >= 0.15f)
            {
                Moment m = seg;
                m.cents = segSum / seg.dur;
                // mantem as 5 notas mais desafinadas (|cents| maior)
                int slot = -1;
                float weakest = 1.0e9f;
                for (int i = 0; i < 5; ++i)
                {
                    const float v = worst[(size_t) i].note < 0 ? -1.0f : std::abs (worst[(size_t) i].cents);
                    if (v < weakest) { weakest = v; slot = i; }
                }
                if (slot >= 0 && std::abs (m.cents) > weakest)
                    worst[(size_t) slot] = m;
            }
            seg = Moment();
            segSum = 0.0f;
        }

        std::array<float, 128> noteDur {}, noteCents {}, noteInTune {};
        std::array<float, 12> pcDur {};
        double totalVoiced = 0.0, totalInTune = 0.0, silenceRun = 1.0;
        Moment seg;
        float segSum = 0.0f;
        std::array<Moment, 5> worst {};
    };

    // ---- textos do relatorio ----
    inline juce::String tendencyText (const Stats& s)
    {
        if (s.getVoicedSeconds() < 3.0) return u8 ("Cante um pouco mais para medir.");
        const float m = s.meanCents();
        juce::String t;
        if (std::abs (m) < 5.0f) t = u8 ("Centrado na nota");
        else t = juce::String (m < 0 ? "Tende a ficar abaixo" : "Tende a ficar acima");
        t << " (" << (m > 0 ? "+" : "") << juce::String (juce::roundToInt (m)) << " cents)";

        const int lo = s.percentileNote (0.25f), hi = s.percentileNote (0.75f);
        float mHi, itHi; double dHi; s.regionStats (hi, 127, mHi, itHi, dHi);
        float mLo, itLo; double dLo; s.regionStats (0, lo, mLo, itLo, dLo);
        if (dHi > 1.0 && std::abs (mHi) >= 10.0f && std::abs (mHi - m) >= 6.0f)
            t << u8 (". Nos agudos: ") << (mHi > 0 ? "+" : "") << juce::String (juce::roundToInt (mHi)) << " cents";
        if (dLo > 1.0 && std::abs (mLo) >= 10.0f && std::abs (mLo - m) >= 6.0f)
            t << u8 (". Nos graves: ") << (mLo > 0 ? "+" : "") << juce::String (juce::roundToInt (mLo)) << " cents";
        return t;
    }

    inline juce::String suggestionText (const Stats& s)
    {
        if (s.getVoicedSeconds() < 10.0) return u8 ("Grave pelo menos 10 segundos de voz para receber uma sugest\xc3\xa3o.");
        const int lo = s.percentileNote (0.2f), hi = s.percentileNote (0.8f);
        float mHi, itHi; double dHi; s.regionStats (hi, 127, mHi, itHi, dHi);
        float mLo, itLo; double dLo; s.regionStats (0, lo, mLo, itLo, dLo);
        if (dHi > 1.5 && mHi < -12.0f && itHi < 0.6f)
            return u8 ("As notas agudas ficam baixas e inst\xc3\xa1veis. Experimente baixar o tom da m\xc3\xbasica em 1 tom (2 semitons) e compare.");
        if (dLo > 1.5 && itLo < 0.5f)
            return u8 ("As notas graves est\xc3\xa3o inst\xc3\xa1veis. Experimente subir o tom da m\xc3\xbasica em 1 semitom e compare.");
        if (s.inTunePercent() < 60.0f)
            return u8 ("O tom parece adequado, mas a afina\xc3\xa7\xc3\xa3o geral pede treino: grave as frases mais dif\xc3\xad" "ceis em trechos menores.");
        return u8 ("O tom atual parece confort\xc3\xa1vel para essa voz.");
    }

    inline juce::String reportText (const Stats& s, int key, float tolerance)
    {
        juce::String r;
        r << u8 ("Meia Noite Coaching Vocal \xe2\x80\x94 Relat\xc3\xb3rio do take\n\n");
        r << u8 ("Afina\xc3\xa7\xc3\xa3o: ") << juce::String (juce::roundToInt (s.inTunePercent())) << u8 ("% do tempo dentro de \xc2\xb1")
          << juce::String (juce::roundToInt (tolerance)) << " cents\n";
        r << u8 ("Tend\xc3\xaancia: ") << tendencyText (s) << "\n";
        r << "Tom: " << keyName (key) << "\n";
        const int lo = s.lowestNote(), hi = s.highestNote();
        if (lo >= 0)
            r << u8 ("Extens\xc3\xa3o: ") << noteName (lo) << u8 (" a ") << noteName (hi)
              << u8 (" (conforto: ") << noteName (s.percentileNote (0.1f)) << u8 (" a ") << noteName (s.percentileNote (0.9f)) << ")\n";
        bool any = false;
        for (auto& m : s.getWorst()) if (m.note >= 0 && std::abs (m.cents) > tolerance) any = true;
        if (any)
        {
            r << "\nNotas para treinar:\n";
            auto w = s.getWorst();
            std::sort (w.begin(), w.end(), [] (const Moment& a, const Moment& b) { return a.time < b.time; });
            for (auto& m : w)
                if (m.note >= 0 && std::abs (m.cents) > tolerance)
                    r << u8 ("\xe2\x80\xa2 ") << formatTime (m.time) << " " << noteName (m.note) << " ("
                      << (m.cents > 0 ? "+" : "") << juce::String (juce::roundToInt (m.cents)) << " cents)\n";
        }
        r << u8 ("\nSugest\xc3\xa3o: ") << suggestionText (s);
        return r;
    }
}
