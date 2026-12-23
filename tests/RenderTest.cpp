// Offline test tool: renders every factory preset to WAV, checks for NaN/clipping,
// and (optionally) writes a PNG snapshot of the editor.
//   MksRenderTest <outDir> [--snapshot]
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/Presets.h"

// Counts every heap allocation in the process, so processBlock can be checked
// for allocations on the audio thread.
static std::atomic<long> gAllocs { 0 };
void* operator new (std::size_t n) { gAllocs.fetch_add (1, std::memory_order_relaxed); return std::malloc (n ? n : 1); }
void* operator new[] (std::size_t n) { gAllocs.fetch_add (1, std::memory_order_relaxed); return std::malloc (n ? n : 1); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

static void addNote (juce::MidiBuffer& mb, int pos, int note, float vel, bool on)
{
    mb.addEvent (on ? juce::MidiMessage::noteOn (1, note, vel) : juce::MidiMessage::noteOff (1, note), pos);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    const bool snapshot = argc > 2 && juce::String (argv[2]) == "--snapshot";
    outDir.createDirectory();

    const double sr = 48000.0; const int bs = 256;
    MikroProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, bs);
    proc.prepareToPlay (sr, bs);

    // score: chord (2.5 s), then an 8-note phrase, mod wheel sweep at the end
    struct Ev { double t; int note; float vel; bool on; int cc = -1; int ccVal = 0; };
    std::vector<Ev> score;
    for (int n : { 48, 55, 60, 64 }) { score.push_back ({ 0.0, n, 0.8f, true }); score.push_back ({ 2.5, n, 0, false }); }
    const int mel[] = { 60, 63, 67, 70, 72, 70, 67, 65 };
    for (int i = 0; i < 8; ++i) { const double t = 3.0 + i * 0.3; score.push_back ({ t, mel[i], 0.5f + 0.06f * (float) i, true }); score.push_back ({ t + 0.25, mel[i], 0, false }); }
    score.push_back ({ 5.6, 57, 0.9f, true });
    for (int k = 0; k <= 20; ++k) score.push_back ({ 5.6 + k * 0.1, -1, 0, false, 1, k * 6 });
    score.push_back ({ 8.0, 57, 0, false });
    const double total = 10.0;

    // --- the cost of rendering with a Tune offset should not depend on the offset
    int tuneFailures = 0;
    {
        auto bench = [&] (int tuneSemis)
        {
            proc.loadFactoryPreset (0);
            proc.prepareToPlay (sr, bs);
            if (auto* tp = proc.apvts.getParameter (PID::tune))
                tp->setValueNotifyingHost (tp->convertTo0to1 ((float) tuneSemis));
            const int totalS = (int) (4.0 * sr);
            juce::MidiBuffer on; addNote (on, 0, 60, 0.8f, true);
            const auto t0 = juce::Time::getHighResolutionTicks();
            for (int pos = 0; pos < totalS; pos += bs)
            {
                juce::AudioBuffer<float> b (2, bs); b.clear();
                juce::MidiBuffer mb; if (pos == 0) mb = on;
                proc.processBlock (b, mb);
            }
            return juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
        };
        const double a = bench (0), b = bench (12), c = bench (-12);
        const double up = b / juce::jmax (1.0e-6, a), down = c / juce::jmax (1.0e-6, a);
        printf ("tune cost: 0 = %.3f s | +12 = %.3f s (%.2fx) | -12 = %.3f s (%.2fx)\n", a, b, up, c, down);
        // Guards the band-limit trigger in Voice::render. If it stops following the
        // sounding pitch, a transposed voice rebuilds its wavetable every control
        // block; that regression measured ~18x here before it was fixed in 1.3.
        if (up > 3.0 || down > 3.0) { printf ("  FAIL: transposed voices are rebuilding their wavetable\n"); ++tuneFailures; }
    }

    int failures = tuneFailures;
    const auto& presets = factoryPresets();
    for (int pi = 0; pi < (int) presets.size(); ++pi)
    {
        proc.loadFactoryPreset (pi);
        proc.prepareToPlay (sr, bs);   // reset voices & FX between presets
        juce::AudioBuffer<float> out (2, (int) (total * sr));
        out.clear();
        const int totalSamples = out.getNumSamples();
        float repMax = 0, repSum = 0; int repN = 0;
        for (int pos = 0; pos < totalSamples; pos += bs)
        {
            const int n = juce::jmin (bs, totalSamples - pos);
            juce::AudioBuffer<float> buf (2, n);
            juce::MidiBuffer mb;
            for (auto& e : score)
            {
                const int s = (int) (e.t * sr);
                if (s >= pos && s < pos + n)
                {
                    if (e.cc >= 0) mb.addEvent (juce::MidiMessage::controllerEvent (1, e.cc, e.ccVal), s - pos);
                    else addNote (mb, s - pos, e.note, e.vel, e.on);
                }
            }
            proc.processBlock (buf, mb);
            { const float r = proc.display.reporter.load();
              repMax = juce::jmax (repMax, r); repSum += r; ++repN; }
            for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, n);
        }
        float peak = 0; double rms = 0; bool nan = false;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < totalSamples; ++i)
            {
                const float v = out.getSample (c, i);
                if (! std::isfinite (v)) nan = true;
                peak = juce::jmax (peak, std::abs (v)); rms += (double) v * v;
            }
        rms = std::sqrt (rms / (2.0 * totalSamples));
        const bool ok = ! nan && peak > 0.01f && peak <= 1.0f && rms > 0.002;
        if (! ok) ++failures;
        std::printf ("%-20s peak %.3f  rms %.4f  reporter max %.2f avg %.2f  %s\n",
                     presets[(size_t) pi].name, peak, rms, repMax, repSum / juce::jmax (1, repN),
                     ok ? "OK" : (nan ? "NaN!" : "CHECK"));

        auto file = outDir.getChildFile (juce::String (pi + 1).paddedLeft ('0', 2) + "_" + juce::File::createLegalFileName (presets[(size_t) pi].name).replace (" ", "_") + ".wav");
        file.deleteFile();
        juce::WavAudioFormat wav;
        if (auto os = std::unique_ptr<juce::OutputStream> (file.createOutputStream()))
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), sr, 2, 24, {}, 0)))
            {
                os.release();
                w->writeFromAudioSampleBuffer (out, 0, totalSamples);
            }
    }

    // ---- self-tests: MIDI learn, state round trip, user preset ----------------
    {
        proc.loadFactoryPreset (0);
        auto& params = proc.getParameters();
        int cutoffIdx = -1;
        for (int k = 0; k < params.size(); ++k)
            if (auto* pp = dynamic_cast<juce::AudioProcessorParameterWithID*> (params[k])) if (pp->paramID == "cutoff") cutoffIdx = k;
        proc.startMidiLearn (cutoffIdx);
        juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer mb;
        mb.addEvent (juce::MidiMessage::controllerEvent (1, 20, 0), 0);
        proc.processBlock (buf, mb);
        const bool learnOk = proc.getCcForParam (cutoffIdx) == 20 && params[cutoffIdx]->getValue() < 0.001f;
        juce::MemoryBlock state; proc.getStateInformation (state);
        proc.loadFactoryPreset (5);
        proc.clearMidiForParam (cutoffIdx);
        proc.setStateInformation (state.getData(), (int) state.getSize());
        const bool stateOk = proc.getCcForParam (cutoffIdx) == 20 && params[cutoffIdx]->getValue() < 0.001f
                             && proc.getPresetName() == "Reference Strand";
        const bool saveOk = proc.saveUserPreset ("Selftest Preset", "temp");
        proc.loadFactoryPreset (3);
        bool loadOk = false;
        for (auto& f : proc.getUserPresetFiles())
            if (f.getFileNameWithoutExtension() == "Selftest Preset") { loadOk = proc.loadUserPreset (f) && params[cutoffIdx]->getValue() < 0.001f; f.deleteFile(); }
        std::printf ("selftest: midi-learn %s, state %s, preset save %s, preset load %s\n",
                     learnOk ? "OK" : "FAIL", stateOk ? "OK" : "FAIL", saveOk ? "OK" : "FAIL", loadOk ? "OK" : "FAIL");
        if (! (learnOk && stateOk && saveOk && loadOk)) ++failures;
        proc.clearMidiForParam (cutoffIdx);
    }

    // ---- a mono output bus must still get the effects chain and the Level knob
    {
        MikroProcessor m;
        m.setPlayConfigDetails (0, 1, sr, bs);
        m.prepareToPlay (sr, bs);
        m.loadFactoryPreset (0);
        auto render = [&] (float levelDb)
        {
            if (auto* lp = m.apvts.getParameter (PID::level))
                lp->setValueNotifyingHost (lp->convertTo0to1 (levelDb));
            m.prepareToPlay (sr, bs);
            float peak = 0; bool finite = true;
            for (int pos = 0; pos < (int) (1.5 * sr); pos += bs)
            {
                juce::AudioBuffer<float> b (1, bs); b.clear();
                juce::MidiBuffer mb;
                if (pos == 0) addNote (mb, 0, 60, 0.9f, true);
                m.processBlock (b, mb);
                const auto* d = b.getReadPointer (0);
                const bool settled = pos > (int) (0.3 * sr);   // past the master-gain ramp
                for (int k = 0; k < bs; ++k)
                {
                    if (! std::isfinite (d[k])) finite = false;
                    if (settled) peak = juce::jmax (peak, std::abs (d[k]));
                }
            }
            return finite ? peak : -1.0f;
        };
        const float loud = render (0.0f), quiet = render (-24.0f);
        // Audible at all, never past the safety clip, and the Level knob has to bite.
        const bool monoOk = loud > 0.05f && loud <= 1.0f && quiet > 0.0f && quiet < loud * 0.3f;
        std::printf ("selftest: mono bus %s (peak %.3f at 0 dB, %.3f at -24 dB)\n",
                     monoOk ? "OK" : "FAIL", loud, quiet);
        if (! monoOk) ++failures;
    }

    // ===================== v1.3.1 regression tests ===========================
    std::printf ("\n--- v1.3.1 regression tests ---\n");
    auto chk = [&failures] (bool ok, const char* what, const juce::String& detail)
    {
        std::printf ("  %-46s %-30s %s\n", what, detail.toRawUTF8(), ok ? "OK" : "FAIL");
        if (! ok) ++failures;
    };
    auto sp = [] (MikroProcessor& pr, const char* id, float v)
    {
        if (auto* pp = pr.apvts.getParameter (id)) pp->setValueNotifyingHost (pp->convertTo0to1 (v));
    };
    struct Mev { double t; juce::MidiMessage m; };
    auto renderMono = [&] (MikroProcessor& pr, std::vector<Mev> evs, double seconds)
    {
        const int total = (int) (seconds * sr);
        std::vector<float> out ((size_t) total, 0.0f);
        for (int pos = 0; pos < total; pos += bs)
        {
            const int nn = juce::jmin (bs, total - pos);
            juce::AudioBuffer<float> b (2, bs); b.clear();
            juce::MidiBuffer mb;
            for (auto& e : evs) { const int sidx = (int) (e.t * sr); if (sidx >= pos && sidx < pos + nn) mb.addEvent (e.m, sidx - pos); }
            pr.processBlock (b, mb);
            for (int k = 0; k < nn; ++k) out[(size_t) (pos + k)] = 0.5f * (b.getSample (0, k) + b.getSample (1, k));
        }
        return out;
    };
    auto winPeak = [] (const std::vector<float>& x, int from, int len)
    {
        float m = 0.0f;
        for (int i = juce::jmax (0, from); i < juce::jmin ((int) x.size(), from + len); ++i) m = juce::jmax (m, std::abs (x[(size_t) i]));
        return m;
    };
    // The waveform has a slope of its own (about 0.014 per sample for a 261 Hz
    // tone at this level), so an absolute threshold would be meaningless. Compare
    // the steepest step across an event with the steepest step while the same
    // note simply sounds.
    auto maxStep = [] (const std::vector<float>& x, double fromSec, double toSec, double sr2)
    {
        float m = 0.0f;
        for (int i = juce::jmax (1, (int) (fromSec * sr2)); i < juce::jmin ((int) x.size(), (int) (toSec * sr2)); ++i)
            m = juce::jmax (m, std::abs (x[(size_t) i] - x[(size_t) i - 1]));
        return m;
    };
    auto dB = [] (float g) { return juce::String (juce::Decibels::gainToDecibels (juce::jmax (1.0e-9f, g)), 1) + " dBFS"; };
    auto dryInit = [&] (MikroProcessor& pr)
    {
        pr.setPlayConfigDetails (0, 2, sr, bs); pr.prepareToPlay (sr, bs);
        pr.loadFactoryPreset (24);                                    // Init
        sp (pr, PID::chorus, 0.0f); sp (pr, PID::dmix, 0.0f); sp (pr, PID::rmix, 0.0f);
        sp (pr, PID::drive, 0.0f); sp (pr, PID::velsens, 0.0f);
        sp (pr, PID::slip, 0.0f); sp (pr, PID::mismatch, 0.0f); sp (pr, PID::stress, 0.0f);
    };
    // time from note off until the tail is 60 dB below the level it had when released
    auto tailSeconds = [&] (const std::vector<float>& x, int offIdx, double maxLen)
    {
        const int w = (int) (0.01 * sr);
        const float p0 = winPeak (x, offIdx - w * 2, w * 2);
        for (int i = offIdx; i + w < (int) x.size(); i += w)
            if (winPeak (x, i, w) < p0 * 1.0e-3f) return (double) (i - offIdx) / sr;
        return maxLen;
    };

    // 1) release time must follow the release knob at every sustain level
    {
        double worstErr = 0.0; float worstStep = 0.0f;
        for (float sus : { 0.0f, 0.05f, 0.1f, 0.3f, 0.5f, 0.8f, 1.0f })
        {
            MikroProcessor pr; dryInit (pr);
            sp (pr, PID::aA, 0.005f); sp (pr, PID::aD, 1.0f); sp (pr, PID::aS, sus); sp (pr, PID::aR, 1.0f);
            const double hold = 0.2, len = 25.0;
            auto x = renderMono (pr, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) },
                                       { hold, juce::MidiMessage::noteOff (1, 60) } }, len);
            const int off = (int) (hold * sr);
            const double tRel = tailSeconds (x, off, len - hold);
            const float evt = maxStep (x, hold - 0.005, hold + 0.05, sr);
            const float ref = juce::jmax (1.0e-6f, maxStep (x, hold - 0.15, hold - 0.05, sr));
            worstErr = juce::jmax (worstErr, std::abs (tRel - 1.0));
            worstStep = juce::jmax (worstStep, evt / ref);
            std::printf ("    sustain %3.0f %%   release %6.2f s (set 1.00)   step at note off %.2fx the waveform's own\n",
                         sus * 100.0f, tRel, evt / ref);
        }
        chk (worstErr < 0.45, "1) release time follows the release knob", "worst error " + juce::String (worstErr, 2) + " s");
        chk (worstStep < 1.6f, "1) no click at note off", juce::String (worstStep, 2) + "x the waveform's own step");
    }

    // 2) no stuck notes when the voice mode changes, and CC121 clears the pedal
    {
        MikroProcessor pr; dryInit (pr);
        sp (pr, PID::aR, 0.3f); sp (pr, PID::vmode, 0.0f);
        renderMono (pr, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) },
                          { 0.0, juce::MidiMessage::noteOn (1, 64, 0.8f) },
                          { 0.0, juce::MidiMessage::noteOn (1, 67, 0.8f) } }, 1.0);
        sp (pr, PID::vmode, 1.0f);                                   // poly -> mono while held
        auto x = renderMono (pr, { { 0.05, juce::MidiMessage::noteOff (1, 60) },
                                   { 0.06, juce::MidiMessage::noteOff (1, 64) },
                                   { 0.07, juce::MidiMessage::noteOff (1, 67) } }, 6.0);
        chk (winPeak (x, (int) (5.0 * sr), (int) (1.0 * sr)) < 1.0e-4f,
             "2) no stuck notes after poly -> mono", dB (winPeak (x, (int) (5.0 * sr), (int) (1.0 * sr))));
    }
    {
        MikroProcessor pr; dryInit (pr);
        sp (pr, PID::aR, 0.3f);
        auto x = renderMono (pr, { { 0.0, juce::MidiMessage::controllerEvent (1, 64, 127) },
                                   { 0.1, juce::MidiMessage::noteOn (1, 60, 0.8f) },
                                   { 0.5, juce::MidiMessage::noteOff (1, 60) },
                                   { 1.0, juce::MidiMessage::controllerEvent (1, 121, 0) } }, 6.0);
        chk (winPeak (x, (int) (5.0 * sr), (int) (1.0 * sr)) < 1.0e-4f,
             "2) CC121 releases notes held by the pedal", dB (winPeak (x, (int) (5.0 * sr), (int) (1.0 * sr))));
    }

    {
        MikroProcessor pr; dryInit (pr);
        sp (pr, PID::aR, 0.3f);
        auto x = renderMono (pr, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) },
                                   { 0.0, juce::MidiMessage::noteOn (1, 64, 0.8f) },
                                   { 0.5, juce::MidiMessage::controllerEvent (1, 123, 0) } }, 6.0);
        chk (winPeak (x, (int) (5.0 * sr), (int) (1.0 * sr)) < 1.0e-4f,
             "2) CC123 stops every sounding note", dB (winPeak (x, (int) (5.0 * sr), (int) (1.0 * sr))));
    }

    // 3) an effect turned down must not keep its old tail for later
    {
        auto stale = [&] (const char* mixId, float on, const char* what)
        {
            MikroProcessor pr; dryInit (pr);
            sp (pr, mixId, on); sp (pr, PID::rsize, 0.9f); sp (pr, PID::aR, 0.3f);
            renderMono (pr, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.9f) } }, 1.5);
            sp (pr, mixId, 0.0f);                                     // turned down while still sounding
            renderMono (pr, { { 0.05, juce::MidiMessage::noteOff (1, 60) } }, 6.0);
            sp (pr, mixId, on);
            auto x = renderMono (pr, {}, 1.0);
            chk (winPeak (x, 0, (int) x.size()) < 1.0e-3f, what, dB (winPeak (x, 0, (int) x.size())));
        };
        stale (PID::rmix, 0.8f, "3) reverb tail does not come back");
        stale (PID::chorus, 0.9f, "3) chorus buffer does not come back");
    }

    // 5) retriggering a held note with a new velocity must not click
    {
        MikroProcessor pr; dryInit (pr);
        sp (pr, PID::velsens, 1.0f); sp (pr, PID::aA, 0.005f); sp (pr, PID::aD, 2.0f);
        sp (pr, PID::aS, 1.0f); sp (pr, PID::aR, 1.0f);
        auto x = renderMono (pr, { { 0.0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 25) },
                                   { 1.0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 127) } }, 1.5);
        const float evt = maxStep (x, 0.98, 1.02, sr);
        const float ref = juce::jmax (1.0e-6f, maxStep (x, 1.10, 1.25, sr));   // same note, settled at the new level
        chk (evt / ref < 1.3f, "5) no click when velocity changes on a held note",
             juce::String (evt / ref, 2) + "x the waveform's own step");
    }

    // 6) two instances must not mutate in lockstep
    {
        MikroProcessor a, b; dryInit (a); dryInit (b);
        for (auto* pr : { &a, &b }) { sp (*pr, PID::slip, 0.6f); sp (*pr, PID::mismatch, 0.4f); sp (*pr, PID::stress, 0.4f); }
        auto xa = renderMono (a, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) } }, 3.0);
        auto xb = renderMono (b, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) } }, 3.0);
        double d = 0.0;
        for (size_t i = 0; i < xa.size(); ++i) d = juce::jmax (d, (double) std::abs (xa[i] - xb[i]));
        chk (d > 1.0e-5, "6) two instances drift apart", "max difference " + juce::String (d, 6));

#if MKS_HAS_TEST_SEED
        MikroProcessor c, e; dryInit (c); dryInit (e);
        for (auto* pr : { &c, &e }) { sp (*pr, PID::slip, 0.6f); sp (*pr, PID::mismatch, 0.4f); sp (*pr, PID::stress, 0.4f); pr->setTestSeed (1234); }
        auto xc = renderMono (c, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) } }, 2.0);
        auto xe = renderMono (e, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) } }, 2.0);
        double ds = 0.0;
        for (size_t i = 0; i < xc.size(); ++i) ds = juce::jmax (ds, (double) std::abs (xc[i] - xe[i]));
        chk (ds == 0.0, "6) an explicit test seed is reproducible", "max difference " + juce::String (ds, 9));

        juce::MemoryBlock st; c.getStateInformation (st);
        MikroProcessor f2; dryInit (f2); f2.setStateInformation (st.getData(), (int) st.getSize());
        f2.prepareToPlay (sr, bs);
        auto xf = renderMono (f2, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.8f) } }, 2.0);
        double dsf = 0.0;
        for (size_t i = 0; i < xc.size(); ++i) dsf = juce::jmax (dsf, (double) std::abs (xc[i] - xf[i]));
        chk (dsf > 1.0e-5, "6) the seed does not travel in the saved state", "max difference " + juce::String (dsf, 6));
#endif
    }

    // 7) the reported tail must cover echo feedback and reverb
    {
        MikroProcessor pr; dryInit (pr);
        sp (pr, PID::dmix, 0.6f); sp (pr, PID::dfb, 0.95f); sp (pr, PID::dtime, 1.5f);
        sp (pr, PID::rmix, 0.6f); sp (pr, PID::rsize, 0.9f); sp (pr, PID::aR, 2.0f);
        auto x = renderMono (pr, { { 0.0, juce::MidiMessage::noteOn (1, 60, 0.9f) },
                                   { 1.0, juce::MidiMessage::noteOff (1, 60) } }, 60.0);
        const double measured = tailSeconds (x, (int) (1.0 * sr), 59.0);
        const double reported = pr.getTailLengthSeconds();
        std::printf ("    measured tail %.1f s, reported %.1f s\n", measured, reported);
        chk (reported >= juce::jmin (measured, 30.0) * 0.8 && reported <= 30.0,
             "7) reported tail covers echo and reverb",
             juce::String (reported, 1) + " s vs " + juce::String (measured, 1) + " s measured");

        MikroProcessor dry; dryInit (dry); sp (dry, PID::aR, 2.0f);
        chk (dry.getTailLengthSeconds() >= 2.0 && dry.getTailLengthSeconds() <= 6.0,
             "7) a dry patch is not reported as a long tail", juce::String (dry.getTailLengthSeconds(), 1) + " s");
    }

    // 9) the audio thread must not allocate
    {
        MikroProcessor pr; dryInit (pr);
        juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer mb;
        addNote (mb, 0, 60, 0.8f, true);
        pr.processBlock (b, mb);                       // first block: warm up
        mb.clear();
        for (int k = 0; k < 20; ++k) { b.clear(); pr.processBlock (b, mb); }   // settle
        const long before = gAllocs.load();
        for (int k = 0; k < 50; ++k) { b.clear(); pr.processBlock (b, mb); }
        const double per = (double) (gAllocs.load() - before) / 50.0;
        std::printf ("    %.1f allocations per processBlock (%d samples)\n", per, bs);
        chk (per < 1.0, "9) processBlock does not allocate", juce::String (per, 1) + " per block");
    }

    // 8) pluginval level 10: a raw value set on a bool parameter must survive a
    //    state round trip, even when it does not land on 0 or 1
    {
        MikroProcessor pr; dryInit (pr);
        auto* inh = pr.apvts.getParameter (PID::inherit);
        inh->setValueNotifyingHost (0.28f);
        const float before = inh->getValue();
        juce::MemoryBlock st; pr.getStateInformation (st);
        inh->setValueNotifyingHost (1.0f);
        pr.setStateInformation (st.getData(), (int) st.getSize());
        const float after = inh->getValue();
        chk (std::abs (after - before) < 1.0e-6f, "8) Inherit restored on setStateInformation",
             juce::String (before, 3) + " -> " + juce::String (after, 3));
    }

    if (snapshot)
    {
        proc.loadFactoryPreset (23);  // Reporter Gate
        proc.prepareToPlay (sr, bs);
        juce::MidiBuffer mb; addNote (mb, 0, 55, 0.8f, true); addNote (mb, 0, 62, 0.8f, true);
        // play until the reporter is clearly expressing, so the snapshot shows it
        for (int i = 0; i < (int) (30.0 * sr / bs); ++i)
        {
            juce::AudioBuffer<float> buf (2, bs);
            proc.processBlock (buf, mb); mb.clear();
            if (i > (int) (1.5 * sr / bs) && proc.display.reporter.load() > 0.75f) break;
        }
        std::printf ("snapshot reporter = %.2f, frame +%d\n",
                     proc.display.reporter.load(), proc.display.frameOffset.load());
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1240, 880);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        auto f = outDir.getChildFile ("gui_snapshot.png"); f.deleteFile();
        if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
        std::printf ("snapshot written: %s\n", f.getFullPathName().toRawUTF8());
    }
    proc.releaseResources();
    return failures == 0 ? 0 : 1;
}
