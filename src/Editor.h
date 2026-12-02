// Interfaz: usa exclusivamente la imagen assets/ui.png como fondo; los controles son zonas encima.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "BinaryData.h"
namespace fcr {
using APVTS = juce::AudioProcessorValueTreeState;
using juce::Colour; using juce::Graphics;
static const Colour kPanel(0xff1b1d20), kYellow(0xfff5c400);

struct Knob : juce::Slider {
    Knob() { setSliderStyle(RotaryVerticalDrag); setTextBoxStyle(NoTextBox, false, 0, 0); setMouseDragSensitivity(180); }
    void paint(Graphics& g) override {
        auto b = getLocalBounds().toFloat(); auto c = b.getCentre(); const float R = b.getWidth() / 2;
        g.setColour(kPanel); g.fillEllipse(b);
        const float a0 = -2.4f, a1 = 2.4f, ang = a0 + (float) valueToProportionOfLength(getValue()) * (a1 - a0), rr = R * 0.91f;
        auto arc = [&](float s, float e, Colour col) {
            juce::Path p; p.addCentredArc(c.x, c.y, rr, rr, 0.f, s, e, true);
            g.setColour(col); g.strokePath(p, juce::PathStrokeType(R * 0.12f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
        arc(a0, ang, kYellow); arc(ang, a1, Colour(0xff8c8c8c));
        g.setGradientFill(juce::ColourGradient(Colour(0xff34353a), c.x, c.y - R * .6f, Colour(0xff101112), c.x, c.y + R * .7f, false));
        g.fillEllipse(c.x - R * .68f, c.y - R * .68f, R * 1.36f, R * 1.36f);
        g.setColour(Colour(0xff050505)); g.drawEllipse(c.x - R * .68f, c.y - R * .68f, R * 1.36f, R * 1.36f, R * .03f);
        const float sx = std::sin(ang), sy = -std::cos(ang);
        g.setColour(juce::Colours::white);
        g.drawLine(c.x + sx * R * .2f, c.y + sy * R * .2f, c.x + sx * R * .58f, c.y + sy * R * .58f, R * .07f);
    }
};

struct Switch : juce::ToggleButton {
    void paintButton(Graphics& g, bool, bool) override {
        auto b = getLocalBounds().toFloat(); auto c = b.getCentre(); const float R = b.getWidth() / 2, dy = getToggleState() ? -1.f : 1.f;
        g.setColour(kPanel); g.fillEllipse(b);
        g.setColour(Colour(0xff3a3c40)); g.fillEllipse(c.x - R * .5f, c.y - R * .5f, R, R);
        g.setColour(Colour(0xffc9ccd1)); g.drawLine(c.x, c.y, c.x, c.y + dy * R * .62f, R * .26f);
        g.setColour(getToggleState() ? kYellow : Colour(0xffe8e8e8)); g.fillEllipse(c.x - R * .2f, c.y + dy * R * .62f - R * .2f, R * .4f, R * .4f);
    }
};

struct Power : juce::ToggleButton {
    void paintButton(Graphics& g, bool, bool) override {
        if (getToggleState()) return;                       // encendido: se ve la imagen original
        auto b = getLocalBounds().toFloat(); auto c = b.getCentre(); const float R = b.getWidth() / 2;
        g.setColour(Colour(0xff2a2c30)); g.fillEllipse(b);
        juce::Path p; p.addCentredArc(c.x, c.y, R * .4f, R * .4f, 0.f, .7f, 6.28f - .7f, true);
        p.startNewSubPath(c.x, c.y - R * .5f); p.lineTo(c.x, c.y - R * .08f);
        g.setColour(Colour(0xff777777)); g.strokePath(p, juce::PathStrokeType(R * .13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};

struct Gauge : juce::Component {
    float psi = 0.f;
    static juce::Point<float> pt(juce::Point<float> c, float v, float r) {
        const float a = (v / 200.f * 280.f - 140.f) * 3.14159265f / 180.f; return { c.x + std::sin(a) * r, c.y - std::cos(a) * r }; }
    void paint(Graphics& g) override {
        auto b = getLocalBounds().toFloat(); auto c = b.getCentre(); const float R = b.getWidth() / 2;
        g.setGradientFill(juce::ColourGradient(Colour(0xfff1ecd9), c.x, c.y - R * .5f, Colour(0xffd6cfb5), c.x, c.y + R, true));
        g.fillEllipse(b);
        g.setColour(Colour(0xff222222));
        for (int v = 0; v <= 200; v += 5) {
            const bool maj = v % 25 == 0;
            g.drawLine({ pt(c, (float) v, R * .93f), pt(c, (float) v, R * (maj ? .80f : .87f)) }, R * (maj ? .018f : .009f));
        }
        g.setFont(juce::Font(juce::FontOptions(R * .15f, juce::Font::bold)));
        for (int v = 0; v <= 200; v += 50) { auto q = pt(c, (float) v, R * .64f); g.drawText(juce::String(v), juce::Rectangle<float>(R * .4f, R * .2f).withCentre(q), juce::Justification::centred); }
        g.drawText("psi", juce::Rectangle<float>(R * .5f, R * .2f).withCentre({ c.x, c.y + R * .5f }), juce::Justification::centred);
        const float v = std::clamp(psi, 0.f, 200.f);
        g.setColour(Colour(0xffc4161c));
        g.drawLine({ c, pt(c, v, R * .82f) }, R * .03f);
        g.drawLine({ c, pt(c, v + 200.f, R * .18f) }, R * .03f);
        g.setColour(Colour(0xff2a2a2a)); g.fillEllipse(c.x - R * .07f, c.y - R * .07f, R * .14f, R * .14f);
    }
};

class FCEditor : public juce::AudioProcessorEditor, juce::Timer {
public:
    FCEditor(juce::AudioProcessor& p, APVTS& s, std::atomic<float>& grRef) : AudioProcessorEditor(p), proc(p), gr(grRef), st(s) {
        bg = juce::ImageCache::getFromMemory(BinaryData::ui_png, BinaryData::ui_pngSize);
        for (auto* k : { &psi, &atk, &rel, &in, &out, &vol }) { addAndMakeVisible(k); k->setPopupDisplayEnabled(true, true, this); }
        for (auto* b : { &saveBtn, &loadBtn }) { addAndMakeVisible(b);
            b->setColour(juce::TextButton::buttonColourId, Colour(0xff17191c)); b->setColour(juce::TextButton::textColourOffId, kYellow); }
        saveBtn.setButtonText("GUARDAR"); loadBtn.setButtonText("CARGAR");
        saveBtn.onClick = [this] { chooser = std::make_unique<juce::FileChooser>("Guardar preset", presetDir().getChildFile("MiPreset.fcpreset"), "*.fcpreset");
            chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                [this](const juce::FileChooser& c) { auto f = c.getResult(); if (f == juce::File()) return;
                    if (auto x = st.copyState().createXml()) x->writeTo(f.withFileExtension("fcpreset")); }); };
        loadBtn.onClick = [this] { chooser = std::make_unique<juce::FileChooser>("Cargar preset", presetDir(), "*.fcpreset");
            chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [this](const juce::FileChooser& c) { auto f = c.getResult(); if (!f.existsAsFile()) return;
                    if (auto x = juce::XmlDocument::parse(f)) st.replaceState(juce::ValueTree::fromXml(*x)); }); };
        addAndMakeVisible(gauge); addAndMakeVisible(full); addAndMakeVisible(power); addAndMakeVisible(presets);
        aPsi = std::make_unique<APVTS::SliderAttachment>(s, "psi", psi);       aAtk = std::make_unique<APVTS::SliderAttachment>(s, "attack", atk);
        aRel = std::make_unique<APVTS::SliderAttachment>(s, "release", rel);   aIn = std::make_unique<APVTS::SliderAttachment>(s, "input", in);
        aOut = std::make_unique<APVTS::SliderAttachment>(s, "output", out);    aVol = std::make_unique<APVTS::SliderAttachment>(s, "mp3vol", vol);
        aFull = std::make_unique<APVTS::ButtonAttachment>(s, "fullair", full); aPow = std::make_unique<APVTS::ButtonAttachment>(s, "power", power);
        for (int i = 0; i < p.getNumPrograms(); ++i) presets.addItem(p.getProgramName(i), i + 1);
        presets.setSelectedId(p.getCurrentProgram() + 1, juce::dontSendNotification);
        presets.onChange = [this] { proc.setCurrentProgram(presets.getSelectedId() - 1); };
        presets.setColour(juce::ComboBox::backgroundColourId, Colour(0xff17191c)); presets.setColour(juce::ComboBox::textColourId, juce::Colours::white);
        presets.setColour(juce::ComboBox::outlineColourId, Colour(0xff2e3035));    presets.setColour(juce::ComboBox::arrowColourId, juce::Colours::white);
        setResizable(true, true); setResizeLimits(480, 320, 2304, 1536);
        getConstrainer()->setFixedAspectRatio(1536.0 / 1024.0);
        setSize(960, 640); startTimerHz(30);
    }
    void paint(Graphics& g) override {
        g.drawImage(bg, 0, 0, getWidth(), getHeight(), 0, 0, bg.getWidth(), bg.getHeight());
        g.setColour(kYellow); g.setFont(juce::Font(juce::FontOptions(getWidth() * 0.022f, juce::Font::bold)));
        g.drawText("v1.4.0", juce::Rectangle<float>(70, 905, 200, 70).toNearestInt().transformedBy(juce::AffineTransform::scale(getWidth() / 1536.f)), juce::Justification::centredLeft);
    }
    void resized() override {
        const float s = getWidth() / 1536.f;
        auto put = [s](juce::Component& c, float cx, float cy, float r) { c.setBounds(juce::Rectangle<float>(2 * r * s, 2 * r * s).withCentre({ cx * s, cy * s }).toNearestInt()); };
        put(psi, 1286, 276, 102); put(atk, 1156, 517, 82); put(rel, 1395, 517, 83); put(in, 1156, 747, 81); put(out, 1399, 747, 79);
        put(vol, 1404, 964, 45); put(gauge, 843, 355, 138); put(full, 1187, 960, 34); put(power, 69, 42, 30);
        saveBtn.setBounds(juce::Rectangle<float>(690 * s, 20 * s, 130 * s, 44 * s).toNearestInt());
        loadBtn.setBounds(juce::Rectangle<float>(830 * s, 20 * s, 130 * s, 44 * s).toNearestInt());
        presets.setBounds(juce::Rectangle<float>(287 * s, 18 * s, 385 * s, 48 * s).toNearestInt());
    }
private:
    void timerCallback() override { gauge.psi += 0.35f * (gr.load() * 10.f - gauge.psi); gauge.repaint(); }
    static juce::File presetDir() { auto d = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("FCompresor"); d.createDirectory(); return d; }
    juce::AudioProcessor& proc; std::atomic<float>& gr; APVTS& st; juce::Image bg;
    juce::TextButton saveBtn, loadBtn; std::unique_ptr<juce::FileChooser> chooser;
    Knob psi, atk, rel, in, out, vol; Gauge gauge; Switch full; Power power; juce::ComboBox presets;
    std::unique_ptr<APVTS::SliderAttachment> aPsi, aAtk, aRel, aIn, aOut, aVol;
    std::unique_ptr<APVTS::ButtonAttachment> aFull, aPow;
};
}
