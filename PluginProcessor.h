#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>
#include "SpaceDsp.h"
#include "NineHandsPresets.h"
#include "NineHandsSize.h"

//==============================================================================
// Space Sonar 209 (NINE HANDS | DSP) : écho à bande + réverbe à ressorts
//==============================================================================
class SpaceSonarProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    SpaceSonarProcessor();
    ~SpaceSonarProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { const int c = currentPreset.load(); return c >= 0 && c < (int) factoryPresets().size() ? c : 0; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //------------------------------------------------------------------ paramètres
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    struct P
    {
        std::atomic<float> *power, *inputSel, *micVol, *paVol, *instVol, *echoOn, *echoCancel, *mode, *bass, *treble, *reverbVol,
                           *repeatRate, *intensity, *echoVol, *outLevel, *sync, *stereo, *rateRange, *speed, *lfoWave, *lfoRate,
                           *lfoShape, *lfoDepth, *condition, *wf, *motor, *lowCut, *highCut, *master, *wetSolo;
    } prm {};
    float paramValue (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float realValue);         // thread de messages uniquement
    ss::Params currentParams() const;                        // lecture des atomiques (tout thread)

    std::atomic<double> hostBpm { 120.0 };

    //------------------------------------------------------------------ mesures (thread audio -> interface, sans verrou)
    std::atomic<float> inPeak[2], outPeak[2], vu { 0.0f }, peak { 0.0f }, head1Ms { 120.0f }, lfoNow { 0.0f };

    //------------------------------------------------------------------ réglages de l'interface
    NineHandsSize::OwnSize ownSize;          // taille choisie pour cette fenêtre, enregistrée avec le projet
    std::atomic<bool> uiStack { false };     // panneau du dessous affiché (inverseur STACK)
    std::atomic<int> glowIdx { 2 };          // 25 / 50 / 75 / 100 %
    std::atomic<int> currentPreset { 0 };    // 0.. usine, NineHandsPresets::userIndex = preset du dossier
    std::atomic<bool> presetDirty { false };
    std::atomic<int> presetSerial { 0 };     // +1 a chaque chargement de preset (l'editeur n'affiche pas ces changements comme des reglages)

    //------------------------------------------------------------------ presets
    struct FactoryPreset { const char* name; std::vector<std::pair<const char*, float>> values; };
    static const std::vector<FactoryPreset>& factoryPresets();
    void loadFactoryPreset (int index);
    int  shownPreset() const { return presetDirty.load() ? NineHandsPresets::editedIndex : currentPreset.load(); }
    juce::String presetLine() const;         // nom dans l'écran PRESETS, suivi de « * » s'il a été modifié ; jamais vide
    juce::ValueTree savePresetTree() const;
    void loadPresetTree (const juce::ValueTree& t);
    void writePreset (juce::XmlElement&) const;
    void readPreset (const juce::XmlElement&);
    // presets du dossier choisi (NineHandsPresets.h)
    NineHandsPresets::Library presets { JucePlugin_Name, [this] (juce::XmlElement& x) { writePreset (x); }, [this] (const juce::XmlElement& x) { readPreset (x); },
        [this] { currentPreset = NineHandsPresets::userIndex; presetDirty = false; ++presetSerial; },
        [] (NineHandsPresets::Library& l)
        {
            const auto old = l.appData().getChildFile (JucePlugin_Name).getChildFile ("User Presets");      // anciens emplacements 1 à 9
            for (int n = 1; n <= 9; ++n)
                if (auto x = juce::XmlDocument::parse (old.getChildFile ("User " + juce::String (n) + ".xml")))
                {
                    const auto name = x->getStringAttribute ("presetName", "User " + juce::String (n));
                    x->removeAttribute ("presetName");
                    l.importPreset (name, *x);
                }
        } };

    //------------------------------------------------------------------ A / B, annuler / rétablir (thread de messages)
    int abSlot = 0;
    juce::ValueTree abState[2];
    void switchAB (int slot);
    std::vector<std::vector<float>> undoStack, redoStack;
    std::vector<float> snapshot() const;
    void restore (const std::vector<float>& v);
    void pushUndo (const std::vector<float>& before);
    bool undo();
    bool redo();

    //------------------------------------------------------------------ MIDI Learn (aucun CC par défaut)
    static constexpr int kMaxParams = 64;
    std::atomic<int> learnParam { -1 };
    std::atomic<int> ccMap[128];
    std::atomic<int> lastLearnedCc { -1 };
    int  paramIndexOf (const juce::String& id) const;
    int  ccForParam (int paramIndex) const;
    void clearMidiFor (int paramIndex);

private:
    void timerCallback() override;          // file MIDI -> setValueNotifyingHost (thread de messages)
    std::atomic<float> pendingValue[kMaxParams];
    std::atomic<bool>  pendingSet[kMaxParams];
    std::atomic<int>   ccMin[128], ccMax[128];
    std::atomic<int>   pendingProgram { -1 };      // Program Change -> preset usine (appliqué par le timer)

    ss::Engine engine;
    juce::AudioBuffer<float> wet;
    double sr = 48000.0;
    int maxBlock = 512;
    double powerSm = 1.0;
    bool wasOn = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpaceSonarProcessor)
};
