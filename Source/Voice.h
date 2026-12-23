#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "Strand.h"
#include "Params.h"

// Snapshot of all parameter values, read once per control block.
struct EngineParams
{
    int   motif = 2, repeats = 13;
    float focus = 0.45f, contrast = 0.6f, tune = 0, fine = 0, sub = 0.15f, noise = 0, spread = 0;
    float slip = 0.25f, mismatch = 0.1f, stress = 0, fidelity = 0; bool inherit = false, hold = false;
    float repair = 0.5f, checkpoint = 0, arrest = 0.18f, depth = 0.6f;
    int   repframe = 0; float reprise = 0.08f, repfall = 0.9f;
    int   fmode = 1; float cutoff = 2400, reso = 0.2f, fenv = 0.35f, fkey = 0.5f, fvel = 0.3f;
    float fA = 0.005f, fD = 0.5f, fS = 0.3f, fR = 0.5f;
    float aA = 0.005f, aD = 0.4f, aS = 0.8f, aR = 0.4f, velsens = 0.7f;
    int   msrc[kNumModSlots] {}, mdst[kNumModSlots] {}; float mamt[kNumModSlots] {};
    float glide = 0; int bend = 2; float width = 0.5f;
};

// Global (non-per-voice) modulation inputs for one control block.
struct GlobalMods { float lfo = 0, wheel = 0, aftertouch = 0, bend = 0; };

// The motif table, as base indices.
inline int motifToBases (int motifIndex, uint8_t* out)
{
    const auto s = motifNames()[juce::jlimit (0, motifNames().size() - 1, motifIndex)];
    int n = 0;
    for (auto c : s)
    {
        switch (c) { case 'A': out[n++] = 0; break; case 'C': out[n++] = 1; break;
                     case 'G': out[n++] = 2; break; case 'T': out[n++] = 3; break; default: break; }
    }
    return n;
}

// -----------------------------------------------------------------------------
//  Cytomic-style TPT state-variable filter (mono)
// -----------------------------------------------------------------------------
struct SVF
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 2;
    void set (float fc, float sr, float res)
    {
        const float g = std::tan (juce::MathConstants<float>::pi * juce::jlimit (10.0f, 0.45f * sr, fc) / sr);
        k  = 2.0f - 1.96f * juce::jlimit (0.0f, 1.0f, res);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    inline void tick (float v0, float& lp, float& bp, float& hp)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
    void reset() { ic1 = ic2 = 0; }
};

// -----------------------------------------------------------------------------
//  One synth voice
// -----------------------------------------------------------------------------
class Voice
{
public:
    static constexpr int kTable = 2048;
    static constexpr int kBlock = 32;          // control-rate block

    void prepare (double sampleRate, juce::dsp::FFT* sharedFft, int index, juce::int64 seed)
    {
        sr = (float) sampleRate; fft = sharedFft; voiceIndex = index;
        ampEnv.setSampleRate (sampleRate); filtEnv.setSampleRate (sampleRate);
        // The seed comes from the instance, so two copies of the plugin do not
        // mutate in lockstep. Up to 1.3.0 every instance used index * 7919 + 17.
        rng.setSeed (seed * 2654435761LL + (juce::int64) (index * 7919 + 17));
        reset();
    }

    void reset()
    {
        active = false; releasing = false; ampEnv.reset(); filtEnv.reset(); f1.reset(); f2.reset();
        duck = 1.0f; arrested = false; arrestTimer = refractory = 0;
        reporter = 0.0f; frameOffset = 0;
        velSm = -1.0f;
        lastAmpP = lastFiltP = { -1.0f, -1.0f, -1.0f, -1.0f };   // force a push on the next block
    }

    bool isActive() const { return active; }
    int  getNote() const { return note; }
    bool isReleasing() const { return releasing; }
    juce::uint32 getAge() const { return startStamp; }
    float getLevel() const { return ampEnv.isActive() ? lastAmp : 0.0f; }

    // ---- note control --------------------------------------------------------
    void start (int midiNote, float velocity, float fromPitch, const EngineParams& p,
                const Strand* lineage, juce::uint32 stamp, bool retriggerEnvs = true)
    {
        const bool wasActive = active && ampEnv.isActive();
        note = midiNote; vel = velocity; startStamp = stamp; releasing = false; sustained = false;
        targetPitch = (float) midiNote;
        currentPitch = (p.glide > 0.0005f && fromPitch >= 0.0f) ? fromPitch : targetPitch;
        noteRand = rng.nextFloat() * 2.0f - 1.0f;
        aftertouch = 0.0f;

        if (retriggerEnvs || ! wasActive)
        {
            uint8_t m[8] {}; motifLen = motifToBases (p.motif, m);
            std::memcpy (motif, m, sizeof (m));
            motifIndex = p.motif; repeatCount = p.repeats;
            if (p.inherit && lineage != nullptr && lineage->len > 0) strand = *lineage;
            else strand.setFromMotif (motif, motifLen, p.repeats);
            refLen = motifLen * p.repeats;

            playPitch = currentPitch + p.tune + p.fine * 0.01f;
            updateEnvParams (p);
            ampEnv.noteOn(); filtEnv.noteOn();
            arrested = false; arrestTimer = refractory = 0;
            reporter = 0.0f; frameOffset = 0;
            focus = p.focus; contrast = p.contrast;
            if (! wasActive)
            {
                phase = 0; subPhase = 0; phaseU = 0.33f; phaseD = 0.71f; f1.reset(); f2.reset(); duck = 1.0f;
                velSm = -1.0f;
                norm = 0.0f;              // recompute normalisation for the fresh strand
                buildTable (true);
            }
            else buildTable (false);      // voice was still sounding: crossfade, no click
        }
        active = true;
    }

    void glideTo (int midiNote) { note = midiNote; targetPitch = (float) midiNote; }

    void stop (bool allowTail)
    {
        if (! allowTail) { reset(); return; }
        releasing = true; ampEnv.noteOff(); filtEnv.noteOff();
    }

    void setAftertouch (float v) { aftertouch = v; }
    bool sustained = false;

    const Strand& getStrand() const { return strand; }
    int  getRefLen() const { return refLen; }
    int  getMotifLen() const { return motifLen; }
    bool isArrested() const { return arrested; }
    float getReporter() const { return reporter; }
    int  getFrameOffset() const { return frameOffset; }
    const float* getTable() const { return tabCur; }

    // ---- rendering -----------------------------------------------------------
    // Renders numSamples (<= kBlock) and adds into L/R.
    void render (float* outL, float* outR, int numSamples, const EngineParams& p, const GlobalMods& gm)
    {
        if (! active) return;

        // ---------- control-rate stage -------------------------------------
        const float dt = (float) numSamples / sr;
        updateEnvParams (p);

        // Rebuild the strand if motif / repeat count changed while holding
        if (p.motif != motifIndex || p.repeats != repeatCount)
        {
            uint8_t m[8] {}; motifLen = motifToBases (p.motif, m); std::memcpy (motif, m, sizeof (m));
            motifIndex = p.motif; repeatCount = p.repeats; refLen = motifLen * p.repeats;
            strand.setFromMotif (motif, motifLen, p.repeats);
            dirty = true;
        }

        // A new velocity on a note that is still sounding used to step between one
        // block and the next -- in the amp gain, in the filter offset and in the
        // mod matrix at once. Ramp the velocity itself over roughly 8 ms; a fresh
        // voice starts at its target so the attack keeps its bite.
        if (velSm < 0.0f) velSm = vel;
        const float velStart = velSm;
        velSm += (vel - velSm) * (1.0f - std::exp (-dt / 0.008f));

        // modulation sources
        float src[MS_Num] {};
        src[MS_LFO] = gm.lfo; src[MS_Wheel] = gm.wheel; src[MS_AT] = juce::jmax (gm.aftertouch, aftertouch);
        src[MS_Vel] = velSm; src[MS_Key] = (float) (note - 60) / 48.0f;
        src[MS_Load] = juce::jmin (1.0f, (float) strand.load() / 16.0f);
        src[MS_FEnv] = lastFiltEnv; src[MS_Rand] = noteRand; src[MS_Reporter] = reporter;
        float md[MD_Num] {};
        for (int i = 0; i < kNumModSlots; ++i)
            if (p.msrc[i] > 0 && p.mdst[i] > 0)
                md[p.mdst[i]] += src[p.msrc[i]] * p.mamt[i];

        auto c01 = [] (float v) { return juce::jlimit (0.0f, 1.0f, v); };
        const float stress   = c01 (p.stress + md[MD_Stress]);
        const float fidelity = c01 (p.fidelity);
        const float slipAmt  = c01 (p.slip + md[MD_Slip]);
        const float mmAmt    = c01 (p.mismatch + md[MD_Mismatch]);
        const float repAmt   = c01 (p.repair + md[MD_Repair]);
        focus    = c01 (p.focus + md[MD_Focus]);
        contrast = c01 (p.contrast + md[MD_Contrast]);
        if (std::abs (focus - builtFocus) > 0.004f || std::abs (contrast - builtContrast) > 0.004f) dirty = true;

        // ---------- variation / repair process -----------------------------
        const float stressMul = (1.0f + 4.0f * stress) * (1.0f - 0.9f * fidelity);
        const float slipRate  = 30.0f * slipAmt * slipAmt * stressMul;     // events / s
        const float mmRate    = 30.0f * mmAmt * mmAmt * stressMul;
        const float repRate   = 40.0f * repAmt * repAmt * (arrested ? 6.0f : 1.0f);

        auto events = [this] (float expected)
        {
            int n = (int) expected; if (rng.nextFloat() < expected - (float) n) ++n; return n;
        };
        if (! arrested && ! p.hold)
        {
            for (int e = events (slipRate * dt); --e >= 0;) dirty |= strand.slip (rng, juce::jmax (1, motifLen), juce::jmax (motifLen, 2));
            for (int e = events (mmRate * dt);   --e >= 0;) dirty |= strand.mismatch (rng);
        }
        if (! p.hold)
            for (int e = events (repRate * dt); --e >= 0;) dirty |= strand.repairOne (rng);

        // checkpoint: when unrepaired load passes a threshold, the voice "arrests"
        const int load = strand.load();
        if (arrested)
        {
            arrestTimer -= dt;
            if (arrestTimer <= 0.0f) { arrested = false; refractory = p.arrest; }
        }
        else
        {
            refractory = juce::jmax (0.0f, refractory - dt);
            if (p.checkpoint > 0.005f && refractory <= 0.0f && ! p.hold)
            {
                const float threshold = 24.0f - 22.0f * p.checkpoint;
                if ((float) load >= threshold) { arrested = true; arrestTimer = p.arrest; }
            }
        }
        const float duckTarget = arrested ? 1.0f - p.depth : 1.0f;
        const float duckCoeff  = 1.0f - std::exp (-1.0f / (0.012f * sr));   // ~12 ms, rate-independent

        // ---------- reporter -------------------------------------------------
        // The reporter sits out of frame at the reference length. A net shift of
        // +1 or +2 bases brings it back into frame, and it starts to "express".
        {
            const int diff = strand.len - refLen;
            frameOffset = ((diff % 3) + 3) % 3;
            const bool on = (p.repframe >= 2) ? (frameOffset != 0) : (frameOffset == p.repframe + 1);
            const float tau = juce::jmax (0.002f, (on ? p.reprise : p.repfall) * 0.35f);
            reporter += ((on ? 1.0f : 0.0f) - reporter) * (1.0f - std::exp (-dt / tau));
        }

        // ---------- pitch ----------------------------------------------------
        // Worked out before the table is rebuilt, because the band limit has to
        // follow the pitch actually sounding rather than the note alone. Leaving
        // Tune, bend and pitch modulation out of that test (as 1.0-1.2 did) meant
        // any Tune offset of more than about two semitones kept the test true for
        // good, and the voice threw away and recomputed its wavetable on every
        // control block -- an FFT pair per 32 samples per voice.
        if (p.glide > 0.0005f)
        {
            const float coeff = 1.0f - std::exp (-dt / (p.glide * 0.35f));
            currentPitch += (targetPitch - currentPitch) * coeff;
        }
        else currentPitch = targetPitch;

        const float pitch = currentPitch + p.tune + p.fine * 0.01f + gm.bend * (float) p.bend + md[MD_Pitch] * 12.0f;
        const float freq = 440.0f * std::pow (2.0f, (pitch - 69.0f) / 12.0f);
        const float inc = juce::jlimit (0.0f, 0.49f, freq / sr);
        playPitch = pitch;

        // Rebuild when the strand changed, or when the pitch has climbed past the
        // headroom this table was band-limited for. buildTable() allows three
        // semitones above the sounding pitch, so a rebuild cannot re-arm itself.
        if (dirty || freq > tableMaxFreq || freq < tableMaxFreq * 0.2f)
        { buildTable (false); dirty = false; }

        // ---------- filter ---------------------------------------------------
        const float envOct = p.fenv * 5.0f * lastFiltEnv;
        const float keyOct = p.fkey * (pitch - 60.0f) / 12.0f;
        const float velOct = p.fvel * 3.0f * (velSm - 0.6f);
        const float fc = p.cutoff * std::pow (2.0f, envOct + keyOct + velOct + md[MD_Cutoff] * 4.0f);
        const float res = c01 (p.reso + md[MD_Reso]);
        f1.set (fc, sr, p.fmode == 1 ? res * 0.6f : res);
        f2.set (fc, sr, res);

        const float subLvl   = c01 (p.sub + md[MD_Sub]);
        const float noiseLvl = c01 (p.noise + md[MD_Noise]) * 0.5f + stress * 0.12f;
        const float drive    = 1.0f + 5.0f * stress;
        const float driveNorm = 1.0f / std::tanh (drive);
        const float velGainA = 1.0f - p.velsens + p.velsens * velStart * velStart;
        const float velGainB = 1.0f - p.velsens + p.velsens * velSm * velSm;
        const float velStep = (velGainB - velGainA) / (float) numSamples;
        float velGain = velGainA;
        const float ampMod   = juce::jlimit (0.0f, 2.0f, 1.0f + md[MD_Amp]);
        float pan = 0.0f;
        {
            const float spread = ((voiceIndex % 2) ? 1.0f : -1.0f) * (0.15f + 0.1f * (float) (voiceIndex / 2));
            pan = juce::jlimit (-1.0f, 1.0f, spread * p.width * 1.6f + md[MD_Pan]);
        }
        const float panL = std::cos ((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f);
        const float panR = std::sin ((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f);

        // ---------- audio-rate stage -----------------------------------------
        const float* A = tabCur; const float* B = tabNext;
        const float spr = c01 (p.spread);
        const float det = spr * 0.012f;                      // up to ~ +/-20 cents
        const float incU = juce::jlimit (0.0f, 0.49f, inc * (1.0f + det));
        const float incD = juce::jlimit (0.0f, 0.49f, inc * (1.0f - det));
        const float uniGain = 1.0f / (1.0f + 1.2f * spr);
        auto readTab = [&] (float ph)
        {
            const float pos = ph * (float) kTable;
            const int i0 = (int) pos; const float fr = pos - (float) i0;
            const int i1 = (i0 + 1) & (kTable - 1);
            float v = A[i0] + fr * (A[i1] - A[i0]);
            if (xfading)
            {
                const float t = B[i0] + fr * (B[i1] - B[i0]);
                v += (t - v) * juce::jmin (1.0f, xfade);
            }
            return v;
        };
        for (int i = 0; i < numSamples; ++i)
        {
            float s = readTab (phase);
            if (spr > 0.001f)
            {
                s = (s + 0.6f * spr * (readTab (phaseU) + readTab (phaseD))) * uniGain;
                phaseU += incU; if (phaseU >= 1.0f) phaseU -= 1.0f;
                phaseD += incD; if (phaseD >= 1.0f) phaseD -= 1.0f;
            }
            if (xfading) xfade += 1.0f / (float) kBlock;
            phase += inc; if (phase >= 1.0f) phase -= 1.0f;
            subPhase += inc * 0.5f; if (subPhase >= 1.0f) subPhase -= 1.0f;

            float x = s * norm
                    + subLvl * 0.8f * std::sin (juce::MathConstants<float>::twoPi * subPhase)
                    + noiseLvl * (rng.nextFloat() * 2.0f - 1.0f);
            if (stress > 0.001f) x = std::tanh (x * drive) * driveNorm;

            float lp, bp, hp, lp2, bp2, hp2;
            f1.tick (x, lp, bp, hp);
            float y;
            switch (p.fmode)
            {
                case 0:  y = lp; break;
                case 1:  f2.tick (lp, lp2, bp2, hp2); y = lp2; break;
                case 2:  y = bp; break;
                default: y = hp; break;
            }

            lastFiltEnv = filtEnv.getNextSample();
            const float env = ampEnv.getNextSample();
            duck += (duckTarget - duck) * duckCoeff;
            const float a = env * velGain * ampMod * duck;
            velGain += velStep;
            lastAmp = env;
            outL[i] += y * a * panL * 0.5f;
            outR[i] += y * a * panR * 0.5f;
        }
        if (xfading && xfade >= 1.0f) { std::swap (tabCur, tabNext); xfading = false; xfade = 1.0f; }

        if (! ampEnv.isActive()) active = false;
    }

private:
    void updateEnvParams (const EngineParams& p)
    {
        // This runs once per control block. juce::ADSR::setParameters() recomputes
        // the release rate as sustain / release, overwriting the rate noteOff()
        // derived from the level the note actually had. At sustain 0 that rate is
        // zero and JUCE resets the envelope on the spot, cutting the note off with
        // a click; at low sustain the tail stretches to many times the release
        // time (16 s at 5 %, measured). So: push only changed values, and nothing
        // at all while the voice is releasing. The release rate is settled at note
        // off and has to stay settled, otherwise automation arriving during the
        // tail re-arms it and the note never ends.
        if (releasing) return;
        auto same = [] (const juce::ADSR::Parameters& x, const juce::ADSR::Parameters& y)
        { return x.attack == y.attack && x.decay == y.decay && x.sustain == y.sustain && x.release == y.release; };
        const juce::ADSR::Parameters a { p.aA, p.aD, p.aS, p.aR };
        const juce::ADSR::Parameters f { p.fA, p.fD, p.fS, p.fR };
        if (! same (a, lastAmpP))  { ampEnv.setParameters (a);  lastAmpP  = a; }
        if (! same (f, lastFiltP)) { filtEnv.setParameters (f); lastFiltP = f; }
    }

    static inline float shape (int b, float ph)
    {
        using MC = juce::MathConstants<float>;
        switch (b)
        {
            case 0:  return std::sin (MC::twoPi * ph);                                       // A: sine
            case 1:  { float t = ph + 0.25f; t -= std::floor (t); return 1.0f - 4.0f * std::abs (t - 0.5f); } // C: triangle
            case 2:  { float t = ph + 0.5f;  t -= std::floor (t); return 2.0f * t - 1.0f; } // G: ramp
            default: return ph < 0.5f ? 0.8f : -0.8f;                                       // T: pulse
        }
    }

    // Writes a new band-limited single cycle derived from the strand into the
    // "next" table and starts a short crossfade. Called at control rate only.
    void buildTable (bool immediate)
    {
        const int N = juce::jmax (1, strand.len);
        const int unit = juce::jmax (1, motifLen);
        const float unitsPerCycle = (float) N / (float) unit;   // fractional after frameshifts
        float* dst = immediate ? tabCur : tabNext;

        if (xfading)                                   // finish a crossfade still in flight
        {
            std::memcpy (tabCur, tabNext, sizeof (float) * kTable);
            xfade = 1.0f; xfading = false;
        }
        builtFocus = focus; builtContrast = contrast;

        for (int i = 0; i < kTable; ++i)
        {
            const float ph = (float) i / (float) kTable;
            const int seg = juce::jmin (N - 1, (int) (ph * (float) N));
            const int b = strand.base[(size_t) seg];
            // global view: each base colours its slice of one smooth cycle
            const float global = shape (b, ph);
            // focused view: each repeat unit becomes a micro-cycle -> a formant near repeats x f0
            float u = ph * unitsPerCycle; u -= std::floor (u);
            const float local = shape (b, u);
            const float tone = global + (local - global) * focus;
            const float sine = std::sin (juce::MathConstants<float>::twoPi * ph);
            fftBuf[(size_t) i] = sine + (tone - sine) * contrast;
        }

        // band-limit: keep harmonics below ~Nyquist for the current pitch (+ bend headroom)
        const float noteHz = 440.0f * std::pow (2.0f, (playPitch + 3.0f - 69.0f) / 12.0f);
        tableMaxFreq = noteHz;
        const int maxH = juce::jlimit (1, kTable / 2 - 1, (int) (0.45f * sr / juce::jmax (8.0f, noteHz)));
        std::fill (fftBuf.begin() + kTable, fftBuf.end(), 0.0f);
        fft->performRealOnlyForwardTransform (fftBuf.data(), true);
        fftBuf[0] = fftBuf[1] = 0.0f;                                      // DC
        for (int h = maxH + 1; h <= kTable / 2; ++h) { fftBuf[(size_t) (2 * h)] = 0; fftBuf[(size_t) (2 * h + 1)] = 0; }
        for (int h = kTable / 2 + 1; h < kTable; ++h) { fftBuf[(size_t) (2 * h)] = 0; fftBuf[(size_t) (2 * h + 1)] = 0; }
        fft->performRealOnlyInverseTransform (fftBuf.data());
        for (int i = 0; i < kTable; ++i) dst[i] = fftBuf[(size_t) i];

        if (norm <= 0.0f)                                              // level reference per note
        {
            float rms = 0; for (int i = 0; i < kTable; ++i) rms += dst[i] * dst[i];
            rms = std::sqrt (rms / kTable);
            norm = rms > 1.0e-4f ? 0.5f / rms : 1.0f;
            norm = juce::jmin (norm, 1.2f);
        }

        if (immediate) { std::memcpy (tabNext, tabCur, sizeof (float) * kTable); xfade = 1.0f; xfading = false; }
        else { xfade = 0.0f; xfading = true; }
    }

    float sr = 44100.0f; juce::dsp::FFT* fft = nullptr; int voiceIndex = 0;
    juce::Random rng;
    juce::ADSR ampEnv, filtEnv;
    SVF f1, f2;
    Strand strand;
    uint8_t motif[8] {}; int motifLen = 2, motifIndex = -1, repeatCount = 0, refLen = 0;

    std::array<float, kTable> tabA {}, tabB {};
    float* tabCur = tabA.data(); float* tabNext = tabB.data();
    std::array<float, kTable * 2> fftBuf {};
    float xfade = 1.0f, norm = 1.0f, tableMaxFreq = 1.0f;
    float focus = 0.45f, contrast = 0.6f;
    bool dirty = false, xfading = false;
    float builtFocus = -1.0f, builtContrast = -1.0f;

    bool active = false, releasing = false;
    float velSm = -1.0f;
    juce::ADSR::Parameters lastAmpP { -1.0f, -1.0f, -1.0f, -1.0f }, lastFiltP { -1.0f, -1.0f, -1.0f, -1.0f };
    int note = 60; float vel = 0.8f, aftertouch = 0.0f, noteRand = 0.0f;
    float targetPitch = 60, currentPitch = 60, playPitch = 60;
    float phase = 0, subPhase = 0, phaseU = 0.33f, phaseD = 0.71f;
    float lastFiltEnv = 0, lastAmp = 0, duck = 1.0f;
    bool arrested = false; float arrestTimer = 0, refractory = 0;
    float reporter = 0.0f; int frameOffset = 0;
    juce::uint32 startStamp = 0;
};
