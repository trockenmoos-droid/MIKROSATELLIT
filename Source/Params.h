#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// -----------------------------------------------------------------------------
//  MIKROSATELLIT — parameter definitions
//  Every parameter ID lives here so DSP, GUI and presets share one vocabulary.
// -----------------------------------------------------------------------------
namespace PID
{
    // STRAND (tone source)
    inline constexpr const char* motif     = "motif";
    inline constexpr const char* repeats   = "repeats";
    inline constexpr const char* focus     = "focus";
    inline constexpr const char* contrast  = "contrast";
    inline constexpr const char* tune      = "tune";
    inline constexpr const char* fine      = "fine";
    inline constexpr const char* sub       = "sub";
    inline constexpr const char* noise     = "noise";
    inline constexpr const char* spread    = "spread";
    // VARIATION
    inline constexpr const char* slip      = "slip";
    inline constexpr const char* mismatch  = "mismatch";
    inline constexpr const char* stress    = "stress";
    inline constexpr const char* fidelity  = "fidelity";
    inline constexpr const char* inherit   = "inherit";
    inline constexpr const char* hold      = "hold";
    // REPAIR
    inline constexpr const char* repair    = "repair";
    inline constexpr const char* checkpoint= "checkpoint";
    inline constexpr const char* arrest    = "arrest";
    inline constexpr const char* depth     = "depth";
    // REPORTER (frameshift reporter, after the EGFP constructs of the source papers)
    inline constexpr const char* repframe  = "repframe";
    inline constexpr const char* reprise   = "reprise";
    inline constexpr const char* repfall   = "repfall";
    inline constexpr const char* repcolour = "repcolour";
    // FILTER
    inline constexpr const char* fmode     = "fmode";
    inline constexpr const char* cutoff    = "cutoff";
    inline constexpr const char* reso      = "reso";
    inline constexpr const char* fenv      = "fenv";
    inline constexpr const char* fkey      = "fkey";
    inline constexpr const char* fvel      = "fvel";
    inline constexpr const char* fA = "fA"; inline constexpr const char* fD = "fD";
    inline constexpr const char* fS = "fS"; inline constexpr const char* fR = "fR";
    // AMP
    inline constexpr const char* aA = "aA"; inline constexpr const char* aD = "aD";
    inline constexpr const char* aS = "aS"; inline constexpr const char* aR = "aR";
    inline constexpr const char* velsens   = "velsens";
    inline constexpr const char* level     = "level";
    // LFO + MOD MATRIX
    inline constexpr const char* lforate   = "lforate";
    inline constexpr const char* lfoshape  = "lfoshape";
    inline constexpr const char* lfosync   = "lfosync";
    // Fixed strings rather than concatenation: these are read once per block on
    // the audio thread, and building the id allocated every time.
    inline const char* msrc (int i) { static const char* n[] { "msrc1", "msrc2", "msrc3", "msrc4" }; return n[i]; }
    inline const char* mdst (int i) { static const char* n[] { "mdst1", "mdst2", "mdst3", "mdst4" }; return n[i]; }
    inline const char* mamt (int i) { static const char* n[] { "mamt1", "mamt2", "mamt3", "mamt4" }; return n[i]; }
    // FX
    inline constexpr const char* drive     = "drive";
    inline constexpr const char* chorus    = "chorus";
    inline constexpr const char* dtime     = "dtime";
    inline constexpr const char* dfb       = "dfb";
    inline constexpr const char* dmix      = "dmix";
    inline constexpr const char* rsize     = "rsize";
    inline constexpr const char* rmix      = "rmix";
    // PLAY
    inline constexpr const char* vmode     = "vmode";
    inline constexpr const char* glide     = "glide";
    inline constexpr const char* bend      = "bend";
    inline constexpr const char* width     = "width";
}

inline constexpr int kNumModSlots = 4;

// Motifs. The first four are repeat units used in the reporter constructs of the
// source papers (A10/G10/G16, (CA)13/(CA)26, (AAAG)17). The rest are artistic.
inline const juce::StringArray& motifNames()
{
    static juce::StringArray s { "A", "G", "CA", "AAAG", "CAG", "GATC", "TTAGGG" };
    return s;
}

inline const juce::StringArray& lfoSyncNames()
{
    static juce::StringArray s { "free", "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/4 T", "1/8 T", "1/8 D" };
    return s;
}
// length of one LFO cycle in quarter notes, index-aligned with lfoSyncNames()
inline double lfoSyncBeats (int i)
{
    static const double b[] { 0.0, 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 2.0 / 3.0, 1.0 / 3.0, 0.75 };
    return b[juce::jlimit (0, 10, i)];
}

inline const juce::StringArray& modSourceNames()
{
    static juce::StringArray s { "off", "LFO", "Mod Wheel", "Aftertouch", "Velocity",
                                 "Key", "Load", "Filter Env", "Note Random", "Reporter" };
    return s;
}

// Which reading frame switches the reporter on. The construct sits out of frame at the
// reference length; a net shift of +1 or +2 bases brings it back into frame.
inline const juce::StringArray& repFrameNames()
{
    static juce::StringArray s { "+1", "+2", "any" };
    return s;
}
inline const juce::StringArray& repColourNames()
{
    static juce::StringArray s { "green", "red" };
    return s;
}

inline const juce::StringArray& modDestNames()
{
    static juce::StringArray s { "off", "Pitch", "Cutoff", "Resonance", "Focus", "Contrast",
                                 "Slippage", "Mismatch", "Repair", "Stress", "Sub", "Noise",
                                 "Amp", "Pan" };
    return s;
}

enum ModSrc  { MS_Off, MS_LFO, MS_Wheel, MS_AT, MS_Vel, MS_Key, MS_Load, MS_FEnv, MS_Rand, MS_Reporter, MS_Num };
enum ModDest { MD_Off, MD_Pitch, MD_Cutoff, MD_Reso, MD_Focus, MD_Contrast, MD_Slip, MD_Mismatch,
               MD_Repair, MD_Stress, MD_Sub, MD_Noise, MD_Amp, MD_Pan, MD_Num };

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout L;

    auto pct = [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + " %"; };
    auto bip = [] (float v, int) { return (v > 0 ? "+" : "") + String (juce::roundToInt (v * 100.0f)) + " %"; };
    auto secs = [] (float v, int) { return v < 1.0f ? String (juce::roundToInt (v * 1000.0f)) + " ms"
                                                    : String (v, 2) + " s"; };
    auto hz = [] (float v, int) { return v < 1000.0f ? String (juce::roundToInt (v)) + " Hz"
                                                     : String (v / 1000.0f, 2) + " kHz"; };

    auto F = [&] (const String& id, const String& name, NormalisableRange<float> r, float def,
                  std::function<String (float, int)> fmt)
    {
        L.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                   AudioParameterFloatAttributes().withStringFromValueFunction (fmt)));
    };
    auto skewed = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };
    auto unit = NormalisableRange<float> (0.0f, 1.0f);

    // STRAND
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::motif, 1 }, "Motif", motifNames(), 2));
    L.add (std::make_unique<AudioParameterInt> (ParameterID { PID::repeats, 1 }, "Repeats", 2, 32, 13));
    F (PID::focus,    "Focus",    unit, 0.45f, pct);
    F (PID::contrast, "Contrast", unit, 0.60f, pct);
    L.add (std::make_unique<AudioParameterInt> (ParameterID { PID::tune, 1 }, "Tune", -24, 24, 0,
             AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v) + " st"; })));
    F (PID::fine,     "Fine",     NormalisableRange<float> (-50.0f, 50.0f), 0.0f,
       [] (float v, int) { return String (v, 1) + " ct"; });
    F (PID::sub,      "Sub",      unit, 0.15f, pct);
    F (PID::noise,    "Noise",    unit, 0.0f,  pct);
    F (PID::spread,   "Spread",   unit, 0.0f,  pct);

    // VARIATION
    F (PID::slip,     "Slippage", unit, 0.25f, pct);
    F (PID::mismatch, "Mismatch", unit, 0.10f, pct);
    F (PID::stress,   "Stress",   unit, 0.0f,  pct);
    F (PID::fidelity, "Fidelity", unit, 0.0f,  pct);
    L.add (std::make_unique<AudioParameterBool> (ParameterID { PID::inherit, 1 }, "Inherit", false));
    L.add (std::make_unique<AudioParameterBool> (ParameterID { PID::hold, 1 }, "Hold", false));

    // REPAIR
    F (PID::repair,     "Repair",     unit, 0.5f, pct);
    F (PID::checkpoint, "Checkpoint", unit, 0.0f,
       [] (float v, int) { return v < 0.005f ? String ("off") : String (juce::roundToInt (v * 100.0f)) + " %"; });
    F (PID::arrest,     "Arrest",     skewed (0.02f, 1.5f, 0.25f), 0.18f, secs);
    F (PID::depth,      "Depth",      unit, 0.6f, pct);

    // REPORTER
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::repframe, 1 }, "Reporter Frame", repFrameNames(), 0));
    F (PID::reprise, "Rise", skewed (0.005f, 3.0f, 0.15f), 0.08f, secs);
    F (PID::repfall, "Fall", skewed (0.01f, 8.0f, 0.5f), 0.9f, secs);
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::repcolour, 1 }, "Reporter Colour", repColourNames(), 0));

    // FILTER
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::fmode, 1 }, "Filter Mode",
             StringArray { "LP 12", "LP 24", "BP", "HP" }, 1));
    F (PID::cutoff, "Cutoff", skewed (20.0f, 20000.0f, 1000.0f), 2400.0f, hz);
    F (PID::reso,   "Resonance", unit, 0.2f, pct);
    F (PID::fenv,   "Env Amount", NormalisableRange<float> (-1.0f, 1.0f), 0.35f, bip);
    F (PID::fkey,   "Key Track", unit, 0.5f, pct);
    F (PID::fvel,   "Vel > Cutoff", unit, 0.3f, pct);
    F (PID::fA, "F Attack",  skewed (0.001f, 10.0f, 0.5f), 0.005f, secs);
    F (PID::fD, "F Decay",   skewed (0.001f, 10.0f, 0.5f), 0.5f,   secs);
    F (PID::fS, "F Sustain", unit, 0.3f, pct);
    F (PID::fR, "F Release", skewed (0.001f, 10.0f, 0.5f), 0.5f,   secs);

    // AMP
    F (PID::aA, "Attack",  skewed (0.001f, 10.0f, 0.5f), 0.005f, secs);
    F (PID::aD, "Decay",   skewed (0.001f, 10.0f, 0.5f), 0.4f,   secs);
    F (PID::aS, "Sustain", unit, 0.8f, pct);
    F (PID::aR, "Release", skewed (0.001f, 10.0f, 0.5f), 0.4f,   secs);
    F (PID::velsens, "Velocity", unit, 0.7f, pct);
    F (PID::level, "Level", NormalisableRange<float> (-36.0f, 6.0f), -9.0f,
       [] (float v, int) { return String (v, 1) + " dB"; });

    // LFO + MOD
    F (PID::lforate, "LFO Rate", skewed (0.02f, 20.0f, 2.0f), 2.0f,
       [] (float v, int) { return String (v, 2) + " Hz"; });
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::lfoshape, 1 }, "LFO Shape",
             StringArray { "Sine", "Triangle", "Saw", "Square", "Sample&Hold", "Drift" }, 0));
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::lfosync, 1 }, "LFO Sync",
             lfoSyncNames(), 0));

    const int defSrc[kNumModSlots] = { MS_Wheel, MS_AT, MS_LFO, MS_Off };
    const int defDst[kNumModSlots] = { MD_Stress, MD_Cutoff, MD_Pitch, MD_Off };
    const float defAmt[kNumModSlots] = { 0.7f, 0.4f, 0.0f, 0.0f };
    for (int i = 0; i < kNumModSlots; ++i)
    {
        L.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::msrc (i), 1 }, "Mod " + String (i + 1) + " Source", modSourceNames(), defSrc[i]));
        L.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::mdst (i), 1 }, "Mod " + String (i + 1) + " Dest",   modDestNames(),   defDst[i]));
        F (PID::mamt (i), "Mod " + String (i + 1) + " Amount", NormalisableRange<float> (-1.0f, 1.0f), defAmt[i], bip);
    }

    // FX
    F (PID::drive,  "Drive",    unit, 0.1f, pct);
    F (PID::chorus, "Chorus",   unit, 0.2f, pct);
    F (PID::dtime,  "Echo Time", skewed (0.02f, 1.5f, 0.35f), 0.32f, secs);
    F (PID::dfb,    "Echo Feedback", NormalisableRange<float> (0.0f, 0.95f), 0.35f, pct);
    F (PID::dmix,   "Echo Mix", unit, 0.15f, pct);
    F (PID::rsize,  "Space Size", unit, 0.5f, pct);
    F (PID::rmix,   "Space Mix",  unit, 0.2f, pct);

    // PLAY
    L.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::vmode, 1 }, "Voice Mode",
             StringArray { "Poly", "Mono", "Legato" }, 0));
    F (PID::glide, "Glide", skewed (0.0f, 2.0f, 0.3f), 0.0f, secs);
    L.add (std::make_unique<AudioParameterInt> (ParameterID { PID::bend, 1 }, "Bend Range", 0, 24, 2,
             AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return String (v) + " st"; })));
    F (PID::width, "Width", unit, 0.5f, pct);

    return L;
}
