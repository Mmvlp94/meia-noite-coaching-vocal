#pragma once
#include <JuceHeader.h>

// =============================================================================
//  Detector de afinacao (YIN) para voz.
//  O audio e filtrado e reduzido para ~24 kHz (faixa da voz: ~50 a 1100 Hz),
//  analisado em janelas de 1024 amostras com salto de 256 (~10,7 ms).
//  Sem alocacao de memoria no processamento: seguro para a thread de audio.
// =============================================================================
class PitchTracker
{
public:
    struct Result
    {
        bool voiced = false;
        float freq = 0.0f;       // Hz
        float clarity = 0.0f;    // 0..1 (1 = periodicidade perfeita)
        float rms = 0.0f;
    };

    static constexpr int window = 1024;
    static constexpr int hop = 256;
    static constexpr int tauMax = window / 2;

    void prepare (double sampleRate)
    {
        factor = juce::jmax (1, (int) std::round (sampleRate / 24000.0));
        analysisRate = sampleRate / factor;
        using C = juce::dsp::IIR::Coefficients<float>;
        const float fc = (float) juce::jmin (analysisRate * 0.45, 10000.0);
        *lp1.coefficients = *C::makeLowPass (sampleRate, fc, 0.541f);
        *lp2.coefficients = *C::makeLowPass (sampleRate, fc, 1.307f);
        tauMin = juce::jmax (2, (int) (analysisRate / 1100.0));
        reset();
    }

    void reset()
    {
        lp1.reset(); lp2.reset();
        buf.fill (0.0f);
        writePos = 0; hopCount = 0; decimCount = 0;
    }

    double getAnalysisRate() const { return analysisRate; }
    double getHopSeconds() const   { return hop / analysisRate; }

    // Alimenta uma amostra (taxa original). Retorna true quando um novo resultado esta pronto.
    bool push (float x, Result& out)
    {
        const float y = lp2.processSample (lp1.processSample (x));
        if (++decimCount < factor) return false;
        decimCount = 0;

        buf[(size_t) writePos] = y;
        writePos = (writePos + 1) % window;
        if (++hopCount < hop) return false;
        hopCount = 0;
        analyse (out);
        return true;
    }

private:
    void analyse (Result& r)
    {
        // copia a janela em ordem cronologica
        for (int i = 0; i < window; ++i)
            frame[(size_t) i] = buf[(size_t) ((writePos + i) % window)];

        double energy = 0.0;
        for (int i = 0; i < window; ++i) energy += (double) frame[(size_t) i] * frame[(size_t) i];
        r.rms = (float) std::sqrt (energy / window);
        r.voiced = false; r.freq = 0.0f; r.clarity = 0.0f;
        if (r.rms < 0.0035f) return; // silencio (~ -49 dBFS)

        // funcao diferenca + media cumulativa normalizada
        const int w = window - tauMax;
        d[0] = 1.0f;
        double running = 0.0;
        for (int tau = 1; tau < tauMax; ++tau)
        {
            double sum = 0.0;
            const float* a = frame.data();
            const float* b = frame.data() + tau;
            for (int j = 0; j < w; ++j)
            {
                const float diff = a[j] - b[j];
                sum += (double) diff * diff;
            }
            running += sum;
            d[(size_t) tau] = running > 0.0 ? (float) (sum * tau / running) : 1.0f;
        }

        // primeiro vale abaixo do limiar
        const float threshold = 0.15f;
        int best = -1;
        for (int tau = tauMin; tau < tauMax - 1; ++tau)
        {
            if (d[(size_t) tau] < threshold)
            {
                while (tau + 1 < tauMax - 1 && d[(size_t) tau + 1] < d[(size_t) tau]) ++tau;
                best = tau;
                break;
            }
        }
        if (best < 0)
        {
            // sem vale claro: aceita o minimo global se for razoavel
            float mn = 1.0f; int at = -1;
            for (int tau = tauMin; tau < tauMax - 1; ++tau)
                if (d[(size_t) tau] < mn) { mn = d[(size_t) tau]; at = tau; }
            if (at < 0 || mn > 0.3f) return;
            best = at;
        }

        // interpolacao parabolica
        double tauF = best;
        if (best > 1 && best < tauMax - 1)
        {
            const double s0 = d[(size_t) best - 1], s1 = d[(size_t) best], s2 = d[(size_t) best + 1];
            const double den = 2.0 * (2.0 * s1 - s2 - s0);
            if (std::abs (den) > 1e-12) tauF = best + (s2 - s0) / den;
        }

        r.clarity = 1.0f - juce::jlimit (0.0f, 1.0f, d[(size_t) best]);
        r.freq = (float) (analysisRate / tauF);
        r.voiced = r.freq > 50.0f && r.freq < 1200.0f;
    }

    juce::dsp::IIR::Filter<float> lp1, lp2;
    std::array<float, window> buf {}, frame {};
    std::array<float, tauMax> d {};
    int writePos = 0, hopCount = 0, decimCount = 0, factor = 2, tauMin = 20;
    double analysisRate = 24000.0;
};
