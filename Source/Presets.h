#pragma once
#include <juce_core/juce_core.h>
#include <vector>

// Factory presets. Each preset starts from the parameter defaults and then sets
// the listed values (in real units; choices/bools as indices). Mod slot ids are
// msrc1..4 / mdst1..4 / mamt1..4.
//   Sources: 0 off, 1 LFO, 2 Mod Wheel, 3 Aftertouch, 4 Velocity, 5 Key, 6 Load, 7 Filter Env, 8 Note Random, 9 Reporter
//   Dests:   0 off, 1 Pitch, 2 Cutoff, 3 Resonance, 4 Focus, 5 Contrast, 6 Slippage, 7 Mismatch,
//            8 Repair, 9 Stress, 10 Sub, 11 Noise, 12 Amp, 13 Pan
//   LFO sync: 0 free, 1 4 bars, 2 2 bars, 3 1 bar, 4 1/2, 5 1/4, 6 1/8, 7 1/16, 8 1/4T, 9 1/8T, 10 1/8D
//   Motifs:  0 A, 1 G, 2 CA, 3 AAAG, 4 CAG, 5 GATC, 6 TTAGGG
struct FactoryPreset
{
    const char* name;
    const char* description;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets
    {
        { "Reference Strand",
          "Clean starting point. A (CA)13 tract with gentle slippage that repair keeps in check. Mod wheel adds Stress; aftertouch opens the filter.",
          { { "motif", 2 }, { "repeats", 13 }, { "focus", 0.45f }, { "contrast", 0.6f }, { "slip", 0.2f }, { "mismatch", 0.08f },
            { "repair", 0.55f }, { "cutoff", 3000 }, { "reso", 0.15f }, { "fenv", 0.3f },
            { "aA", 0.005f }, { "aD", 0.5f }, { "aS", 0.75f }, { "aR", 0.35f }, { "chorus", 0.2f }, { "rmix", 0.18f } } },

        { "A10 Glass Keys",
          "A single-letter repeat is a pure tone until mismatches colour it. Glassy, bell-like keys whose upper partials flicker and heal.",
          { { "motif", 0 }, { "repeats", 10 }, { "focus", 0.55f }, { "contrast", 0.9f }, { "slip", 0.0f }, { "mismatch", 0.35f },
            { "repair", 0.7f }, { "fmode", 0 }, { "cutoff", 6000 }, { "reso", 0.1f }, { "fenv", 0.2f },
            { "aA", 0.002f }, { "aD", 1.2f }, { "aS", 0.2f }, { "aR", 0.8f }, { "rsize", 0.6f }, { "rmix", 0.25f }, { "dmix", 0.12f } } },

        { "(CA)13 Pluck",
          "Bright formant pluck. The repeat count slips a little on every note, so repeated notes never sound quite identical.",
          { { "motif", 2 }, { "repeats", 13 }, { "focus", 0.8f }, { "contrast", 0.8f }, { "slip", 0.45f }, { "mismatch", 0.05f },
            { "repair", 0.6f }, { "cutoff", 900 }, { "reso", 0.35f }, { "fenv", 0.7f }, { "fD", 0.25f }, { "fS", 0.0f }, { "fR", 0.2f },
            { "aA", 0.001f }, { "aD", 0.45f }, { "aS", 0.0f }, { "aR", 0.3f }, { "level", -5.0f }, { "dmix", 0.22f }, { "dtime", 0.27f }, { "dfb", 0.4f } } },

        { "AAAG Drift Pad",
          "Four-letter repeat with weak repair. A slow pad that wanders away from its reference strand and drifts back; LFO sweeps Focus.",
          { { "motif", 3 }, { "repeats", 17 }, { "focus", 0.35f }, { "contrast", 0.7f }, { "slip", 0.45f }, { "mismatch", 0.15f },
            { "repair", 0.4f }, { "cutoff", 1800 }, { "reso", 0.25f }, { "fenv", 0.2f }, { "fA", 2.0f }, { "fD", 3.0f },
            { "aA", 1.2f }, { "aD", 2.0f }, { "aS", 0.85f }, { "aR", 2.5f }, { "chorus", 0.5f }, { "rsize", 0.85f }, { "rmix", 0.45f },
            { "width", 0.9f }, { "lforate", 0.12f }, { "msrc3", 1 }, { "mdst3", 4 }, { "mamt3", 0.25f } } },

        { "Checkpoint Pulse",
          "High error rate with a sensitive checkpoint. Voices keep pausing and resolving, which turns held chords into irregular, breathing pulses.",
          { { "motif", 2 }, { "repeats", 16 }, { "slip", 0.7f }, { "mismatch", 0.4f }, { "repair", 0.5f },
            { "checkpoint", 0.75f }, { "arrest", 0.12f }, { "depth", 0.85f }, { "cutoff", 2200 }, { "reso", 0.3f },
            { "aA", 0.01f }, { "aS", 0.9f }, { "aR", 0.3f }, { "dmix", 0.2f } } },

        { "Stressed Lead",
          "Monophonic lead with glide. The mod wheel raises Stress (more errors, grit and noise); aftertouch opens the filter; gentle LFO vibrato.",
          { { "vmode", 1 }, { "glide", 0.08f }, { "motif", 2 }, { "repeats", 8 }, { "focus", 0.6f }, { "contrast", 0.8f },
            { "slip", 0.3f }, { "stress", 0.15f }, { "mismatch", 0.2f }, { "repair", 0.5f }, { "fmode", 1 },
            { "cutoff", 1600 }, { "reso", 0.45f }, { "fenv", 0.45f }, { "aA", 0.003f }, { "aD", 0.3f }, { "aS", 0.7f }, { "aR", 0.15f },
            { "drive", 0.35f }, { "dmix", 0.18f }, { "lforate", 5.5f },
            { "mamt1", 0.85f }, { "mamt2", 0.5f }, { "mamt3", 0.015f } } },

        { "Fidelity Bass",
          "Tight legato bass. High Fidelity and Repair keep the strand almost stable, leaving only a faint living edge on sustained notes.",
          { { "vmode", 2 }, { "glide", 0.05f }, { "motif", 1 }, { "repeats", 6 }, { "focus", 0.2f }, { "contrast", 0.5f },
            { "sub", 0.6f }, { "slip", 0.1f }, { "mismatch", 0.1f }, { "fidelity", 0.9f }, { "repair", 0.9f },
            { "cutoff", 420 }, { "reso", 0.3f }, { "fenv", 0.55f }, { "fD", 0.22f }, { "fS", 0.1f }, { "fkey", 0.3f },
            { "aA", 0.002f }, { "aD", 0.3f }, { "aS", 0.85f }, { "aR", 0.12f }, { "chorus", 0.0f }, { "rmix", 0.05f },
            { "width", 0.1f }, { "level", -7.0f } } },

        { "Lineage Bells",
          "Inherit is on: every new note starts from the previous note's altered strand, so a melody slowly evolves its own timbre. Change Motif or Repeats to restart the lineage.",
          { { "inherit", 1 }, { "motif", 4 }, { "repeats", 12 }, { "focus", 0.9f }, { "contrast", 0.85f }, { "slip", 0.35f },
            { "mismatch", 0.25f }, { "repair", 0.08f }, { "fmode", 0 }, { "cutoff", 5000 }, { "reso", 0.2f },
            { "aA", 0.001f }, { "aD", 2.2f }, { "aS", 0.0f }, { "aR", 2.0f }, { "rsize", 0.75f }, { "rmix", 0.35f },
            { "dmix", 0.2f }, { "dtime", 0.45f } } },

        { "Unrepaired Drone",
          "Repair at zero: errors accumulate for as long as the note is held and the tone coarsens into a noise-edged drone. Release and replay to start clean.",
          { { "motif", 6 }, { "repeats", 6 }, { "focus", 0.5f }, { "repair", 0.0f }, { "slip", 0.4f }, { "mismatch", 0.3f },
            { "noise", 0.05f }, { "aA", 2.0f }, { "aS", 1.0f }, { "aR", 4.0f }, { "cutoff", 1200 }, { "reso", 0.5f },
            { "lforate", 0.07f }, { "lfoshape", 5 }, { "msrc3", 1 }, { "mdst3", 2 }, { "mamt3", 0.3f },
            { "chorus", 0.4f }, { "rsize", 0.9f }, { "rmix", 0.5f } } },

        { "Fork Echo Arp",
          "Short plucks for arpeggiators with ping-pong echoes. The echoes repeat what you played while the strand keeps slipping underneath.",
          { { "motif", 2 }, { "repeats", 20 }, { "focus", 0.7f }, { "contrast", 0.7f }, { "slip", 0.3f }, { "repair", 0.5f },
            { "cutoff", 2600 }, { "reso", 0.25f }, { "fenv", 0.4f }, { "fD", 0.18f }, { "fS", 0.0f },
            { "aA", 0.001f }, { "aD", 0.25f }, { "aS", 0.0f }, { "aR", 0.25f },
            { "dtime", 0.375f }, { "dfb", 0.55f }, { "dmix", 0.35f }, { "level", -5.0f }, { "width", 0.8f }, { "rmix", 0.15f } } },

        { "Scavenger Strings",
          "Wide ensemble strings. Stress adds errors and Fidelity damps them: ride the mod wheel to hear variation rise against a high Fidelity setting.",
          { { "motif", 3 }, { "repeats", 9 }, { "focus", 0.3f }, { "contrast", 0.55f }, { "slip", 0.3f }, { "mismatch", 0.1f },
            { "stress", 0.1f }, { "fidelity", 0.6f }, { "repair", 0.6f }, { "aA", 0.4f }, { "aD", 1.0f }, { "aS", 0.8f }, { "aR", 1.2f },
            { "cutoff", 3200 }, { "reso", 0.1f }, { "fenv", 0.1f }, { "chorus", 0.7f }, { "width", 1.0f }, { "rmix", 0.3f } } },

        { "G16 Reed",
          "Nasal, band-passed reed built from a single-letter G tract (all ramps). Mismatches add breathy colour; LFO adds a slow tremolo.",
          { { "motif", 1 }, { "repeats", 16 }, { "focus", 0.7f }, { "contrast", 0.5f }, { "slip", 0.1f }, { "mismatch", 0.2f },
            { "fmode", 2 }, { "cutoff", 1400 }, { "reso", 0.45f }, { "fkey", 0.8f }, { "fenv", 0.15f },
            { "aA", 0.03f }, { "aS", 0.9f }, { "aR", 0.2f }, { "level", -2.0f }, { "lforate", 4.5f }, { "msrc3", 1 }, { "mdst3", 12 }, { "mamt3", 0.1f } } },

        // ---- added in v1.1 -----------------------------------------------------------
        { "Tetra Choir",
          "Wide vocal pad. A four-letter repeat with strong Focus gives a formant; unison Spread and a slow LFO on Focus make it sing.",
          { { "motif", 3 }, { "repeats", 12 }, { "focus", 0.75f }, { "contrast", 0.7f }, { "spread", 0.5f }, { "slip", 0.25f },
            { "mismatch", 0.1f }, { "repair", 0.55f }, { "fmode", 0 }, { "cutoff", 2800 }, { "reso", 0.15f }, { "fenv", 0.1f },
            { "aA", 0.6f }, { "aD", 1.5f }, { "aS", 0.85f }, { "aR", 1.8f }, { "chorus", 0.5f }, { "rsize", 0.8f }, { "rmix", 0.4f },
            { "lforate", 0.18f }, { "msrc3", 1 }, { "mdst3", 4 }, { "mamt3", 0.2f }, { "width", 0.9f } } },

        { "Slip Bass",
          "Legato bass with a moving edge: short repeat, fast slippage held by strong repair. Velocity adds slippage.",
          { { "vmode", 2 }, { "glide", 0.04f }, { "motif", 2 }, { "repeats", 4 }, { "focus", 0.55f }, { "contrast", 0.8f },
            { "sub", 0.5f }, { "spread", 0.15f }, { "slip", 0.5f }, { "mismatch", 0.05f }, { "repair", 0.75f },
            { "cutoff", 600 }, { "reso", 0.35f }, { "fenv", 0.6f }, { "fD", 0.25f }, { "fS", 0.15f }, { "fkey", 0.4f },
            { "aA", 0.002f }, { "aD", 0.3f }, { "aS", 0.9f }, { "aR", 0.1f }, { "chorus", 0.0f }, { "rmix", 0.04f }, { "width", 0.1f },
            { "msrc4", 4 }, { "mdst4", 6 }, { "mamt4", 0.4f }, { "level", -7.0f } } },

        { "Sixteenth Gate",
          "Tempo-synced gated pad: a square LFO locked to 1/16 notes chops the level. Follows the host tempo; hold chords.",
          { { "motif", 4 }, { "repeats", 10 }, { "focus", 0.6f }, { "contrast", 0.75f }, { "spread", 0.3f }, { "slip", 0.35f },
            { "repair", 0.5f }, { "cutoff", 3200 }, { "reso", 0.2f }, { "aA", 0.02f }, { "aS", 1.0f }, { "aR", 0.4f },
            { "lfoshape", 3 }, { "lfosync", 7 }, { "msrc3", 1 }, { "mdst3", 12 }, { "mamt3", -0.7f },
            { "dtime", 0.375f }, { "dfb", 0.35f }, { "dmix", 0.2f }, { "rmix", 0.2f } } },

        { "Glass Drift",
          "Long single-letter tract at full contrast. Frequent mismatches make bright partials appear and dissolve; soft keys.",
          { { "motif", 0 }, { "repeats", 20 }, { "focus", 0.9f }, { "contrast", 1.0f }, { "spread", 0.3f }, { "slip", 0.1f },
            { "mismatch", 0.5f }, { "repair", 0.5f }, { "fmode", 0 }, { "cutoff", 7000 }, { "reso", 0.05f }, { "fenv", 0.1f },
            { "aA", 0.004f }, { "aD", 1.8f }, { "aS", 0.25f }, { "aR", 1.2f }, { "chorus", 0.35f }, { "rsize", 0.7f }, { "rmix", 0.35f } } },

        { "TTAGGG Bells",
          "Six-letter motif with high Focus: metallic, slightly inharmonic bells. Note Random varies the formant per note.",
          { { "motif", 6 }, { "repeats", 5 }, { "focus", 0.95f }, { "contrast", 0.9f }, { "slip", 0.15f }, { "mismatch", 0.15f },
            { "repair", 0.6f }, { "fmode", 0 }, { "cutoff", 9000 }, { "reso", 0.1f },
            { "aA", 0.001f }, { "aD", 2.5f }, { "aS", 0.0f }, { "aR", 2.5f }, { "rsize", 0.8f }, { "rmix", 0.35f }, { "dmix", 0.15f },
            { "msrc4", 8 }, { "mdst4", 4 }, { "mamt4", 0.15f } } },

        { "GATC Organ",
          "Drawbar-like organ: low Focus, high Contrast, unison Spread and chorus, with a gentle tremolo.",
          { { "motif", 5 }, { "repeats", 8 }, { "focus", 0.3f }, { "contrast", 0.9f }, { "spread", 0.35f }, { "sub", 0.3f },
            { "slip", 0.05f }, { "mismatch", 0.05f }, { "repair", 0.8f }, { "fmode", 0 }, { "cutoff", 5000 }, { "fenv", 0.0f },
            { "aA", 0.005f }, { "aD", 0.1f }, { "aS", 1.0f }, { "aR", 0.08f }, { "chorus", 0.6f }, { "rmix", 0.2f },
            { "lforate", 6.0f }, { "msrc3", 1 }, { "mdst3", 12 }, { "mamt3", 0.08f } } },

        { "Stress Riser",
          "Texture for builds: push the mod wheel to raise Stress. Load darkens the filter, so the sound closes in as errors pile up.",
          { { "motif", 3 }, { "repeats", 14 }, { "focus", 0.6f }, { "contrast", 0.8f }, { "spread", 0.4f }, { "noise", 0.08f },
            { "slip", 0.35f }, { "mismatch", 0.25f }, { "repair", 0.35f }, { "fmode", 1 }, { "cutoff", 4000 }, { "reso", 0.4f },
            { "aA", 0.8f }, { "aS", 1.0f }, { "aR", 2.0f }, { "drive", 0.25f }, { "rsize", 0.9f }, { "rmix", 0.45f }, { "dmix", 0.25f },
            { "mamt1", 1.0f }, { "msrc4", 6 }, { "mdst4", 2 }, { "mamt4", -0.5f } } },

        { "Frameshift Brass",
          "Brassy stabs from a three-letter repeat (artistic motif). Filter envelope bite, a little drive and Spread.",
          { { "motif", 4 }, { "repeats", 10 }, { "focus", 0.5f }, { "contrast", 0.85f }, { "spread", 0.25f }, { "slip", 0.3f },
            { "repair", 0.6f }, { "fmode", 1 }, { "cutoff", 900 }, { "reso", 0.2f }, { "fenv", 0.6f }, { "fA", 0.03f }, { "fD", 0.4f },
            { "fS", 0.4f }, { "aA", 0.03f }, { "aD", 0.3f }, { "aS", 0.8f }, { "aR", 0.25f }, { "drive", 0.3f }, { "rmix", 0.15f } } },

        { "Sync Wobble Bass",
          "Mono bass with the LFO locked to 1/8 notes on the filter. Follows host tempo; Shape and Sync are worth changing.",
          { { "vmode", 1 }, { "motif", 1 }, { "repeats", 8 }, { "focus", 0.4f }, { "contrast", 0.7f }, { "sub", 0.45f },
            { "slip", 0.2f }, { "repair", 0.6f }, { "fmode", 1 }, { "cutoff", 350 }, { "reso", 0.5f }, { "fenv", 0.2f },
            { "aA", 0.003f }, { "aS", 1.0f }, { "aR", 0.1f }, { "lfoshape", 1 }, { "lfosync", 6 },
            { "msrc3", 1 }, { "mdst3", 2 }, { "mamt3", 0.6f }, { "drive", 0.3f }, { "rmix", 0.05f }, { "width", 0.1f }, { "level", -6.0f } } },

        { "Lineage Arp",
          "Arpeggiator plucks with Inherit on: run an arp for a while and the timbre slowly evolves along the phrase.",
          { { "inherit", 1 }, { "motif", 2 }, { "repeats", 10 }, { "focus", 0.8f }, { "contrast", 0.85f }, { "slip", 0.3f },
            { "mismatch", 0.15f }, { "repair", 0.12f }, { "cutoff", 2200 }, { "reso", 0.3f }, { "fenv", 0.5f }, { "fD", 0.2f },
            { "fS", 0.0f }, { "aA", 0.001f }, { "aD", 0.3f }, { "aS", 0.0f }, { "aR", 0.3f }, { "dtime", 0.3f }, { "dfb", 0.45f },
            { "dmix", 0.25f }, { "width", 0.7f }, { "level", -5.0f } } },

        { "Quiet Repair",
          "Soft ambient wash: long single-letter tract, low contrast, slow attack and a big space. Changes stay subtle.",
          { { "motif", 0 }, { "repeats", 24 }, { "focus", 0.2f }, { "contrast", 0.4f }, { "spread", 0.45f }, { "slip", 0.2f },
            { "mismatch", 0.2f }, { "repair", 0.6f }, { "fmode", 0 }, { "cutoff", 1800 }, { "fenv", 0.15f }, { "fA", 3.0f },
            { "aA", 2.5f }, { "aD", 3.0f }, { "aS", 0.9f }, { "aR", 5.0f }, { "chorus", 0.4f }, { "rsize", 0.95f }, { "rmix", 0.6f } } },


        { "Reporter Gate",
          "When slippage shifts the strand into frame, the reporter lights up and opens the filter.",
          { { "motif", 3 }, { "repeats", 12 }, { "focus", 0.6f }, { "contrast", 0.8f }, { "spread", 0.25f },
            { "slip", 0.4f }, { "mismatch", 0.1f }, { "repair", 0.45f },
            { "repframe", 0 }, { "reprise", 0.05f }, { "repfall", 1.6f },
            { "fmode", 1 }, { "cutoff", 700 }, { "reso", 0.3f }, { "fenv", 0.15f },
            { "aA", 0.02f }, { "aD", 0.6f }, { "aS", 0.85f }, { "aR", 0.6f },
            { "msrc3", 9 }, { "mdst3", 2 }, { "mamt3", 0.75f },
            { "msrc4", 9 }, { "mdst4", 12 }, { "mamt4", 0.25f },
            { "chorus", 0.3f }, { "dmix", 0.18f }, { "rsize", 0.7f }, { "rmix", 0.3f } } },
        { "Init",
          "Neutral starting point with all controls at their defaults.",
          { } },
    };
    return presets;
}
