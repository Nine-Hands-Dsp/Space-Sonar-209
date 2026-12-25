// Vérifications du moteur + captures de l'interface de Space Sonar 209 (hors plugin) : tools/render
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <random>
#include <iostream>
using namespace juce;

// guitare de test : cordes pincées (Karplus-Strong), notes détachées puis silences (on entend les répétitions)
struct TestGuitar
{
    double fs; std::mt19937 rng { 7 }; std::uniform_real_distribution<double> u { -1.0, 1.0 };
    std::vector<double> str; size_t pos = 0; double t = 0, next = 0; int note = 0;
    explicit TestGuitar (double f) : fs (f) {}
    void pluck (double hz) { str.assign ((size_t) std::max (8.0, fs / hz), 0.0); for (auto& v : str) v = u (rng) * 0.5; pos = 0; }
    float next1()
    {
        static const double notes[8] = { 98.0, 146.8, 196.0, 246.9, 329.6, 293.7, 246.9, 220.0 };
        if (t >= next) { pluck (notes[note++ % 8]); next += note % 4 == 0 ? 1.0 : 0.25; }
        double y = 0;
        if (! str.empty()) { const size_t i1 = (pos + 1) % str.size(); y = str[pos]; str[pos] = 0.996 * 0.5 * (str[pos] + str[i1]); pos = i1; }
        t += 1.0 / fs;
        return (float) (y * (t < 3.0 || std::fmod (t, 4.0) < 2.0 ? 1.0 : 0.0));
    }
};

static void setP (SpaceSonarProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }

static void snap (Component& c, const String& name, float scale)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    File out = File::getCurrentWorkingDirectory().getChildFile (name);
    out.deleteFile();
    FileOutputStream os (out); PNGImageFormat png; png.writeImageToStream (img, os);
    std::cout << "ecrit " << out.getFullPathName() << " (" << img.getWidth() << "x" << img.getHeight() << ")\n";
}

// menu dessiné hors écran avec le LookAndFeel du plugin (en-tête + éléments)
static void snapMenu (SpaceSonarEditor& ed, const PopupMenu& m, const String& name)
{
    auto& lnf = ed.menuLnf;
    const int w = 420; int h = 14;
    PopupMenu::MenuItemIterator it (m);
    std::vector<std::pair<PopupMenu::Item, int>> items;
    while (it.next())
    {
        auto& item = it.getItem();
        int iw = 0, ih = 0;
        if (item.customComponent != nullptr) { item.customComponent->getIdealSize (iw, ih); }
        else lnf.getIdealPopupMenuItemSize (item.text, item.isSeparator, -1, iw, ih);
        items.push_back ({ item, ih }); h += ih;
    }
    Image img (Image::ARGB, w * 2, h * 2, true);
    Graphics g (img); g.addTransform (AffineTransform::scale (2.0f));
    lnf.drawPopupMenuBackground (g, w, h);
    int y = 7;
    for (auto& [item, ih] : items)
    {
        const Rectangle<int> r (7, y, w - 14, ih);
        if (item.customComponent != nullptr)
        {
            item.customComponent->setSize (r.getWidth(), r.getHeight());
            Graphics::ScopedSaveState ss (g); g.setOrigin (r.getPosition()); item.customComponent->paint (g);
        }
        else if (item.isSectionHeader) lnf.drawPopupMenuSectionHeader (g, r, item.text);
        else lnf.drawPopupMenuItem (g, r, item.isSeparator, item.isEnabled, false, item.isTicked, item.subMenu != nullptr, item.text, item.shortcutKeyDescription, item.image.get(), nullptr);
        y += ih;
    }
    File out = File::getCurrentWorkingDirectory().getChildFile (name);
    out.deleteFile(); FileOutputStream os (out); PNGImageFormat png; png.writeImageToStream (img, os);
    std::cout << "ecrit " << name << "\n";
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    const double fs = 48000.0; const int B = 256;
    MidiBuffer midi;
    const bool analyse = argc > 1 && String (argv[1]) == "analyse";

    if (analyse)
    {
        //---------------------------------------------------------- 1. stabilité : intensité max, tous les modes, saut de vitesse
        std::cout << "== Stabilite (intensite 10, 20 s, saut de Repeat Rate) ==\n";
        for (int m = 0; m < 12; ++m)
        {
            SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B);
            setP (p, "mode", (float) m); setP (p, "intensity", 10.0f); setP (p, "echoVol", 10.0f); setP (p, "reverbVol", 10.0f);
            setP (p, "condition", 10.0f); setP (p, "wf", 10.0f); setP (p, "lfoDepth", 10.0f); setP (p, "bass", 10.0f);
            p.prepareToPlay (fs, B);
            AudioBuffer<float> buf (2, B); std::mt19937 r (3); std::normal_distribution<float> nd (0.0f, 0.3f);
            float worst = 0; bool nan = false;
            for (int k = 0; k < (int) (20 * fs / B); ++k)
            {
                for (int i = 0; i < B; ++i) { const float v = k < 40 ? nd (r) : 0.0f; buf.setSample (0, i, v); buf.setSample (1, i, v); }
                if (k == 600) setP (p, "repeatRate", 10.0f);
                if (k == 1200) setP (p, "repeatRate", 0.0f);
                p.processBlock (buf, midi);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < B; ++i) { const float v = buf.getSample (c, i); if (! std::isfinite (v)) nan = true; worst = jmax (worst, std::abs (v)); }
            }
            std::cout << "  mode " << String (m + 1).paddedLeft (' ', 2) << "  crete max " << String (Decibels::gainToDecibels (worst), 1) << " dBFS" << (nan ? "  NaN !" : "") << "\n";
        }
        //---------------------------------------------------------- 2. temps des échos mesurés (impulsion, mode 1/2/3)
        std::cout << "== Temps de la tete 1 (Repeat Rate 0 / 5 / 10, NORMAL) ==\n";
        for (float rr : { 0.0f, 5.0f, 10.0f })
        {
            SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B);
            setP (p, "mode", 0.0f); setP (p, "repeatRate", rr); setP (p, "intensity", 0.0f); setP (p, "wf", 0.0f); setP (p, "condition", 0.0f);
            setP (p, "echoVol", 10.0f); setP (p, "stereo", 0.0f);
            p.prepareToPlay (fs, B);
            AudioBuffer<float> buf (2, B); int found = -1; long idx = 0; float best = 0;
            for (int k = 0; k < (int) (1.0 * fs / B); ++k)
            {
                buf.clear(); if (k == 0) { buf.setSample (0, 0, 0.5f); buf.setSample (1, 0, 0.5f); }
                p.processBlock (buf, midi);
                for (int i = 0; i < B; ++i, ++idx) if (idx > 100) { const float v = std::abs (buf.getSample (0, i)); if (v > best) { best = v; found = (int) idx; } }
            }
            std::cout << "  repeatRate " << rr << " -> " << String (found / fs * 1000.0, 1) << " ms\n";
        }
        //---------------------------------------------------------- 3. charge processeur
        std::cout << "== Charge processeur (48 kHz, Dual, mode 11, LFO, usure) ==\n";
        {
            SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B);
            setP (p, "mode", 10.0f); setP (p, "lfoDepth", 5.0f); setP (p, "condition", 8.0f); setP (p, "stereo", 1.0f);
            p.prepareToPlay (fs, B);
            TestGuitar gt (fs); AudioBuffer<float> buf (2, B);
            const double t0 = Time::getMillisecondCounterHiRes();
            for (int k = 0; k < (int) (10 * fs / B); ++k)
            {
                for (int i = 0; i < B; ++i) { const float v = gt.next1(); buf.setSample (0, i, v); buf.setSample (1, i, v); }
                p.processBlock (buf, midi);
            }
            std::cout << "  " << String ((Time::getMillisecondCounterHiRes() - t0) / 100.0, 2) << " % d'un coeur\n";
        }
        //---------------------------------------------------------- 4. bypass exact
        {
            SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B);
            setP (p, "power", 0.0f); p.prepareToPlay (fs, B);
            AudioBuffer<float> buf (2, B); double diff = 0;
            for (int k = 0; k < 400; ++k)
            {
                for (int i = 0; i < B; ++i) { const float v = (float) std::sin (0.05 * (k * B + i)); buf.setSample (0, i, v); buf.setSample (1, i, v); }
                AudioBuffer<float> ref; ref.makeCopyOf (buf);
                p.processBlock (buf, midi);
                if (k > 20) for (int i = 0; i < B; ++i) diff = jmax (diff, (double) std::abs (buf.getSample (0, i) - ref.getSample (0, i)));
            }
            std::cout << "Bypass : ecart max " << String (Decibels::gainToDecibels ((float) diff + 1e-12f), 1) << " dB\n";
        }
        //---------------------------------------------------------- 5. fichier audio de démonstration
        {
            SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B);
            p.loadFactoryPreset (3);
            p.prepareToPlay (fs, B);
            TestGuitar gt (fs); AudioBuffer<float> buf (2, B);
            AudioBuffer<float> all (2, (int) (12 * fs));
            for (int k = 0; k < (int) (12 * fs / B); ++k)
            {
                for (int i = 0; i < B; ++i) { const float v = gt.next1() * 0.5f; buf.setSample (0, i, v); buf.setSample (1, i, v); }
                if (k == (int) (6 * fs / B)) setP (p, "repeatRate", 8.0f);
                p.processBlock (buf, midi);
                for (int c = 0; c < 2; ++c) all.copyFrom (c, k * B, buf, c, 0, B);
            }
            File f = File::getCurrentWorkingDirectory().getChildFile ("demo_dub.wav"); f.deleteFile();
            WavAudioFormat wav;
            std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), fs, 2, 24, {}, 0));
            if (w) w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
            std::cout << "ecrit demo_dub.wav\n";
        }
        return 0;
    }

    //---------------------------------------------------------- mesures : temps des 3 tetes, niveau d'auto-oscillation
    if (argc > 1 && String (argv[1]) == "heads")
    {
        for (float rr : { 0.0f, 10.0f })
            for (int m : { 0, 1, 2 })
            {
                SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B); p.prepareToPlay (fs, B);
                setP (p, "mode", (float) m); setP (p, "repeatRate", rr); setP (p, "intensity", 0.0f); setP (p, "wf", 0.0f); setP (p, "condition", 0.0f);
                setP (p, "reverbVol", 0.0f);
                AudioBuffer<float> buf (2, B); int pos = 0; double best = 0; int bestAt = -1;
                for (int k = 0; k < (int) (1.0 * fs / B); ++k)
                {
                    buf.clear(); if (k == 2) { buf.setSample (0, 0, 0.5f); buf.setSample (1, 0, 0.5f); }
                    p.processBlock (buf, midi);
                    for (int i = 0; i < B; ++i) { const int at = pos + i - 2 * B; if (at > 200) { const double v = std::abs (buf.getSample (0, i)); if (v > best) { best = v; bestAt = at; } } }
                    pos += B;
                }
                std::cout << "  repeatRate " << rr << "  tete " << (m + 1) << " -> " << String (bestAt / fs * 1000.0, 1) << " ms\n";
            }
        for (int m : { 0, 2, 3, 10 })
        {
            SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B); p.prepareToPlay (fs, B);
            setP (p, "mode", (float) m); setP (p, "intensity", 10.0f); setP (p, "echoVol", 6.0f);
            TestGuitar gt (fs); AudioBuffer<float> buf (2, B); double pk = 0, rms = 0; int nrm = 0;
            for (int k = 0; k < (int) (15.0 * fs / B); ++k)
            {
                for (int i = 0; i < B; ++i) { const float v = k < (int) (0.4 * fs / B) ? gt.next1() * 0.5f : 0.0f; buf.setSample (0, i, v); buf.setSample (1, i, v); }
                p.processBlock (buf, midi);
                if (k > (int) (12.0 * fs / B)) for (int i = 0; i < B; ++i) { const double v = buf.getSample (0, i); pk = jmax (pk, std::abs (v)); rms += v * v; ++nrm; }
            }
            std::cout << "  auto-oscillation mode " << (m + 1) << " : crete " << String (Decibels::gainToDecibels ((float) pk), 1) << " dBFS, RMS " << String (Decibels::gainToDecibels ((float) std::sqrt (rms / jmax (1, nrm))), 1) << " dBFS\n";
        }
        return 0;
    }

    //---------------------------------------------------------- potard tourne : ecran PRESETS image par image
    if (argc > 1 && String (argv[1]) == "knobtest")
    {
        SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B); p.loadFactoryPreset (0); p.prepareToPlay (fs, B);
        SpaceSonarEditor ed (p); ed.setSize (1080, 432);
        for (int i = 0; i < 12; ++i) ed.timerCallback();
        File dir = File::getCurrentWorkingDirectory().getChildFile ("kt"); dir.deleteRecursively(); dir.createDirectory();
        for (int f = 0; f < 40; ++f)
        {
            if (f < 25) setP (p, "bass", 2.0f + 0.25f * (float) f);
            ed.timerCallback();
            for (auto* c : ed.getChildren()) if (auto* kn = dynamic_cast<nh::Knob*> (c)) kn->forceTick();
            auto img = ed.createComponentSnapshot ({ 420, 30, 300, 50 }, true, 2.0f);
            FileOutputStream os (dir.getChildFile (String::formatted ("f%02d.png", f))); PNGImageFormat png; png.writeImageToStream (img, os);
        }
        return 0;
    }

    //---------------------------------------------------------- STACK : image juste apres le basculement (fond direct) puis apres reconstruction du cache
    if (argc > 1 && String (argv[1]) == "stacktest")
    {
        SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B); p.loadFactoryPreset (0); p.prepareToPlay (fs, B);
        SpaceSonarEditor ed (p); ed.setSize (1080, 432);
        for (int i = 0; i < 12; ++i) ed.timerCallback();
        ed.setStacked (true);
        snap (ed, "stk_a.png", 1.0f);
        for (int i = 0; i < 12; ++i) ed.timerCallback();
        snap (ed, "stk_b.png", 1.0f);
        ed.setStacked (false);
        snap (ed, "stk_c.png", 1.0f);
        for (int i = 0; i < 12; ++i) ed.timerCallback();
        snap (ed, "stk_d.png", 1.0f);
        return 0;
    }

    //---------------------------------------------------------- captures (repere 3600 de large ; capture a 1800 px de large x 2 = resolution du design)
    auto shot = [&] (int preset, const String& name, std::function<void (SpaceSonarProcessor&)> tweak, int width, bool stack, float scale)
    {
        SpaceSonarProcessor p; p.setPlayConfigDetails (2, 2, fs, B);
        p.loadFactoryPreset (preset);
        if (tweak) tweak (p);
        p.uiStack = stack;
        p.prepareToPlay (fs, B);
        SpaceSonarEditor ed (p); ed.setSize (width, (int) std::lround (width * (stack ? 0.7 : 0.4)));
        ed.setTransform (AffineTransform::scale (scale));    // ecran HiDPI simule : caches construits a la resolution de la capture
        TestGuitar gt (fs); AudioBuffer<float> buf (2, B);
        for (int k = 0; k < (int) (3.0 * fs / B); ++k)
        {
            for (int i = 0; i < B; ++i) { const float v = gt.next1() * 0.6f; buf.setSample (0, i, v); buf.setSample (1, i, v); }
            p.processBlock (buf, midi);
            if (k % 6 == 0) ed.timerCallback();
        }
        for (int i = 0; i < 12; ++i) ed.timerCallback();
        for (int i = 0; i < 4; ++i) for (auto* c : ed.getChildren()) if (auto* kn = dynamic_cast<nh::Knob*> (c)) kn->forceTick();
        ed.statusTime = -1.0e9; ed.statusAlpha = 0;
        snap (ed, name, scale);
        if (name == "ss_default.png")
        {
            ed.showStatus (String::fromUTF8 ("REPEAT RATE  5.0  \xc2\xb7  HEAD 3  372 ms")); ed.statusAlpha = 1.0f; snap (ed, "ss_status.png", scale);
            snapMenu (ed, ed.buildContextMenu(), "menu_main.png");
            snapMenu (ed, ed.buildContextMenu ("repeatRate"), "menu_knob.png");
        }
    };
    shot (0, "ss_default.png", {}, 1800, false, 2.0f);
    shot (0, "ss_stack.png", {}, 1800, true, 2.0f);
    shot (3, "ss_dub.png", [] (SpaceSonarProcessor& p) { setP (p, "inputSel", 0.0f); }, 1800, true, 2.0f);
    shot (5, "ss_single_reverb_only.png", [] (SpaceSonarProcessor& p) { setP (p, "stereo", 0.0f); setP (p, "echoCancel", 1.0f); setP (p, "power", 1.0f); }, 1080, true, 1.0f);
    return 0;
}
