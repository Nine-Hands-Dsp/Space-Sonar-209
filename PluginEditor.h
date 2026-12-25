#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "NHKnob.h"
#include "NineHandsWindow.h"

// Space Sonar 209 v2 : design 3600 x 1440 (paquet SpaceSonar209_JUCE_Assets), 1 unité = 1 px de la maquette.
// Façade : y 0 - 1440. Panneau du dessous (STACK) : y 1440 - 2520 (3600 x 1080), même contenu que le panneau étendu
// de la v1, à l'échelle 2,25 : X = 2,25 x, Y = 1440 + 33 + 2,25 (y - 946) (coordonnées v1).
namespace v2
{
    constexpr float kW = 3600.0f, kFH = 1440.0f, kLH = 1080.0f;
    inline float LX (float x) { return x * 2.25f; }
    inline float LY (float y) { return kFH + 33.0f + (y - 946.0f) * 2.25f; }
    constexpr float LS = 2.25f;                                    // tailles (texte, traits, rayons) du panneau du dessous

    // VU à aiguille : pivot (621, 780), 0° = vertical, sens horaire ; repos -29,7°.
    // dB -> angle mesurés sur le fond depuis le pivot : séparations des blocs (-10 à -1), limite vert / rouge (0),
    // début (-15) et fin (+3) de l'échelle.
    inline float vuAngle (float db)
    {
        static const float d[8] = { -15, -10, -7, -5, -3, -1, 0, 3 };
        static const float a[8] = { -25.75f, -20.95f, -15.1f, -8.1f, -2.25f, 1.4f, 11.3f, 27.5f };
        if (db <= d[0]) return juce::jmax (-29.7f, a[0] - 3.95f * juce::jlimit (0.0f, 1.0f, (d[0] - db) / 10.0f));
        for (int i = 1; i < 8; ++i) if (db <= d[i]) return a[i - 1] + (a[i] - a[i - 1]) * (db - d[i - 1]) / (d[i] - d[i - 1]);
        return juce::jmin (29.7f, a[7] + (db - 3.0f) * 1.5f);
    }
}

class SpaceSonarEditor;

namespace ssui
{
    using namespace juce;

    // tailles de la fenêtre (largeur) ; hauteur = largeur x 0,4 (façade) ou x 0,7 (avec le panneau STACK)
    constexpr int kW = 1080;                     // « 60 % » = taille minimale
    constexpr int kMaxW = 2700;                  // 150 %
    constexpr int numSizes = 3;
    inline int sizeWidth (int i) { static const int w[numSizes] = { kW, 1350, 1800 }; return w[jlimit (0, numSizes - 1, i)]; }

    //------------------------------------------------------------------ interrupteur rectangulaire (sprites du paquet)
    class RectSwitch : public Component
    {
    public:
        // rect : rectangle exact du manifeste (unités) ; images : une par position (gauche -> droite)
        RectSwitch (SpaceSonarEditor& e, Rectangle<float> rect, std::vector<Image> images,
                    std::function<int()> getPos, std::function<void (int)> setPos, String paramId);
        void paint (Graphics&) override;
        void mouseDown (const MouseEvent&) override;
        void mouseDrag (const MouseEvent&) override;
        void mouseWheelMove (const MouseEvent&, const MouseWheelDetails&) override;
        void place();
        void rescale (float phys);
        Rectangle<float> rect;
    private:
        SpaceSonarEditor& ed;
        std::vector<Image> imgs, shown;
        std::function<int()> get;
        std::function<void (int)> set;
        String pid;
        int last = -1;
        int posAt (float x) const;
    };

    //------------------------------------------------------------------ inverseur à levier ON / OFF (sprites du paquet)
    class LeverToggle : public Component
    {
    public:
        LeverToggle (SpaceSonarEditor& e, Point<float> centre, Image on, Point<float> onTopLeft, Image off, Point<float> offTopLeft,
                     std::function<bool()> getState, std::function<void (bool)> setState, String paramId);
        void paint (Graphics&) override;
        void mouseDown (const MouseEvent&) override;
        bool hitTest (int x, int y) override;
        void place();
        void rescale (float phys);
    private:
        SpaceSonarEditor& ed;
        Point<float> c;
        Image imOn, imOff, shOn, shOff;
        Rectangle<float> rOn, rOff, all;
        std::function<bool()> get;
        std::function<void (bool)> set;
        String pid;
        Rectangle<float> local (Rectangle<float> unitsRect) const;
    };
}

//==============================================================================
class SpaceSonarEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SpaceSonarEditor (SpaceSonarProcessor&);
    ~SpaceSonarEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;

    SpaceSonarProcessor& proc;
    NineHandsMenu::MenuLnf menuLnf;
    float k() const { return (float) getWidth() / v2::kW; }
    juce::Font font (int weight, float unitsHeight) const;

    void showStatus (const juce::String& s);
    void showParamMenu (const juce::String& paramId);
    juce::PopupMenu buildContextMenu (const juce::String& paramId = {});
    void showContextMenu();
    void showPresetMenu();
    void askRepaint (juce::Rectangle<float> unitsRect);
    void setParamUndoable (const char* id, float realValue);
    void beginUndo();
    void endUndo();
    void setStacked (bool s);
    bool isStacked() const { return stacked; }

private:
    friend int main (int, char**);                       // outil de captures (tools/render)
    void timerCallback() override;
    void setWindowWidth (int w);
    void applyLimits (int keepWidth = 0);
    int heightFor (int w) const { return juce::roundToInt ((double) w * (stacked ? 0.7 : 0.4)); }
    void useSoftwareRenderer();
    void rebuildCache();
    void prevNextPreset (int dir);
    void loadFactory (int index);
    void addFactoryItems (juce::PopupMenu&) const;
    void say (const juce::String&);
    juce::String statusFor (juce::RangedAudioParameter* p, float v01) const;
    void paintFront (juce::Graphics&);
    void paintDiagram (juce::Graphics&);
    void paintLower (juce::Graphics&);
    void drawLowerTexts (juce::Graphics&);

    // images
    juce::Image frontBg, lowerBg, cache;
    juce::Image ledOn, ledOff, vuGrad, peakOn, needle, needleShadow;
    struct Glass { juce::Image dark, light; juce::Point<float> at; };
    std::vector<Glass> glass;
    float cacheScale = 0.0f;
    juce::Typeface::Ptr reg, med, bold, light;

    // commandes
    std::vector<std::unique_ptr<nh::Knob>> knobs;
    struct KnobPos { const char* id; float x, y, r; bool lower; };
    std::vector<KnobPos> knobPos;
    std::vector<std::unique_ptr<ssui::RectSwitch>> switches;
    std::unique_ptr<ssui::LeverToggle> stackToggle, powerToggle;

    NineHandsWindow::HostLock hostLock;
    NineHandsWindow::SizeKeeper sizeKeeper;
    NineHandsPresets::Menus userPresets { proc.presets, *this, [this] (const juce::String& s) { say (s); } };
    void* lastPeer = nullptr;
    double lastRendererCheck = 0, repaintAskedMs = 0, lastPaintMs = 0;
    int resizeSettle = 2, scaleTick = 0;
    bool stacked = false;

    // état affiché
    juce::String status;
    double statusTime = -1.0e9;
    bool statusOn = false;
    juce::String presetText;           // nom du preset affiché
    int lastPresetSerial = 0;
    float glow = 1.0f;
    double glowCheck = 0;
    float vuAngle = -29.7f, peakLevel = 0.0f, powerLevel = 1.0f;
    float meterIn[2] { -90, -90 }, meterOut[2] { -90, -90 };
    double clipIn[2] { 0, 0 }, clipOut[2] { 0, 0 };
    int meterIdle = 0;
    int hoverZone = 0;
    std::vector<float> lastVals;
    std::vector<float> undoBefore;
    bool undoOpen = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpaceSonarEditor)
};
