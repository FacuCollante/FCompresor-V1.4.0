#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "CompressorEngine.h"
#include "Editor.h"

using APVTS = juce::AudioProcessorValueTreeState;

// Presets: nombre, psi, ataque(ms), release(ms), entrada(dB), salida(dB), full aire
struct Preset { const char* name; float psi, atk, rel, in, out; bool full; };
static const Preset kPresets[] {
    { "Por Defecto",        100, 10, 100, 0, 0, false },
    { "Control de picos",   140, 0.3f, 80, 0, 0, false },
    { "Pegada bateria",     110, 30, 120, 0, 2, false },
    { "Voz con cuerpo",      90, 8, 150, 3, 0, false },
    { "Bajo solido",        120, 15, 200, 0, 1, false },
    { "Bus pegamento",       60, 30, 300, 0, 0, false },
    { "Aplastar (Full Aire)",180, 1, 60, 6, -3, true },
};

class FCompresor : public juce::AudioProcessor {
public:
    FCompresor() : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                                   .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
                   state(*this, nullptr, "FCompresor", layout()) {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        if (auto rd = std::unique_ptr<juce::AudioFormatReader>(fm.createReaderFor(std::make_unique<juce::MemoryInputStream>(
                BinaryData::fullaire_mp3, (size_t) BinaryData::fullaire_mp3Size, false)))) {
            const int n = (int) std::min<juce::int64>(rd->lengthInSamples, (juce::int64) (rd->sampleRate * 60));
            mp3.setSize(2, n); rd->read(&mp3, 0, n, 0, true, true); mp3Rate = rd->sampleRate;
        }
    }
    static APVTS::ParameterLayout layout() {
        APVTS::ParameterLayout l;
        auto add = [&l](const char* id, const char* name, float lo, float hi, float def, float mid = 0.f) {
            juce::NormalisableRange<float> r(lo, hi); if (mid > 0.f) r.setSkewForCentre(mid);
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name, r, def)); };
        add("psi", "PSI (ratio 1.5:1 a 10:1)", 0, 200, 100);
        add("attack", "Ataque (ms)", 0.1f, 100, 10, 10);
        add("release", "Release (ms)", 10, 1000, 100, 100);
        add("input", "Entrada (dB)", -24, 24, 0);
        add("output", "Salida (dB)", -24, 24, 0);
        add("mp3vol", "Volumen Full Aire", 0, 1, 0.5f);
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "fullair", 1 }, "Full Aire", false));
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "power", 1 }, "Power", true));
        return l;
    }
    void prepareToPlay(double sr, int) override { comp.prepare(sr); mp3Step = mp3Rate / sr; }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        return b.getMainInputChannelSet() == juce::AudioChannelSet::stereo() && b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals nd;
        const bool full = get("fullair") > .5f, on = get("power") > .5f;
        comp.set({ get("psi"), get("attack"), get("release"), get("input"), get("output"), full });
        if (full && !wasFull) mp3Pos = 0;
        wasFull = full;
        float vol = get("mp3vol"); vol *= vol;
        auto* l = buf.getWritePointer(0); auto* r = buf.getWritePointer(1);
        const int n = mp3.getNumSamples(); float gr = 0.f;
        for (int i = 0; i < buf.getNumSamples(); ++i) {
            if (on) gr = std::max(gr, comp.process(l[i], r[i]));
            if (full && n > 1) {                                   // meme: mp3 en bucle mientras Full Aire esta activo
                const int i0 = (int) mp3Pos, i1 = (i0 + 1) % n; const float f = (float) (mp3Pos - i0);
                auto smp = [&](int ch) { auto* d = mp3.getReadPointer(std::min(ch, mp3.getNumChannels() - 1)); return d[i0] + f * (d[i1] - d[i0]); };
                l[i] += vol * smp(0); r[i] += vol * smp(1);
                mp3Pos += mp3Step; if (mp3Pos >= n) mp3Pos -= n;
            }
        }
        grDb = gr;
    }
    juce::AudioProcessorEditor* createEditor() override { return new fcr::FCEditor(*this, state, grDb); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "FCompresor"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return (int) std::size(kPresets); }
    int getCurrentProgram() override { return cur; }
    void setCurrentProgram(int i) override {
        if (i < 0 || i >= getNumPrograms()) return;
        cur = i; const auto& p = kPresets[i];
        setP("psi", p.psi); setP("attack", p.atk); setP("release", p.rel); setP("input", p.in); setP("output", p.out); setP("fullair", p.full ? 1.f : 0.f);
    }
    const juce::String getProgramName(int i) override { return (i >= 0 && i < getNumPrograms()) ? juce::String(kPresets[i].name) : juce::String(); }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& d) override { if (auto x = state.copyState().createXml()) copyXmlToBinary(*x, d); }
    void setStateInformation(const void* d, int n) override { if (auto x = getXmlFromBinary(d, n)) state.replaceState(juce::ValueTree::fromXml(*x)); }
private:
    float get(const char* id) const { return state.getRawParameterValue(id)->load(); }
    void setP(const char* id, float v) { if (auto* p = state.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); }
    APVTS state; fc::Compressor comp; juce::AudioBuffer<float> mp3;
    double mp3Rate = 44100, mp3Step = 1, mp3Pos = 0; bool wasFull = false; int cur = 0; std::atomic<float> grDb { 0.f };
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FCompresor(); }
