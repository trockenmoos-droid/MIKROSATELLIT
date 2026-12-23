#pragma once
#include <unordered_map>
#include <string_view>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Params.h"
#include "Voice.h"

class MikroProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kVoices = 8;

    MikroProcessor();
    ~MikroProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MIKROSATELLIT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override { return juce::jmax (0, currentFactory); }
    void setCurrentProgram (int index) override { loadFactoryPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- presets ------------------------------------------------------------
    void loadFactoryPreset (int index);
    void randomizePatch();
    bool saveUserPreset (const juce::String& name, const juce::String& description);
    // For tests only: makes the per-instance mutation sequence reproducible.
    // The macro lets the test file build against 1.3.0 as well, for comparison.
#define MKS_HAS_TEST_SEED 1
    // Deliberately not part of the saved state.
    void setTestSeed (juce::int64 s);
    bool loadUserPreset (const juce::File& file);
    static juce::File getUserPresetFolder();
    juce::Array<juce::File> getUserPresetFiles() const;
    juce::String getPresetName() const { return presetName; }
    juce::String getPresetDescription() const { return presetDescription; }
    int getCurrentFactoryIndex() const { return currentFactory; }

    // ---- MIDI learn ------------------------------------------------------------
    void startMidiLearn (int paramIndex) { learnIndex.store (paramIndex); }
    void cancelMidiLearn() { learnIndex.store (-1); }
    int  getLearningParam() const { return learnIndex.load(); }
    int  getCcForParam (int paramIndex) const;
    void clearMidiForParam (int paramIndex);

    // ---- display snapshot (audio thread -> GUI) ---------------------------------
    struct Display
    {
        std::atomic<int> len { 0 }, refLen { 0 }, motifLen { 2 }, load { 0 }, activeVoices { 0 };
        std::atomic<bool> arrested { false };
        std::atomic<float> reporter { 0.0f };
        std::atomic<int> frameOffset { 0 };
        std::array<std::atomic<uint8_t>, Strand::kMax> base {}, orig {};
        std::array<std::atomic<float>, 256> wave {};
        std::atomic<int> serial { 0 };
    } display;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    std::atomic<int> presetSerial { 0 };   // bumps when a preset is loaded (GUI refresh)

private:
    void readParams();
    void handleMidi (const juce::MidiMessage& m);
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void allNotesOff (bool tails);
    Voice* findDisplayVoice();
    void updateDisplay (Voice* v);
    float nextLfo (int numSamples, int offset);
    void applyDefaults();

    EngineParams P;
    GlobalMods gm;
    std::array<Voice, kVoices> voices;
    int  lastVmode = -1;                   // to spot a voice-mode change
    bool chorusIdle = true, reverbIdle = true;   // so a tail cannot be parked and replayed
    juce::int64 instanceSeed = (juce::int64) juce::Random::getSystemRandom().nextInt64();
    std::unique_ptr<juce::dsp::FFT> fft;
    juce::uint32 stamp = 0;
    int lastNote = -1;
    bool sustain = false;
    std::array<int, 128> noteStack {}; int stackSize = 0;
    Strand lineage; int lineageMotif = -1, lineageRepeats = -1;

    // LFO
    float lfoPhase = 0, lfoHold = 0, lfoDriftA = 0, lfoDriftB = 0;
    juce::Random lfoRng;
    double hostBpm = 120.0, hostPpq = 0.0; bool hostPlaying = false;

    // FX
    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    juce::AudioBuffer<float> delayBuf; int delayWrite = 0; float delayTimeSm = 0.3f;
    juce::AudioBuffer<float> monoScratch;   // stereo work area when the host bus is mono
    float fbLpL = 0, fbLpR = 0;
    juce::SmoothedValue<float> masterGain;
    double sr = 44100.0;
    int displayCounter = 0;

    // MIDI learn
    std::array<std::atomic<int>, 128> ccMap;
    std::atomic<int> learnIndex { -1 };

    // Parameter handles. The id used to be taken as a juce::String, so every call
    // built one from the string literal and allocated: 96 allocations per
    // processBlock, all of them on the audio thread. The pointers are resolved
    // once after construction and looked up here without allocating.
    std::atomic<float>* rp (const char* id)
    {
        const auto it = rawPtrs.find (std::string_view (id));
        return it != rawPtrs.end() ? it->second : apvts.getRawParameterValue (id);
    }
    void cacheRawPointers();
    std::unordered_map<std::string_view, std::atomic<float>*> rawPtrs;

    juce::String presetName { "Reference Strand" }, presetDescription;
    int currentFactory = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MikroProcessor)
};
