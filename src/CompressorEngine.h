// FCompresor: compresor estereo enlazado, feed-forward, rodilla suave, detector pico+RMS,
// release de dos etapas (cuerpo/pegada) y saturacion suave tipo transformador.
#pragma once
#include <algorithm>
#include <cmath>
namespace fc {
struct Params { float psi = 100, atkMs = 10, relMs = 100, inDb = 0, outDb = 0; bool full = false; };
inline float db2lin(float d) { return std::pow(10.f, d / 20.f); }
class Compressor {
public:
    void prepare(double sr) { fs = (float) sr; hpA = 1.f - std::exp(-2.f * 3.14159265f * 90.f / fs); hpL = hpR = rms = pkEnv = grF = grS = 0; inG = outG = 1; set(p); }
    void set(const Params& q) {
        p = q;
        tIn = db2lin(q.inDb); tOut = db2lin(q.outDb);
        ratio = 1.5f + q.psi / 200.f * 8.5f; thr = -18.f; knee = 8.f; drive = 1.f;
        float atk = q.atkMs, rel = q.relMs;
        if (q.full) { ratio = std::min(20.f, ratio * 1.6f); thr = -24.f; knee = 3.f; atk *= 0.5f; drive = 2.f; }
        aA = coef(atk); aRF = coef(rel * 0.5f); aRS = coef(rel * 1.5f); aPk = coef(1.5f);
    }
    // devuelve la reduccion de ganancia en dB (>= 0)
    float process(float& l, float& r) {
        inG += 0.002f * (tIn - inG); outG += 0.002f * (tOut - outG);
        l *= inG; r *= inG;
        hpL += hpA * (l - hpL); hpR += hpA * (r - hpR);       // sidechain sin graves
        const float dl = l - hpL, dr = r - hpR;
        rms += 0.004f * (0.5f * (dl * dl + dr * dr) - rms);
        const float pk = std::max(std::abs(dl), std::abs(dr));
        pkEnv = std::max(pk, pkEnv * aPk);                    // detector de pico con caida corta: evita distorsion con ataque/release rapidos
        const float det = 0.5f * pkEnv + 0.5f * 1.41f * std::sqrt(rms);
        const float db = 20.f * std::log10(det + 1e-9f);
        const float over = db - thr;
        float tg = 0.f;
        if (2.f * over > -knee) {
            if (2.f * over < knee) { const float x = over + 0.5f * knee; tg = (1.f / ratio - 1.f) * x * x / (2.f * knee); }
            else tg = (1.f / ratio - 1.f) * over;
        }
        grF = tg < grF ? aA * grF + (1.f - aA) * tg : aRF * grF + (1.f - aRF) * tg;
        grS = tg < grS ? aA * grS + (1.f - aA) * tg : aRS * grS + (1.f - aRS) * tg;
        const float gr = 0.5f * (grF + grS), g = db2lin(gr);
        l = std::tanh(drive * l * g) / drive * outG;
        r = std::tanh(drive * r * g) / drive * outG;
        return -gr;
    }
private:
    float coef(float ms) const { return std::exp(-1.f / (std::max(ms, 0.01f) * 0.001f * fs)); }
    Params p; float fs = 44100.f, hpA = 0.01f, hpL = 0, hpR = 0, rms = 0, pkEnv = 0, aPk = 0, grF = 0, grS = 0, inG = 1, outG = 1, tIn = 1, tOut = 1;
    float ratio = 4, thr = -18, knee = 8, drive = 1, aA = 0, aRF = 0, aRS = 0;
};
}
