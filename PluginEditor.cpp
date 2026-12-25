#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;
using namespace ssui;

static double nowMs() { return Time::getMillisecondCounterHiRes(); }
static Image png (const void* d, int n) { return ImageCache::getFromMemory (d, n); }
static const String dot = String::fromUTF8 ("  \xc2\xb7  ");
#define IMG(n) png (BinaryData::n, BinaryData::n##Size)

namespace col
{
    const Colour green (0xff46c860), greenDim (0xff2c8a3f), text (0xffeef1f3), dim (0xff8f9693), faint (0xff4e5352),
                 boxOn (0xff565a5a), boxOff (0xff1e1f20), edgeOn (0xffd6dad6), edgeOff (0xff4e5050), wireOn (0xffd6dad6), wireOff (0xff4a4c4c),
                 pill (0xff323536), pillOn (0xff38a050), red (0xffff2a3c), label (0xffc4cac6);
    const Colour accent (0xff46c860);        // couleur de la pédale (pastille des menus)
}

namespace geo   // repère de la maquette (manifest.json)
{
    const Rectangle<float> presetScreen (1478, 152, 644, 59);
    const Point<float> needlePivot (621, 780), needleSpritePivot (5.0f, 320.7f), shadowSpritePivot (21.0f, 336.7f);
    const Rectangle<float> needleClip (421, 373, 400, 266);          // fond noir de la vitre, arrêt juste au-dessus du biseau du bas
    struct Bar { Rectangle<float> slot; Point<float> peak; };
    const Bar bars[4] = { { { 943.69f, 381.03f, 15, 209.42f }, { 944.89f, 366.84f } }, { { 969.01f, 381.03f, 15, 209.42f }, { 970.21f, 366.84f } },
                          { { 1033.99f, 381.03f, 15, 209.42f }, { 1035.19f, 366.84f } }, { { 1059.31f, 381.03f, 15, 209.42f }, { 1060.51f, 366.84f } } };
    const Point<float> ledPeak (233, 562.86f), ledStack (3064, 562.86f), ledPower (3306, 562.86f);
    const Rectangle<float> vuArea (405, 355, 690, 300);
}

//==============================================================================
//  Interrupteur rectangulaire
//==============================================================================
RectSwitch::RectSwitch (SpaceSonarEditor& e, Rectangle<float> r, std::vector<Image> images, std::function<int()> g, std::function<void (int)> s, String paramId)
    : rect (r), ed (e), imgs (std::move (images)), get (std::move (g)), set (std::move (s)), pid (std::move (paramId))
{
    shown.resize (imgs.size());
    setMouseCursor (MouseCursor::PointingHandCursor);
}

void RectSwitch::place() { setBounds (rect.transformedBy (AffineTransform::scale (ed.k())).toNearestInt()); }

void RectSwitch::rescale (float phys)
{
    for (size_t i = 0; i < imgs.size(); ++i) shown[i] = nh::downscale (imgs[i], roundToInt ((float) getWidth() * phys), roundToInt ((float) getHeight() * phys));
    repaint();
}

void RectSwitch::paint (Graphics& g)
{
    const int i = jlimit (0, (int) imgs.size() - 1, get());
    last = i;
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (shown[(size_t) i].isValid() ? shown[(size_t) i] : imgs[(size_t) i], getLocalBounds().toFloat());
}

int RectSwitch::posAt (float x) const { return jlimit (0, (int) imgs.size() - 1, (int) (x / (float) jmax (1, getWidth()) * (float) imgs.size())); }

void RectSwitch::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { if (pid.isNotEmpty()) ed.showParamMenu (pid); else ed.showContextMenu(); return; }
    const int n = (int) imgs.size(), cur = get();
    const int p = n == 2 ? 1 - cur : posAt (e.position.x);
    if (p != cur) { set (p); repaint(); }
}

void RectSwitch::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : -w.deltaX;
    if (std::abs (d) < 0.01f) return;
    const int p = jlimit (0, (int) imgs.size() - 1, get() + (d > 0 ? 1 : -1));
    if (p != get()) { set (p); repaint(); }
}

void RectSwitch::mouseDrag (const MouseEvent& e)
{
    if (e.mods.isPopupMenu() || imgs.size() < 3) return;
    const int p = posAt (e.position.x);
    if (p != get()) { set (p); repaint(); }
}

//==============================================================================
//  Inverseur à levier
//==============================================================================
LeverToggle::LeverToggle (SpaceSonarEditor& e, Point<float> centre, Image on, Point<float> onTL, Image off, Point<float> offTL,
                          std::function<bool()> g, std::function<void (bool)> s, String paramId)
    : ed (e), c (centre), imOn (std::move (on)), imOff (std::move (off)), get (std::move (g)), set (std::move (s)), pid (std::move (paramId))
{
    rOn  = Rectangle<float> (onTL.x, onTL.y, (float) imOn.getWidth(), (float) imOn.getHeight());
    rOff = Rectangle<float> (offTL.x, offTL.y, (float) imOff.getWidth(), (float) imOff.getHeight());
    all = rOn.getUnion (rOff).expanded (2);
    setMouseCursor (MouseCursor::PointingHandCursor);
}

void LeverToggle::place() { setBounds (all.transformedBy (AffineTransform::scale (ed.k())).getSmallestIntegerContainer()); }

Rectangle<float> LeverToggle::local (Rectangle<float> u) const
{
    const float s = ed.k();
    return u.transformedBy (AffineTransform::scale (s)).translated (-(float) getX(), -(float) getY());
}

void LeverToggle::rescale (float phys)
{
    const auto a = local (rOn), b = local (rOff);
    shOn  = nh::downscale (imOn,  roundToInt (a.getWidth() * phys), roundToInt (a.getHeight() * phys));
    shOff = nh::downscale (imOff, roundToInt (b.getWidth() * phys), roundToInt (b.getHeight() * phys));
    repaint();
}

void LeverToggle::paint (Graphics& g)
{
    const bool on = get();
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    if (on) g.drawImage (shOn.isValid() ? shOn : imOn, local (rOn));
    else    g.drawImage (shOff.isValid() ? shOff : imOff, local (rOff));
}

bool LeverToggle::hitTest (int x, int y)
{
    const auto p = Point<float> ((float) (x + getX()), (float) (y + getY())) / ed.k();
    return p.getDistanceFrom (c) < 58.0f || (get() ? rOn : rOff).contains (p);
}

void LeverToggle::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { if (pid.isNotEmpty()) ed.showParamMenu (pid); else ed.showContextMenu(); return; }
    set (! get());
    repaint();
}

//==============================================================================
//  Fenêtre
//==============================================================================
SpaceSonarEditor::SpaceSonarEditor (SpaceSonarProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    reg   = Typeface::createSystemTypefaceFor (BinaryData::PoppinsRegular_ttf, BinaryData::PoppinsRegular_ttfSize);
    med   = Typeface::createSystemTypefaceFor (BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize);
    bold  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize);
    light = Typeface::createSystemTypefaceFor (BinaryData::PoppinsLight_ttf, BinaryData::PoppinsLight_ttfSize);
    menuLnf.f = { reg, med, bold };

    frontBg = IMG (front_bg_png);
    lowerBg = IMG (lower_bg_jpg);
    ledOn = IMG (led_on_png); ledOff = IMG (led_off_png);
    vuGrad = IMG (vu_digital_gradient_15x209_png); peakOn = IMG (vu_digital_peak_on_13x5_png);
    // aiguille prolongée jusqu'au pivot (sous le bord bas de la vitre) : elle sort de derrière le cadre ;
    // le haut (pointe) du sprite est gardé, le corps est répété jusqu'au pivot
    auto extend = [] (const Image& src, int keepRows, int repRow, int newH)
    {
        Image out (Image::ARGB, src.getWidth(), newH, true);
        const Image::BitmapData sd (src, Image::BitmapData::readOnly);
        Image::BitmapData dd (out, Image::BitmapData::writeOnly);
        for (int y = 0; y < newH; ++y)
        {
            const int sy = y < keepRows ? y : repRow;
            for (int x = 0; x < src.getWidth(); ++x) dd.setPixelColour (x, y, sd.getPixelColour (x, sy));
        }
        return out;
    };
    needle = extend (IMG (needle_white_png), 150, 100, 324);             // pivot du sprite : (5 ; 320,7)
    needleShadow = extend (IMG (needle_shadow_png), 150, 100, 340);      // pivot du sprite : (21 ; 336,7)
    glass = { { IMG (glass_presets_1dark_png), IMG (glass_presets_2light_png), { 1476, 150 } },
              { IMG (glass_vu_in_L_1dark_png), IMG (glass_vu_in_L_2light_png), { 940, 360 } },
              { IMG (glass_vu_in_R_1dark_png), IMG (glass_vu_in_R_2light_png), { 966, 360 } },
              { IMG (glass_vu_out_L_1dark_png), IMG (glass_vu_out_L_2light_png), { 1031, 360 } },
              { IMG (glass_vu_out_R_1dark_png), IMG (glass_vu_out_R_2light_png), { 1057, 360 } },
              { IMG (glass_vu_needle_1dark_png), IMG (glass_vu_needle_2light_png), { 411, 363 } } };

    // potard de la façade (calques 800 px du paquet) : couronne qui tourne, reflet + centre fixes, index qui tourne ;
    // ombres déjà cuites dans le fond
    Image mid (Image::ARGB, 800, 800, true);
    {
        Graphics g (mid);
        g.drawImageAt (IMG (knob_reflect_png), 0, 0);
        g.drawImageAt (IMG (knob_center_png), 0, 0);
    }
    nh::Knob::Layers dome;
    dome.crown = IMG (knob_crown_png);
    dome.fixedMid = mid;
    dome.top = IMG (knob_indicator_png);
    nh::Knob::Layers black { IMG (knob_black_shadow_png), {}, IMG (knob_black_cap_png), {}, IMG (knob_black_marker_png), IMG (knob_black_highlight_png) };

    knobPos = {
        { "mode", 1486.5f, 720, 160, false },
        { "bass", 2060, 566.19f, 100, false }, { "treble", 2400, 566.19f, 95, false }, { "reverbVol", 2740, 566.19f, 100, false },
        { "repeatRate", 2060, 952.19f, 100, false }, { "intensity", 2400, 952.19f, 100, false }, { "echoVol", 2740, 952.19f, 100, false },
        { "micVol", 233, 952.19f, 100, false }, { "paVol", 621, 952.19f, 100, false }, { "instVol", 1009, 952.19f, 100, false },
        // panneau du dessous (coordonnées v1)
        { "speed", 1120, 1170, 24, true }, { "lfoRate", 1310, 1170, 24, true }, { "lfoShape", 1410, 1170, 24, true }, { "lfoDepth", 1510, 1170, 24, true },
        { "condition", 905, 1330, 24, true }, { "wf", 1010, 1330, 24, true }, { "motor", 1120, 1330, 24, true },
        { "lowCut", 1265, 1330, 24, true }, { "highCut", 1385, 1330, 24, true }, { "master", 1510, 1330, 24, true } };
    for (auto& kp : knobPos)
    {
        nh::Knob::Style st;
        st.shadowOffset = {};
        if (String (kp.id) == "mode")
        {
            // 12 crans tous les 30° : 1 à 11 de -150° à +150°, REVERB ONLY en bas (180°)
            st.startAngle = degreesToRadians (-150.0f); st.endAngle = degreesToRadians (180.0f);
            st.dragPixels = 330.0f;
            st.blurMax = 0.0f;                               // sélecteur à crans : pas de flou de mouvement
        }
        if (kp.lower) st.shadowOffset = { 0.025f, 0.025f };
        auto* prm = proc.apvts.getParameter (kp.id);
        auto kn = std::make_unique<nh::Knob> (*prm, kp.lower ? black : dome, st);
        const String id = kp.id;
        kn->onRightClick = [this, id] (const MouseEvent&) { showParamMenu (id); };
        addAndMakeVisible (*kn);
        knobs.push_back (std::move (kn));
    }

    // interrupteurs (rectangles exacts du manifeste)
    auto choice = [this] (const char* id) { return [this, id] { return (int) std::lround (proc.apvts.getRawParameterValue (id)->load()); }; };
    auto setter = [this] (const char* id) { return [this, id] (int v) { setParamUndoable (id, (float) v); }; };
    const auto s2L = IMG (switch2_L_png), s2R = IMG (switch2_R_png), s3L = IMG (switch3_L_png), s3C = IMG (switch3_C_png), s3R = IMG (switch3_R_png);
    // ECHO / NORMAL (instrument) : gauche = ECHO (echoOn 1), droite = NORMAL (0)
    switches.push_back (std::make_unique<RectSwitch> (*this, Rectangle<float> (1299.52f, 1261.02f, 140.43f, 73), std::vector<Image> { s2L, s2R },
        [this] { return proc.prm.echoOn->load() > 0.5f ? 0 : 1; }, [this] (int p) { setParamUndoable ("echoOn", p == 0 ? 1.0f : 0.0f); }, "echoOn"));
    switches.push_back (std::make_unique<RectSwitch> (*this, Rectangle<float> (1705.86f, 1261.02f, 188.28f, 73), std::vector<Image> { s3L, s3C, s3R },
        choice ("inputSel"), setter ("inputSel"), "inputSel"));
    switches.push_back (std::make_unique<RectSwitch> (*this, Rectangle<float> (2135.82f, 1261.02f, 188.28f, 73), std::vector<Image> { s3L, s3C, s3R },
        choice ("outLevel"), setter ("outLevel"), "outLevel"));
    // ECHO / NORMAL sous ECHO CANCEL : gauche = ECHO (écho entendu), droite = NORMAL (écho coupé)
    switches.push_back (std::make_unique<RectSwitch> (*this, Rectangle<float> (2935.93f, 1261.02f, 140.43f, 73), std::vector<Image> { s2L, s2R },
        [this] { return proc.prm.echoCancel->load() > 0.5f ? 1 : 0; }, [this] (int p) { proc.setParam ("echoCancel", (float) p); }, "echoCancel"));
    // A / B
    switches.push_back (std::make_unique<RectSwitch> (*this, Rectangle<float> (2676.36f, 148.92f, 127.31f, 66), std::vector<Image> { IMG (switch2small_L_png), IMG (switch2small_R_png) },
        [this] { return proc.abSlot; }, [this] (int p) { proc.switchAB (p); showStatus (p == 0 ? "SETTINGS A" : "SETTINGS B"); repaint(); }, String()));
    for (auto& s : switches) addAndMakeVisible (*s);

    const auto tOn = IMG (toggle_on_png), tOff = IMG (toggle_off_png);
    stackToggle = std::make_unique<LeverToggle> (*this, Point<float> (3064, 913), tOn, Point<float> (3017.66f, 839.62f), tOff, Point<float> (3018.90f, 866.66f),
        [this] { return stacked; }, [this] (bool s) { setStacked (s); }, String());
    powerToggle = std::make_unique<LeverToggle> (*this, Point<float> (3306, 913), tOn, Point<float> (3259.66f, 839.62f), tOff, Point<float> (3260.90f, 866.66f),
        [this] { return proc.prm.power->load() > 0.5f; }, [this] (bool s) { setParamUndoable ("power", s ? 1.0f : 0.0f); }, "power");
    addAndMakeVisible (*stackToggle); addAndMakeVisible (*powerToggle);

    glow = (float) NineHandsGlow::percent (JucePlugin_Name) / 100.0f;
    addMouseListener (this, true);              // annuler / rétablir : chaque geste sur une commande
    setOpaque (true);
    setResizable (true, true);
    stacked = proc.uiStack.load();
    for (size_t i = 0; i < knobs.size(); ++i) knobs[i]->setVisible (! knobPos[i].lower || stacked);
    applyLimits (kW);
    setWindowWidth (sizeWidth (NineHandsWindow::openIndex (JucePlugin_Name, proc.uiSizeIdx.load(), numSizes)));

    for (auto* prm : proc.getParameters()) lastVals.push_back (prm->getValue());
    lastPresetSerial = proc.presetSerial.load();
    powerLevel = proc.prm.power->load() > 0.5f ? 1.0f : 0.0f;
    startTimerHz (30);
}

SpaceSonarEditor::~SpaceSonarEditor()
{
    PopupMenu::dismissAllActiveMenus();
    stopTimer();
}

Font SpaceSonarEditor::font (int w, float h) const
{
    const auto& tf = w == 0 ? reg : w == 1 ? med : w == 2 ? bold : light;
    return Font (FontOptions (tf).withPointHeight (h));
}

// limites + proportions ; la largeur est conservée (sinon l'ancien rapport de proportions agrandit la fenêtre)
void SpaceSonarEditor::applyLimits (int keepWidth)
{
    const int w = jlimit (kW, kMaxW, keepWidth > 0 ? keepWidth : getWidth());
    getConstrainer()->setFixedAspectRatio (0.0);
    setResizeLimits (kW, heightFor (kW), kMaxW, heightFor (kMaxW));
    hostLock.setLimits (kW, heightFor (kW), kMaxW, heightFor (kMaxW));
    setSize (w, heightFor (w));
    getConstrainer()->setFixedAspectRatio (stacked ? 3600.0 / 2520.0 : 2.5);
}

void SpaceSonarEditor::setWindowWidth (int w)
{
    w = jlimit (kW, kMaxW, w);
    setSize (w, heightFor (w));
    hostLock.enforce();
}

// inverseur STACK : panneau du dessous (3600 x 1080) sous la façade, même largeur
void SpaceSonarEditor::setStacked (bool s)
{
    if (s == stacked) return;
    stacked = s;
    proc.uiStack = s;
    for (size_t i = 0; i < knobs.size(); ++i) knobs[i]->setVisible (! knobPos[i].lower || stacked);
    applyLimits (getWidth());
    hostLock.enforce();
    // fond reconstruit tout de suite à la nouvelle taille : pas d'ancien fond étiré ni de zone vide pendant le basculement
    rebuildCache();
    resizeSettle = 0;
}

void SpaceSonarEditor::resized()
{
    // jamais de setSize ici (mise à l'échelle Windows -> boucle avec l'hôte)
    const float s = k();
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const auto& kp = knobPos[i];
        if (kp.lower)
        {
            const float side = 2.0f * kp.r * 1.30f * v2::LS;
            knobs[i]->setBounds (Rectangle<float> (side * s, side * s).withCentre (Point<float> (v2::LX (kp.x), v2::LY (kp.y)) * s).toNearestInt());
        }
        else knobs[i]->setBounds (Rectangle<float> (2 * kp.r * s, 2 * kp.r * s).withCentre (Point<float> (kp.x, kp.y) * s).toNearestInt());
    }
    for (auto& sw : switches) sw->place();
    stackToggle->place(); powerToggle->place();
    resizeSettle = 2;
}

//==============================================================================
//  Anti-gel v2
//==============================================================================
void SpaceSonarEditor::useSoftwareRenderer()
{
    auto* peer = getPeer();
    if ((void*) peer != lastPeer) { lastPeer = (void*) peer; repaint(); }
    lastRendererCheck = nowMs();
   #if JUCE_WINDOWS
    if (peer != nullptr)
    {
        int sw = peer->getAvailableRenderingEngines().indexOf ("Software Renderer");
        if (sw < 0) sw = 0;
        if (peer->getCurrentRenderingEngine() != sw) peer->setCurrentRenderingEngine (sw);
    }
   #endif
}

void SpaceSonarEditor::parentHierarchyChanged() { useSoftwareRenderer(); hostLock.track (*this); }
void SpaceSonarEditor::visibilityChanged()      { useSoftwareRenderer(); if (isShowing()) repaint(); }

void SpaceSonarEditor::askRepaint (Rectangle<float> u)
{
    if (repaintAskedMs <= 0.0) repaintAskedMs = nowMs();
    repaint (u.transformedBy (AffineTransform::scale (k())).getSmallestIntegerContainer().expanded (2));
}

// textes du panneau du dessous (ceux de la v1, aux nouvelles dimensions), en vectoriel
void SpaceSonarEditor::drawLowerTexts (Graphics& g)
{
    struct T { float x, y; const char* s; float size, track; };
    static const T t[] = { { 425, 975, "BLOCK DIAGRAM", 11, 1.3f }, { 905, 1110, "STEREO MODE", 10.5f, 1 }, { 1120, 1010, "RATE RANGE", 10.5f, 1 },
                           { 1120, 1210, "SPEED", 10, 1 }, { 1410, 1010, "TAPE SPEED LFO", 10.5f, 1 }, { 1310, 1105, "RATE", 10, 1 },
                           { 1410, 1105, "WAVEFORM", 10, 1 }, { 1510, 1105, "DEPTH", 10, 1 }, { 905, 1268, "CONDITION", 10, 1 }, { 1010, 1268, "W/F", 10, 1 },
                           { 1120, 1268, "MOTOR TORQUE", 10, 1 }, { 1265, 1268, "LOW CUT", 10, 1 }, { 1385, 1268, "HIGH CUT", 10, 1 }, { 1510, 1268, "MASTER", 10, 1 } };
    g.setColour (col::label);
    for (const auto& x : t)
    {
        const float sz = x.size * v2::LS;
        auto f = font (1, sz).withExtraKerningFactor (x.track / x.size);
        g.setFont (f);
        const float wd = GlyphArrangement::getStringWidth (f, x.s) + 8.0f;
        g.drawText (x.s, Rectangle<float> (wd, sz * 2.0f).withCentre ({ v2::LX (x.x), v2::LY (x.y) }), Justification::centred, false);
    }
}

// fond de la façade (+ panneau du dessous) à la résolution physique de l'écran (timer uniquement, jamais dans paint)
void SpaceSonarEditor::rebuildCache()
{
    const float phys = jlimit (1.0f, 4.0f, (float) Component::getApproximateScaleFactorForComponent (this));
    const int w = roundToInt ((float) getWidth() * phys), h = roundToInt ((float) getHeight() * phys);
    if (w <= 0 || h <= 0) return;
    const int hf = jmin (h, roundToInt (v2::kFH * k() * phys));
    Image img (Image::RGB, w, h, false);
    {
        Graphics g (img);
        g.fillAll (Colour (0xff141516));
        g.drawImageAt (nh::downscale (frontBg, w, hf), 0, 0);
        if (stacked && h > hf)
        {
            g.drawImageAt (nh::downscale (lowerBg, w, h - hf, Image::RGB), 0, hf);
            g.addTransform (AffineTransform::scale (k() * phys));
            drawLowerTexts (g);
        }
    }
    cache = img;
    cacheScale = phys;
    for (auto& s : switches) s->rescale (phys);
    stackToggle->rescale (phys); powerToggle->rescale (phys);
    repaint();
}

//==============================================================================
//  Dessin
//==============================================================================
void SpaceSonarEditor::paint (Graphics& g)
{
    lastPaintMs = nowMs(); repaintAskedMs = 0;
    g.fillAll (Colour (0xff141516));
    g.setImageResamplingQuality (Graphics::mediumResamplingQuality);
    // fond : toujours le cache (aucun dessin lourd ici) ; le STACK reconstruit le cache tout de suite (setStacked)
    if (cache.isValid()) g.drawImage (cache, getLocalBounds().toFloat());
    else g.drawImage (frontBg, Rectangle<float> (0, 0, (float) getWidth(), v2::kFH * k()));
    g.addTransform (AffineTransform::scale (k()));
    paintFront (g);
    if (stacked) { paintDiagram (g); paintLower (g); }
}

void SpaceSonarEditor::paintFront (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    // LED : lentille du paquet, halo dosé par Glow (la lentille allumée reste à fond)
    auto led = [&] (Point<float> c, float level)
    {
        const auto r = Rectangle<float> (42, 42).withCentre (c);
        g.drawImage (ledOff, r);
        if (level > 0.01f)
        {
            ColourGradient h (col::red.withAlpha (0.45f * level * glow), c.x, c.y, col::red.withAlpha (0.0f), c.x + 62.0f, c.y, true);
            g.setGradientFill (h); g.fillEllipse (r.expanded (40));
            g.setOpacity (level); g.drawImage (ledOn, r); g.setOpacity (1.0f);
        }
    };
    led (geo::ledPeak, peakLevel);
    led (geo::ledStack, stacked ? 1.0f : 0.0f);
    led (geo::ledPower, powerLevel);

    // vu-mètres numériques : dégradé complet en position fixe, coupé au niveau ; voyant de crête
    const float lv[4] = { meterIn[0], meterIn[1], meterOut[0], meterOut[1] };
    const double t = nowMs();
    const double clip[4] = { clipIn[0], clipIn[1], clipOut[0], clipOut[1] };
    for (int i = 0; i < 4; ++i)
    {
        const auto& b = geo::bars[i];
        const float n = jlimit (0.0f, 1.0f, (lv[i] + 48.0f) / 48.0f);
        if (n > 0.0f)
        {
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (b.slot.withTop (b.slot.getBottom() - b.slot.getHeight() * n).getSmallestIntegerContainer());
            g.drawImage (vuGrad, b.slot);
        }
        if (t - clip[i] < 1200.0) g.drawImage (peakOn, Rectangle<float> (b.peak.x, b.peak.y, 13, 5));
    }

    // aiguille : ombre (+4, +4) puis aiguille, autour du pivot, coupées à la vitre
    {
        Graphics::ScopedSaveState ss (g);
        Path clipP; clipP.addRectangle (geo::needleClip);
        g.reduceClipRegion (clipP);
        const float a = degreesToRadians (vuAngle);
        g.drawImageTransformed (needleShadow, AffineTransform::translation (-geo::shadowSpritePivot.x, -geo::shadowSpritePivot.y)
                                                 .rotated (a).translated (geo::needlePivot.x + 4.0f, geo::needlePivot.y + 4.0f));
        g.drawImageTransformed (needle, AffineTransform::translation (-geo::needleSpritePivot.x, -geo::needleSpritePivot.y)
                                           .rotated (a).translated (geo::needlePivot.x, geo::needlePivot.y));
    }

    // écran PRESETS : nom du preset / ligne d'état (au même endroit, fondu croisé)
    {
        const auto& p = geo::presetScreen;
        const float a = nameAlpha;
        if (a > 0.01f)
        {
            g.setFont (font (1, 27));
            g.setColour (col::text.withAlpha (a));
            g.drawFittedText (proc.presetName + (proc.presetDirty.load() ? " *" : ""), p.reduced (70, 0).toNearestInt(), Justification::centred, 1, 0.75f);
            for (int side = 0; side < 2; ++side)
            {
                const float cx = side == 0 ? p.getX() + 34 : p.getRight() - 34, cy = p.getCentreY();
                Path tr;
                if (side == 0) tr.addTriangle (cx + 6, cy - 9, cx + 6, cy + 9, cx - 9, cy);
                else           tr.addTriangle (cx - 6, cy - 9, cx - 6, cy + 9, cx + 9, cy);
                g.setColour ((hoverZone == side + 1 ? Colours::white : col::text.withAlpha (0.55f)).withMultipliedAlpha (a));
                g.fillPath (tr);
            }
        }
        if (statusAlpha > 0.01f)
        {
            g.setFont (font (1, 27));
            g.setColour (col::text.withAlpha (statusAlpha));
            g.drawFittedText (status, p.reduced (34, 0).toNearestInt(), Justification::centred, 1, 0.6f);
        }
    }

    // verres (assombrissement puis reflet), en dernier par-dessus les écrans.
    // JUCE dessine les images avec l'opacité de la dernière couleur choisie : sans cette remise à 1, les verres
    // prenaient l'opacité du texte de l'écran PRESETS (en fondu) et les vu-mètres changeaient de luminosité
    g.setOpacity (1.0f);
    for (const auto& gl : glass)
    {
        g.drawImageAt (gl.dark, (int) gl.at.x, (int) gl.at.y);
        g.drawImageAt (gl.light, (int) gl.at.x, (int) gl.at.y);
    }
}

void SpaceSonarEditor::paintDiagram (Graphics& g)
{
    const int md = (int) proc.prm.mode->load();
    const auto& M = ss::mode (md);
    const int sel = (int) proc.prm.inputSel->load();
    const bool dual = (int) proc.prm.stereo->load() == 1;
    const bool on = proc.prm.power->load() > 0.5f;
    const bool echo = on && M.echo && proc.prm.echoCancel->load() < 0.5f;
    const bool send = echo && proc.prm.echoOn->load() > 0.5f;
    const bool rev = on && M.reverb;

    // coordonnées v1 -> panneau du dessous v2 (positions : X 2,25 / Y 3 ; traits et textes : x 2,25)
    auto P  = [] (Point<float> p) { return Point<float> (v2::LX (p.x), v2::LY (p.y)); };
    auto RM = [] (Rectangle<float> r) { return Rectangle<float>::leftTopRightBottom (v2::LX (r.getX()), v2::LY (r.getY()), v2::LX (r.getRight()), v2::LY (r.getBottom())); };
    using v2::LS;
    auto wire = [&] (std::initializer_list<Point<float>> pts, bool act)
    {
        Path pth; bool first = true;
        for (auto pt : pts) { if (first) pth.startNewSubPath (P (pt)); else pth.lineTo (P (pt)); first = false; }
        g.setColour (act ? col::wireOn : col::wireOff);
        g.strokePath (pth, PathStrokeType (1.6f * LS, PathStrokeType::mitered, PathStrokeType::square));
    };
    auto box = [&] (Rectangle<float> r0, const String& lab, bool act, const String& sub = {})
    {
        const auto r = RM (r0);
        g.setColour (act ? col::boxOn : col::boxOff); g.fillRoundedRectangle (r, 3 * LS);
        g.setColour (act ? col::edgeOn : col::edgeOff); g.drawRoundedRectangle (r.reduced (0.8f * LS), 3 * LS, 1.6f * LS);
        g.setColour (act ? Colours::white : col::faint.brighter (0.4f));
        g.setFont (font (1, 10 * LS));
        if (sub.isEmpty()) g.drawText (lab, r, Justification::centred);
        else
        {
            g.drawText (lab, r.withTrimmedBottom (r.getHeight() * 0.4f), Justification::centredBottom);
            g.setFont (font (1, 7.5f * LS));
            g.drawText (sub, r.withTrimmedTop (r.getHeight() * 0.62f), Justification::centredTop);
        }
    };

    // entrées
    struct In { const char* n; float y; int type; bool right; };
    static const In ins[6] = { { "MIC L", 1012, 0, false }, { "MIC R", 1040, 0, true }, { "P.A. L", 1100, 1, false }, { "P.A. R", 1128, 1, true },
                               { "INST L", 1316, 2, false }, { "INST R", 1344, 2, true } };
    const float busL = 268, busR = 280;
    for (const auto& i : ins)
    {
        const bool act = on && i.type == sel && (! i.right || dual);
        const float xs = i.type == 0 ? 236.0f : 126.0f;
        wire ({ { xs, i.y }, { i.right ? busR : busL, i.y } }, act);
    }
    // préamplis micro
    wire ({ { 126, 1012 }, { 146, 1012 } }, on && sel == 0);
    wire ({ { 126, 1040 }, { 146, 1040 } }, on && sel == 0 && dual);
    // bus gauche et droit
    const float yIn = sel == 0 ? 1012.0f : sel == 1 ? 1100.0f : 1316.0f;
    wire ({ { busL, std::min (1014.0f, yIn) }, { busL, 1300.0f } }, false);
    wire ({ { busL, std::min (1014.0f, yIn) }, { busL, std::max (1150.0f, yIn) } }, on);
    wire ({ { busR, std::min (1040.0f, yIn + 28) }, { busR, 1344.0f } }, false);
    wire ({ { busR, std::min (1040.0f, yIn + 28) }, { busR, std::max (1316.0f, yIn + 28) } }, on && dual);
    // canal gauche : VU, écho, réverbe, son sec
    wire ({ { busL, 1014 }, { 300, 1014 } }, on);
    wire ({ { busL, 1080 }, { 300, 1080 } }, send);
    wire ({ { busL, 1150 }, { 300, 1150 } }, rev);
    wire ({ { busL, 1048 }, { 560, 1048 }, { 560, 1066 } }, on);
    wire ({ { 372, 1080 }, { 420, 1080 } }, echo);
    wire ({ { 500, 1080 }, { 540, 1080 } }, echo);
    wire ({ { 372, 1150 }, { 420, 1150 } }, rev);
    wire ({ { 500, 1150 }, { 580, 1150 }, { 580, 1094 } }, rev);
    wire ({ { 620, 1080 }, { 680, 1080 } }, on);
    // canal droit
    const bool d = on && dual;
    wire ({ { busR, 1236 }, { 300, 1236 } }, d && send);
    wire ({ { busR, 1300 }, { 300, 1300 } }, d && rev);
    wire ({ { busR, 1208 }, { 560, 1208 }, { 560, 1222 } }, d);
    wire ({ { 372, 1236 }, { 420, 1236 } }, d && echo);
    wire ({ { 500, 1236 }, { 540, 1236 } }, d && echo);
    wire ({ { 372, 1300 }, { 420, 1300 } }, d && rev);
    wire ({ { 500, 1300 }, { 580, 1300 }, { 580, 1250 } }, d && rev);
    wire ({ { 620, 1236 }, { 680, 1236 } }, d);
    if (! dual) wire ({ { 650, 1080 }, { 650, 1236 }, { 680, 1236 } }, on);          // SINGLE : même signal à droite

    for (const auto& i : ins)
        box ({ 70, i.y - 11, 56, 22 }, i.n, on && i.type == sel && (! i.right || dual));
    box ({ 146, 1001, 90, 22 }, "MIC AMP", on && sel == 0);
    box ({ 146, 1029, 90, 22 }, "MIC AMP", on && sel == 0 && dual);
    box ({ 300, 1001, 72, 26 }, "VU", on);
    box ({ 300, 1064, 72, 32 }, "ECHO", echo, "TAPE " + String (M.h[0] ? "1" : "") + (M.h[1] ? "2" : "") + (M.h[2] ? "3" : ""));
    box ({ 420, 1066, 80, 28 }, "TONE", echo);
    box ({ 540, 1064, 80, 32 }, "AMP", on, "H/M/L");
    box ({ 300, 1136, 72, 28 }, "REVERB", rev);
    box ({ 420, 1136, 80, 28 }, "MIC AMP", rev);
    box ({ 680, 1066, 80, 28 }, "OUT L", on);
    box ({ 300, 1220, 72, 32 }, "ECHO", d && echo, "TAPE");
    box ({ 420, 1222, 80, 28 }, "TONE", d && echo);
    box ({ 540, 1220, 80, 32 }, "AMP", d, "H/M/L");
    box ({ 300, 1286, 72, 28 }, "REVERB", d && rev);
    box ({ 420, 1286, 80, 28 }, "MIC AMP", d && rev);
    box ({ 680, 1222, 80, 28 }, "OUT R", on);
    g.setFont (font (1, 8 * LS)); g.setColour (col::dim);
    g.drawText ("BASS / TREBLE", RM ({ 410, 1098, 100, 14 }), Justification::centred);
    // temps des têtes
    const auto pr = proc.currentParams();
    const double d1 = ss::head1Seconds (pr) * 1000.0;
    String t = "MODE " + String (md < 11 ? String (md + 1) : String ("REVERB ONLY"));
    if (M.echo)
    {
        t << dot;
        bool first = true;
        for (int h = 0; h < 3; ++h) if (M.h[h]) { t << (first ? "" : "  ") << "H" << (h + 1) << " " << (int) std::lround (d1 * ss::headRatio (h)) << " ms"; first = false; }
        if (pr.sync) t << dot << "SYNC " << ss::noteName (ss::noteIndexFromKnob (pr.repeatRate));
    }
    g.setFont (font (1, 10 * LS).withExtraKerningFactor (0.06f)); g.setColour (col::green.withAlpha (on ? 0.95f : 0.4f));
    g.drawText (t, RM ({ 300, 1356, 480, 18 }), Justification::centredLeft);
}

static void pillBox (Graphics& g, Rectangle<float> r, Colour c) { g.setColour (c); g.fillRoundedRectangle (r, r.getHeight() * 0.5f); }

void SpaceSonarEditor::paintLower (Graphics& g)
{
    using v2::LS;
    auto RC = [] (float w, float h, Point<float> c) { return Rectangle<float> (w * LS, h * LS).withCentre ({ v2::LX (c.x), v2::LY (c.y) }); };
    auto pill = [&] (Rectangle<float> r, const String& lab, bool on)
    {
        pillBox (g, r, on ? col::pillOn : col::pill);
        g.setColour (on ? Colours::white : col::text.withAlpha (0.78f));
        g.setFont (font (1, 9 * LS));
        g.drawText (lab, r, Justification::centred);
    };
    pill (RC (110, 26, { 905, 1046 }), "TEMPO SYNC", proc.prm.sync->load() > 0.5f);
    const int st = (int) proc.prm.stereo->load();
    pill (RC (80, 26, { 905, 1146 }), "SINGLE", st == 0);
    pill (RC (80, 26, { 905, 1178 }), "DUAL", st == 1);
    pill (RC (96, 26, { 905, 1222 }), "WET SOLO", proc.prm.wetSolo->load() > 0.5f);     // départ d'effet : son sec retiré
    const int rr = (int) proc.prm.rateRange->load();
    pill (RC (80, 26, { 1120, 1046 }), "NORMAL", rr == 0);
    pill (RC (66, 26, { 1080, 1078 }), "SLOW", rr == 1);
    pill (RC (66, 26, { 1160, 1078 }), "FAST", rr == 2);
    // formes d'onde du LFO
    const int wv = (int) proc.prm.lfoWave->load();
    for (int kk = 0; kk < 6; ++kk)
    {
        const auto r = RC (36, 24, { 1300.0f + 44.0f * (float) kk, 1046 });
        g.setColour (kk == wv ? col::pillOn : col::pill); g.fillRoundedRectangle (r, 5 * LS);
        Path pth;
        for (int j = 0; j <= 24; ++j)
        {
            const float u = (float) j / 24.0f;
            float v;
            switch (kk)
            {
                case 0: v = std::sin (u * MathConstants<float>::twoPi); break;
                case 1: v = 1.0f - 4.0f * std::abs (u - 0.5f); break;
                case 2: v = 1.0f - 2.0f * u; break;
                case 3: v = 2.0f * u - 1.0f; break;
                case 4: v = u < 0.5f ? 1.0f : -1.0f; break;
                default: { static const float rv[5] = { 0.2f, -0.7f, 0.9f, -0.3f, 0.5f }; v = rv[jmin (4, (int) (u * 5.0f))]; break; }
            }
            const Point<float> pt (r.getCentreX() + (-12.0f + 24.0f * u) * LS, r.getCentreY() - 6.0f * v * LS);
            if (j == 0) pth.startNewSubPath (pt); else pth.lineTo (pt);
        }
        g.setColour (Colours::white.withAlpha (kk == wv ? 1.0f : 0.75f));
        g.strokePath (pth, PathStrokeType (1.4f * LS));
    }
    // arcs de valeur des potards noirs
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const auto& kp = knobPos[i];
        if (! kp.lower) continue;
        const float v = knobs[i]->value01();
        const float rad = (kp.r + 7.0f) * LS;
        const Point<float> c (v2::LX (kp.x), v2::LY (kp.y));
        Path bg; bg.addCentredArc (c.x, c.y, rad, rad, 0, degreesToRadians (-135.0f), degreesToRadians (135.0f), true);
        g.setColour (Colour (0xff404444)); g.strokePath (bg, PathStrokeType (3.0f * LS, PathStrokeType::curved, PathStrokeType::rounded));
        const bool bip = String (kp.id) == "speed" || String (kp.id) == "master";
        const float a0 = bip ? (String (kp.id) == "master" ? -135.0f + 270.0f * (24.0f / 36.0f) : 0.0f) : -135.0f;
        const float a1 = -135.0f + 270.0f * v;
        if (std::abs (a1 - a0) > 0.5f)
        {
            Path fg; fg.addCentredArc (c.x, c.y, rad, rad, 0, degreesToRadians (jmin (a0, a1)), degreesToRadians (jmax (a0, a1)), true);
            g.setColour (col::green); g.strokePath (fg, PathStrokeType (3.0f * LS, PathStrokeType::curved, PathStrokeType::rounded));
        }
    }
}

//==============================================================================
//  Souris
//==============================================================================
void SpaceSonarEditor::beginUndo() { undoBefore = proc.snapshot(); undoOpen = true; }
void SpaceSonarEditor::endUndo()
{
    if (! undoOpen) return;
    undoOpen = false;
    if (proc.snapshot() != undoBefore) proc.pushUndo (undoBefore);
}

void SpaceSonarEditor::setParamUndoable (const char* id, float realValue)
{
    if (undoOpen) { proc.setParam (id, realValue); repaint(); return; }      // geste en cours : un seul point d'annulation
    const auto before = proc.snapshot();
    proc.setParam (id, realValue);
    if (proc.snapshot() != before) proc.pushUndo (before);
    repaint();
}

void SpaceSonarEditor::mouseMove (const MouseEvent& e)
{
    if (e.eventComponent != this) return;
    const auto p = e.position / k();
    const auto& s = geo::presetScreen;
    int z = 0;
    if (s.withWidth (70).contains (p)) z = 1;
    else if (s.withTrimmedLeft (s.getWidth() - 70).contains (p)) z = 2;
    if (z != hoverZone) { hoverZone = z; askRepaint (s); }
}

void SpaceSonarEditor::mouseUp (const MouseEvent&) { endUndo(); }

void SpaceSonarEditor::mouseDown (const MouseEvent& e)
{
    if (e.eventComponent != this)                      // geste sur une commande : point d'annulation
    {
        if (! e.mods.isPopupMenu()) beginUndo();
        return;
    }
    const auto p = e.position / k();
    const bool rc = e.mods.isPopupMenu();
    using v2::LS;
    auto RC = [] (float w, float h, Point<float> c) { return Rectangle<float> (w * LS, h * LS).withCentre ({ v2::LX (c.x), v2::LY (c.y) }); };

    // panneau du dessous : zones liées à un paramètre (clic droit = MIDI Learn)
    if (stacked && p.y > v2::kFH)
    {
        struct Zone { Rectangle<float> r; const char* id; float v; };
        const Zone zones[] = { { RC (110, 26, { 905, 1046 }), "sync", -1 }, { RC (80, 26, { 905, 1146 }), "stereo", 0 }, { RC (80, 26, { 905, 1178 }), "stereo", 1 }, { RC (96, 26, { 905, 1222 }), "wetSolo", -2 },
                               { RC (80, 26, { 1120, 1046 }), "rateRange", 0 }, { RC (66, 26, { 1080, 1078 }), "rateRange", 1 }, { RC (66, 26, { 1160, 1078 }), "rateRange", 2 },
                               { RC (38, 26, { 1300, 1046 }), "lfoWave", 0 }, { RC (38, 26, { 1344, 1046 }), "lfoWave", 1 }, { RC (38, 26, { 1388, 1046 }), "lfoWave", 2 },
                               { RC (38, 26, { 1432, 1046 }), "lfoWave", 3 }, { RC (38, 26, { 1476, 1046 }), "lfoWave", 4 }, { RC (38, 26, { 1520, 1046 }), "lfoWave", 5 } };
        for (const auto& z : zones)
            if (z.r.contains (p))
            {
                if (rc) { showParamMenu (z.id); return; }
                beginUndo();
                if (z.v == -2) proc.setParam (z.id, proc.prm.wetSolo->load() > 0.5f ? 0.0f : 1.0f);
                else proc.setParam (z.id, z.v >= 0 ? z.v : (proc.prm.sync->load() > 0.5f ? 0.0f : 1.0f));
                return;
            }
        if (rc) showContextMenu();
        return;
    }

    // écran PRESETS : flèches aux bords, menu au milieu
    const auto& s = geo::presetScreen;
    if (s.contains (p))
    {
        if (rc) { showPresetMenu(); return; }
        if (statusAlpha > 0.05f) { statusTime = -10.0; return; }
        beginUndo();
        if (s.withWidth (70).contains (p)) prevNextPreset (-1);
        else if (s.withTrimmedLeft (s.getWidth() - 70).contains (p)) prevNextPreset (1);
        else { undoOpen = false; showPresetMenu(); }
        return;
    }
    if (rc) showContextMenu();
}

//==============================================================================
//  Presets
//==============================================================================
void SpaceSonarEditor::prevNextPreset (int dir)
{
    const int n = (int) SpaceSonarProcessor::factoryPresets().size();
    const int cur = proc.currentPreset.load();
    proc.loadFactoryPreset (((cur < 0 ? 0 : cur) + dir + n) % n);
    proc.updateHostDisplay (AudioProcessor::ChangeDetails().withProgramChanged (true));
    repaint();
}

void SpaceSonarEditor::askUserPresetName (int slot)
{
    nameDialog = std::make_unique<AlertWindow> ("Save user preset " + String (slot), "Preset name:", MessageBoxIconType::NoIcon, this);
    nameDialog->addTextEditor ("name", proc.presetName.isNotEmpty() ? proc.presetName : "User " + String (slot));
    nameDialog->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    nameDialog->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    nameDialog->enterModalState (true, ModalCallbackFunction::create ([this, slot] (int r)
    {
        if (r == 1 && nameDialog != nullptr)
        {
            auto n = nameDialog->getTextEditorContents ("name").trim();
            if (n.isEmpty()) n = "User " + String (slot);
            proc.saveUserPreset (slot, n);
            showStatus ("SAVED  " + n);
            repaint();
        }
        nameDialog.reset();
    }), false);
}

void SpaceSonarEditor::showPresetMenu()
{
    PopupMenu m;
    m.setLookAndFeel (&menuLnf);
    NineHandsMenu::addHeader (m, menuLnf.f, NineHandsMenu::icoPreset, col::accent, "Presets", proc.presetName);
    m.addSectionHeader ("Factory presets");
    const auto& fp = SpaceSonarProcessor::factoryPresets();
    for (int i = 0; i < (int) fp.size(); ++i)
        m.addItem (100 + i, String (i + 1) + ". " + fp[(size_t) i].name, true, proc.currentPreset.load() == i && ! proc.presetDirty.load());
    m.addSeparator();
    PopupMenu load, save;
    for (int s = 1; s <= 9; ++s)
    {
        const auto n = proc.userPresetName (s);
        load.addItem (200 + s, "User " + String (s) + (n.isNotEmpty() ? " : " + n : String ("  (empty)")), n.isNotEmpty());
        save.addItem (300 + s, "User " + String (s) + (n.isNotEmpty() ? " : " + n + "  (overwrite)" : String()));
    }
    m.addSubMenu ("Load user preset", load);
    m.addSubMenu ("Save user preset", save);
    const auto area = Rectangle<float> (1478, 152, 644, 59).transformedBy (AffineTransform::scale (k())).getSmallestIntegerContainer();
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (area)),
        [safe = Component::SafePointer<SpaceSonarEditor> (this)] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto& pr = safe->proc;
            const auto before = pr.snapshot();
            if (r >= 100 && r < 200) { pr.loadFactoryPreset (r - 100); pr.updateHostDisplay (AudioProcessor::ChangeDetails().withProgramChanged (true)); }
            else if (r > 200 && r < 300) pr.loadUserPreset (r - 200);
            else if (r > 300 && r < 400) { safe->askUserPresetName (r - 300); return; }
            if (pr.snapshot() != before) pr.pushUndo (before);
            safe->repaint();
        });
}

//==============================================================================
//  Menus clic droit (design d'Octopus), toujours ouverts à l'endroit du clic
//==============================================================================
static String learnName (RangedAudioParameter* p) { return p != nullptr ? p->getName (40) : String(); }

PopupMenu SpaceSonarEditor::buildContextMenu (const String& paramId)
{
    using namespace NineHandsMenu;
    PopupMenu menu;
    menu.setLookAndFeel (&menuLnf);
    auto ccText = [this] (int pi) { const int cc = proc.ccForParam (pi); return cc >= 0 ? "CC " + String (cc) : String ("not assigned"); };
    const int lt = proc.learnParam.load();
    auto& params = proc.getParameters();

    if (paramId.isNotEmpty())
    {
        // menu d'une commande (tronc commun) : en-tête, MIDI Learn, Clear MIDI, Cancel MIDI learn
        const int pi = proc.paramIndexOf (paramId);
        auto* rp = dynamic_cast<RangedAudioParameter*> (params[pi]);
        const String name = learnName (rp);
        const bool sw = dynamic_cast<AudioParameterBool*> (rp) != nullptr || dynamic_cast<AudioParameterChoice*> (rp) != nullptr;
        addHeader (menu, menuLnf.f, sw ? icoSwitch : icoKnob, col::accent, name, "MIDI: " + ccText (pi));
        menu.addItem (1000 + pi, "MIDI Learn: " + name, true, lt == pi);
        menu.addItem (1100 + pi, "Clear MIDI: " + name, proc.ccForParam (pi) >= 0);
        menu.addItem (1200, "Cancel MIDI learn", lt >= 0);
        return menu;
    }

    addHeader (menu, menuLnf.f, icoPedal, col::accent, "Space Sonar 209", "Tape echo & spring reverb  v" + String (JucePlugin_VersionString));
    PopupMenu factory;
    const auto& fp = SpaceSonarProcessor::factoryPresets();
    for (int i = 0; i < (int) fp.size(); ++i)
        addItem (factory, 100 + i, String (i + 1) + ". " + fp[(size_t) i].name, icoDot, true, proc.currentPreset.load() == i && ! proc.presetDirty.load());
    menu.addSubMenu ("Factory presets", factory);
    PopupMenu load, save;
    for (int s = 1; s <= 9; ++s)
    {
        const auto n = proc.userPresetName (s);
        load.addItem (200 + s, "User " + String (s) + (n.isNotEmpty() ? " : " + n : String ("  (empty)")), n.isNotEmpty());
        save.addItem (300 + s, "User " + String (s) + (n.isNotEmpty() ? " : " + n + "  (overwrite)" : String()));
    }
    menu.addSubMenu ("Load user preset", load);
    menu.addSubMenu ("Save user preset", save);
    menu.addSeparator();
    menu.addItem (601, "Undo", ! proc.undoStack.empty());
    menu.addItem (602, "Redo", ! proc.redoStack.empty());
    menu.addItem (603, "Show Tape Panel (STACK)", true, stacked);
    menu.addSeparator();

    PopupMenu settings;
    settings.addSectionHeader ("Input");
    static const char* inN[3] = { "Mic", "P.A.", "Instrument" };
    for (int i = 0; i < 3; ++i) settings.addItem (510 + i, String ("Input: ") + inN[i], true, (int) proc.prm.inputSel->load() == i);
    settings.addSectionHeader ("Tape");
    settings.addItem (501, "Tempo Sync (Repeat Rate In Note Values)", true, proc.prm.sync->load() > 0.5f);
    static const char* rrN[3] = { "Normal", "Slow (x 2)", "Fast (x 0.5)" };
    for (int i = 0; i < 3; ++i) settings.addItem (520 + i, String ("Rate Range: ") + rrN[i], true, (int) proc.prm.rateRange->load() == i);
    settings.addSectionHeader ("Output");
    settings.addItem (530, "Stereo Mode: Single (Mono, Original)", true, (int) proc.prm.stereo->load() == 0);
    settings.addItem (531, "Stereo Mode: Dual (Left / Right)", true, (int) proc.prm.stereo->load() == 1);
    settings.addItem (502, "Echo Cancel", true, proc.prm.echoCancel->load() > 0.5f);
    settings.addItem (503, "Wet Solo (Effect Only, For Sends)", true, proc.prm.wetSolo->load() > 0.5f);
    menu.addSubMenu ("Settings", settings);
    menu.addSeparator();

    PopupMenu midi;
    midi.addSectionHeader ("MIDI Learn");
    for (int pi = 0; pi < params.size(); ++pi)
    {
        auto* rp = dynamic_cast<RangedAudioParameter*> (params[pi]);
        const bool sw = dynamic_cast<AudioParameterBool*> (rp) != nullptr || dynamic_cast<AudioParameterChoice*> (rp) != nullptr;
        addItem (midi, 1000 + pi, "Learn: " + learnName (rp) + " (" + ccText (pi) + ")", sw ? icoSwitch : icoMidi, true, lt == pi);
    }
    midi.addSeparator();
    midi.addItem (1200, "Cancel MIDI learn", lt >= 0);
    midi.addItem (1201, "Clear all MIDI assignments");
    midi.addSeparator();
    NineHandsWindow::addProgramChangeInfo (midi);
    menu.addSubMenu ("MIDI", midi);
    menu.addSeparator();

    const char* names[numSizes] = { "60 %", "75 %", "100 %" };
    const int heights[numSizes] = { heightFor (sizeWidth (0)), heightFor (sizeWidth (1)), heightFor (sizeWidth (2)) };
    menu.addSubMenu ("Plugin size", NineHandsWindow::sizeMenu (JucePlugin_Name, numSizes, names, heights, getHeight()));
    menu.addSubMenu ("Glow intensity", NineHandsWindow::glowMenu (roundToInt (glow * 100.0f)));
    return menu;
}

void SpaceSonarEditor::showParamMenu (const String& paramId) { auto m = buildContextMenu (paramId); m.showMenuAsync (PopupMenu::Options().withMousePosition(),
    [safe = Component::SafePointer<SpaceSonarEditor> (this)] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& pr = safe->proc;
        if (r >= 1000 && r < 1100) pr.learnParam = (pr.learnParam.load() == r - 1000) ? -1 : r - 1000;
        else if (r >= 1100 && r < 1200) { pr.clearMidiFor (r - 1100); safe->showStatus (learnName (dynamic_cast<RangedAudioParameter*> (pr.getParameters()[r - 1100])).toUpperCase() + "  MIDI CLEARED"); }
        else if (r == 1200) pr.learnParam = -1;
    }); }

void SpaceSonarEditor::showContextMenu()
{
    auto menu = buildContextMenu();
    menu.showMenuAsync (PopupMenu::Options().withMousePosition(),
        [safe = Component::SafePointer<SpaceSonarEditor> (this)] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto& ed = *safe;
            auto& pr = ed.proc;
            int inst = pr.uiSizeIdx.load();
            const int sz = NineHandsWindow::handleSize (r, JucePlugin_Name, numSizes, inst);
            if (sz >= 0) { pr.uiSizeIdx = inst; ed.setWindowWidth (sizeWidth (sz)); return; }
            if (const int pc = NineHandsWindow::handleGlow (r, JucePlugin_Name)) { ed.glow = (float) pc / 100.0f; ed.showStatus ("GLOW  " + String (pc) + " %"); ed.repaint(); return; }
            const auto before = pr.snapshot();
            if (r >= 100 && r < 200) { pr.loadFactoryPreset (r - 100); pr.updateHostDisplay (AudioProcessor::ChangeDetails().withProgramChanged (true)); }
            else if (r > 200 && r < 300) pr.loadUserPreset (r - 200);
            else if (r > 300 && r < 400) { ed.askUserPresetName (r - 300); return; }
            else if (r == 501) pr.setParam ("sync", pr.prm.sync->load() > 0.5f ? 0.0f : 1.0f);
            else if (r == 502) pr.setParam ("echoCancel", pr.prm.echoCancel->load() > 0.5f ? 0.0f : 1.0f);
            else if (r == 503) pr.setParam ("wetSolo", pr.prm.wetSolo->load() > 0.5f ? 0.0f : 1.0f);
            else if (r >= 510 && r < 513) pr.setParam ("inputSel", (float) (r - 510));
            else if (r >= 520 && r < 523) pr.setParam ("rateRange", (float) (r - 520));
            else if (r == 530 || r == 531) pr.setParam ("stereo", (float) (r - 530));
            else if (r >= 1000 && r < 1100) pr.learnParam = (pr.learnParam.load() == r - 1000) ? -1 : r - 1000;
            else if (r == 1200) pr.learnParam = -1;
            else if (r == 601) { if (pr.undo()) ed.showStatus ("UNDO"); ed.repaint(); return; }
            else if (r == 602) { if (pr.redo()) ed.showStatus ("REDO"); ed.repaint(); return; }
            else if (r == 603) { ed.setStacked (! ed.isStacked()); return; }
            else if (r == 1201) { pr.learnParam = -1; for (auto& x : pr.ccMap) x = -1; ed.showStatus ("ALL MIDI CLEARED"); }
            if (pr.snapshot() != before) pr.pushUndo (before);
            ed.repaint();
        });
}

void SpaceSonarEditor::showStatus (const String& s)
{
    // la ligne d'etat remplace le nom tout de suite, sans fondu croise, et chaque nouvelle valeur est redessinee
    const bool changed = s != status || statusAlpha < 1.0f || nameAlpha > 0.0f;
    status = s; statusTime = nowMs();
    statusAlpha = 1.0f; nameAlpha = 0.0f;
    if (changed) askRepaint (geo::presetScreen.expanded (4));
}

//==============================================================================
//  Ligne d'état
//==============================================================================
String SpaceSonarEditor::statusFor (RangedAudioParameter* rp, float v01) const
{
    const String id = rp->paramID;
    const float v = rp->convertFrom0to1 (v01);
    String txt = rp->getName (40).toUpperCase() + "  ";
    if (id == "power") return v > 0.5f ? "SPACE SONAR 209 ON" : "BYPASSED";
    if (dynamic_cast<AudioParameterBool*> (rp) != nullptr) return txt + (v > 0.5f ? "ON" : "OFF");
    if (id == "mode")
    {
        const int m = (int) std::lround (v);
        const auto& M = ss::mode (m);
        if (! M.echo) return "MODE  REVERB ONLY";
        String h; for (int i = 0; i < 3; ++i) if (M.h[i]) h << (h.isEmpty() ? "" : "+") << (i + 1);
        return "MODE " + String (m + 1) + dot + "HEAD " + h + (M.reverb ? " + REVERB" : "");
    }
    if (id == "repeatRate" || id == "rateRange" || id == "speed" || id == "sync")
    {
        auto pr = proc.currentParams();
        const double d1 = ss::head1Seconds (pr) * 1000.0;
        const int lead = ss::leadingHead (pr.mode);
        String t = id == "rateRange" ? "RATE RANGE  " + rp->getCurrentValueAsText().toUpperCase() : id == "speed" ? "SPEED  " + rp->getCurrentValueAsText()
                 : id == "sync" ? String ("TEMPO SYNC  ") + (pr.sync ? "ON" : "OFF") : "REPEAT RATE  " + String (v, 1);
        const double dl = d1 * ss::headRatio (lead - 1);
        if (pr.sync) return t + dot + ss::noteName (ss::noteIndexFromKnob (pr.repeatRate)) + "  " + String ((int) std::lround (dl)) + " ms";
        return t + dot + "HEAD " + String (lead) + "  " + String ((int) std::lround (dl)) + " ms";
    }
    return txt + rp->getCurrentValueAsText().toUpperCase();
}

//==============================================================================
//  30 Hz
//==============================================================================
void SpaceSonarEditor::timerCallback()
{
    const double t = nowMs();
    if ((void*) getPeer() != lastPeer || t - lastRendererCheck > 1000.0) { useSoftwareRenderer(); hostLock.track (*this); }
    // chien de garde : une demande de redessin non servie depuis 1,5 s -> moteur logiciel réappliqué, tout redessiné
    if (repaintAskedMs > 0.0 && t - repaintAskedMs > 1500.0 && isShowing()) { lastPeer = nullptr; useSoftwareRenderer(); repaint(); repaintAskedMs = 0.0; }

    if (++scaleTick >= 8)
    {
        scaleTick = 0;
        const float phys = jlimit (1.0f, 4.0f, (float) Component::getApproximateScaleFactorForComponent (this));
        if (std::abs (phys - cacheScale) > 0.01f && resizeSettle == 0) resizeSettle = 1;
    }
    if (resizeSettle > 0 && --resizeSettle == 0) rebuildCache();

    if (t - glowCheck > 3000.0)
    {
        glowCheck = t;
        const float gl = (float) NineHandsGlow::percent (JucePlugin_Name) / 100.0f;
        if (std::abs (gl - glow) > 0.001f) { glow = gl; repaint(); }
    }

    // changement de preset (flèches, menu, A / B, MIDI) : les réglages chargés ne sont pas des réglages de l'utilisateur ;
    // pas de ligne d'état, pas d'étoile « modifié » : le nom du nouveau preset s'affiche tout de suite, une seule fois
    auto& params = proc.getParameters();
    if (const int ps = proc.presetSerial.load(); ps != lastPresetSerial)
    {
        lastPresetSerial = ps;
        for (int i = 0; i < params.size() && i < (int) lastVals.size(); ++i) lastVals[(size_t) i] = params[i]->getValue();
        if (t - statusTime > 150.0) { statusTime = -10.0; statusAlpha = 0.0f; nameAlpha = 1.0f; }   // (sauf message voulu : « SETTINGS A / B »)
        repaint();
    }
    // réglages qui changent (souris, automation, MIDI) -> ligne d'état + redessin
    bool full = false;
    for (int i = 0; i < params.size() && i < (int) lastVals.size(); ++i)
    {
        const float v = params[i]->getValue();
        if (std::abs (v - lastVals[(size_t) i]) <= 1.0e-5f) continue;
        lastVals[(size_t) i] = v;
        auto* rp = dynamic_cast<RangedAudioParameter*> (params[i]);
        if (rp == nullptr) continue;
        showStatus (statusFor (rp, v));
        if (rp->paramID != "power" && rp->paramID != "echoCancel") proc.presetDirty = true;
        bool isKnob = false;
        for (size_t kk = 0; kk < knobPos.size(); ++kk)
            if (rp->paramID == knobPos[kk].id)
            {
                isKnob = true;
                if (knobPos[kk].lower && stacked)
                    askRepaint (Rectangle<float> ((knobPos[kk].r * 2 + 22) * v2::LS, (knobPos[kk].r * 2 + 22) * v2::LS).withCentre ({ v2::LX (knobPos[kk].x), v2::LY (knobPos[kk].y) }));
                if (stacked && (String (knobPos[kk].id) == "mode" || String (knobPos[kk].id) == "repeatRate" || String (knobPos[kk].id) == "speed"))
                    askRepaint ({ 0, v2::kFH, v2::kW * 0.5f, v2::kLH });
            }
        if (! isKnob) full = true;
    }
    if (full) { if (repaintAskedMs <= 0.0) repaintAskedMs = t; repaint(); }

    // MIDI Learn
    const int lp = proc.learnParam.load();
    if (lp >= 0) showStatus ("MIDI LEARN" + dot + learnName (dynamic_cast<RangedAudioParameter*> (params[lp])));
    const int ll = proc.lastLearnedCc.exchange (-1);
    if (ll >= 0)
    {
        const int pi = proc.ccMap[ll].load();
        if (pi >= 0) showStatus ("CC " + String (ll) + dot + learnName (dynamic_cast<RangedAudioParameter*> (params[pi])));
    }

    // ligne d'état : ~2,5 s après le dernier mouvement, puis fondu vers la barre de presets
    //   (pas de fondu croise : la ligne d'etat s'efface, puis le nom du preset revient)
    {
        float ns = statusAlpha, nn = nameAlpha;
        if (t - statusTime < 2500.0) { ns = 1.0f; nn = 0.0f; }
        else if (ns > 0.0f)          ns = jmax (0.0f, ns - 0.11f);
        else                         nn = jmin (1.0f, nn + 0.2f);
        if (std::abs (ns - statusAlpha) > 0.001f || std::abs (nn - nameAlpha) > 0.001f)
        { statusAlpha = ns; nameAlpha = nn; askRepaint (geo::presetScreen.expanded (4)); }
    }

    // VU (aiguille), LED, vumètres
    const bool on = proc.prm.power->load() > 0.5f;
    const float pl = on ? jmin (1.0f, powerLevel + 0.45f) : jmax (0.0f, powerLevel - 0.28f);
    if (std::abs (pl - powerLevel) > 0.001f) { powerLevel = pl; askRepaint (Rectangle<float> (140, 140).withCentre (geo::ledPower)); }
    {
        const float lvl = proc.vu.load();
        const float db = 20.0f * std::log10 (jmax (1.0e-5f, lvl / 0.9f)) + 18.0f;         // 0 VU = -18 dBFS
        const float ang = on ? v2::vuAngle (db) : -29.7f;
        const float shown = vuAngle + (ang - vuAngle) * 0.35f;
        if (std::abs (shown - vuAngle) > 0.03f) { vuAngle = shown; askRepaint ({ 405, 355, 432, 300 }); }
    }
    // niveaux lus depuis le dernier tic : -1 = aucun bloc audio recu (REAPER envoie l'audio par paquets) ;
    // on garde alors l'affichage tel quel au lieu de le faire retomber puis remonter (scintillement des vu-metres)
    float pkIn[2], pkOut[2];
    for (int c = 0; c < 2; ++c) { pkIn[c] = proc.inPeak[c].exchange (-1.0f); pkOut[c] = proc.outPeak[c].exchange (-1.0f); }
    const float pkHit = proc.peak.exchange (-1.0f);
    const bool fresh = pkIn[0] >= 0.0f || pkIn[1] >= 0.0f || pkOut[0] >= 0.0f || pkOut[1] >= 0.0f || pkHit >= 0.0f;
    meterIdle = fresh ? 0 : meterIdle + 1;
    const bool hold = ! fresh && meterIdle < 5;                       // < ~165 ms sans audio : on attend le paquet suivant
    if (! hold)
    {
        const float pk = jmax (0.0f, pkHit);
        const float tgt = jlimit (0.0f, 1.0f, (pk - 0.79f) / 0.13f);                     // -2 dBFS : allumée, -1 dBFS et plus : à fond
        const float np = tgt >= peakLevel ? tgt : jmax (0.0f, peakLevel - 0.12f);   // immobile une fois arrive
        if (std::abs (np - peakLevel) > 0.001f) { peakLevel = np; askRepaint (Rectangle<float> (140, 140).withCentre (geo::ledPeak)); }
    }
    bool meters = false;
    for (int c = 0; c < 2 && ! hold; ++c)
    {
        const float pi = jmax (0.0f, pkIn[c]), po = jmax (0.0f, pkOut[c]);
        if (pi > 0.944f) { clipIn[c] = t; meters = true; }            // > -0,5 dBFS : voyant de crête ~1,2 s
        if (po > 0.944f) { clipOut[c] = t; meters = true; }
        const float di = 20.0f * std::log10 (jmax (1.0e-6f, pi));
        const float dO = 20.0f * std::log10 (jmax (1.0e-6f, po));
        const float ni = jmax (di, meterIn[c] - 1.6f), no = jmax (dO, meterOut[c] - 1.6f);
        if (std::abs (ni - meterIn[c]) > 0.05f || std::abs (no - meterOut[c]) > 0.05f) meters = true;
        meterIn[c] = jmax (-90.0f, ni); meterOut[c] = jmax (-90.0f, no);
    }
    for (int c = 0; c < 2; ++c) if ((t - clipIn[c] > 1200.0 && t - clipIn[c] < 1300.0) || (t - clipOut[c] > 1200.0 && t - clipOut[c] < 1300.0)) meters = true;
    if (meters) askRepaint ({ 930, 355, 160, 245 });
}
