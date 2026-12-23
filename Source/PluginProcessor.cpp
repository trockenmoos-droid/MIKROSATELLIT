#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

MikroProcessor::MikroProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (auto& c : ccMap) c.store (-1);
    fft = std::make_unique<juce::dsp::FFT> (11);   // 2048
    cacheRawPointers();
    presetDescription = factoryPresets()[0].description;
}

bool MikroProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void MikroProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    for (int i = 0; i < kVoices; ++i) voices[(size_t) i].prepare (sampleRate, fft.get(), i, instanceSeed);
    chorusIdle = reverbIdle = true; lastVmode = -1;

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
    chorus.prepare (spec);
    chorus.setRate (0.33f); chorus.setDepth (0.3f); chorus.setCentreDelay (8.0f); chorus.setFeedback (0.1f);
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    delayBuf.setSize (2, (int) (sampleRate * 2.0) + 8);
    delayBuf.clear(); delayWrite = 0;
    monoScratch.setSize (2, juce::jmax (1, samplesPerBlock), false, false, true);
    masterGain.reset (sampleRate, 0.05);
    stackSize = 0; sustain = false; lastNote = -1;
    gm = {};                                         // reset wheel / bend / pressure
}

// -----------------------------------------------------------------------------
void MikroProcessor::cacheRawPointers()
{
    // The paramID strings belong to the parameters and outlive this map, so the
    // views stay valid.
    rawPtrs.clear();
    rawPtrs.reserve (256);
    for (auto* p : getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
            rawPtrs.emplace (std::string_view (withId->paramID.toRawUTF8()),
                             apvts.getRawParameterValue (withId->paramID));
}

void MikroProcessor::readParams()
{
    auto v = [this] (const char* id) { return rp (id)->load(); };
    auto i = [this] (const char* id) { return juce::roundToInt (rp (id)->load()); };

    P.motif = i (PID::motif); P.repeats = i (PID::repeats);
    P.focus = v (PID::focus); P.contrast = v (PID::contrast); P.tune = (float) i (PID::tune); P.fine = v (PID::fine);
    P.sub = v (PID::sub); P.noise = v (PID::noise); P.spread = v (PID::spread);
    P.slip = v (PID::slip); P.mismatch = v (PID::mismatch); P.stress = v (PID::stress);
    P.fidelity = v (PID::fidelity); P.inherit = v (PID::inherit) > 0.5f; P.hold = v (PID::hold) > 0.5f;
    P.repair = v (PID::repair); P.checkpoint = v (PID::checkpoint); P.arrest = v (PID::arrest); P.depth = v (PID::depth);
    P.repframe = i (PID::repframe); P.reprise = v (PID::reprise); P.repfall = v (PID::repfall);
    P.fmode = i (PID::fmode); P.cutoff = v (PID::cutoff); P.reso = v (PID::reso); P.fenv = v (PID::fenv);
    P.fkey = v (PID::fkey); P.fvel = v (PID::fvel);
    P.fA = v (PID::fA); P.fD = v (PID::fD); P.fS = v (PID::fS); P.fR = v (PID::fR);
    P.aA = v (PID::aA); P.aD = v (PID::aD); P.aS = v (PID::aS); P.aR = v (PID::aR); P.velsens = v (PID::velsens);
    for (int s = 0; s < kNumModSlots; ++s)
    {
        P.msrc[s] = i (PID::msrc (s)); P.mdst[s] = i (PID::mdst (s)); P.mamt[s] = v (PID::mamt (s));
    }
    P.glide = v (PID::glide); P.bend = i (PID::bend); P.width = v (PID::width);
}

float MikroProcessor::nextLfo (int numSamples, int offset)
{
    const int shape = juce::roundToInt (rp (PID::lfoshape)->load());
    const int sync  = juce::roundToInt (rp (PID::lfosync)->load());
    bool wrapped = false;
    if (sync > 0)
    {
        const double beats = lfoSyncBeats (sync);
        if (hostPlaying)
        {
            // lock the phase to the host's musical position
            const double ppq = hostPpq + (double) offset / sr * hostBpm / 60.0;
            const double ph = ppq / beats;
            const float newPhase = (float) (ph - std::floor (ph));
            wrapped = newPhase < lfoPhase;
            lfoPhase = newPhase;
        }
        else
        {
            lfoPhase += (float) (hostBpm / 60.0 / beats) * (float) numSamples / (float) sr;
            while (lfoPhase >= 1.0f) { lfoPhase -= 1.0f; wrapped = true; }
        }
    }
    else
    {
        const float rate = rp (PID::lforate)->load();
        lfoPhase += rate * (float) numSamples / (float) sr;
        while (lfoPhase >= 1.0f) { lfoPhase -= 1.0f; wrapped = true; }
    }
    if (wrapped) { lfoHold = lfoRng.nextFloat() * 2.0f - 1.0f; lfoDriftA = lfoDriftB; lfoDriftB = lfoRng.nextFloat() * 2.0f - 1.0f; }
    const float p = lfoPhase;
    switch (shape)
    {
        case 0: return std::sin (juce::MathConstants<float>::twoPi * p);
        case 1: return 1.0f - 4.0f * std::abs (p - 0.5f);
        case 2: return 2.0f * p - 1.0f;
        case 3: return p < 0.5f ? 1.0f : -1.0f;
        case 4: return lfoHold;
        default: { const float t = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * p);
                   return lfoDriftA + (lfoDriftB - lfoDriftA) * t; }
    }
}

// -----------------------------------------------------------------------------
//  Voice allocation
// -----------------------------------------------------------------------------
void MikroProcessor::noteOn (int note, float velocity)
{
    const int mode = juce::roundToInt (rp (PID::vmode)->load());

    // restart lineage when the reference changes
    if (P.motif != lineageMotif || P.repeats != lineageRepeats || ! P.inherit)
    { lineage.len = 0; lineage.numOps = 0; lineageMotif = P.motif; lineageRepeats = P.repeats; }
    const Strand* lin = (P.inherit && lineage.len > 0) ? &lineage : nullptr;

    if (mode == 0)    // poly
    {
        Voice* target = nullptr;
        for (auto& v : voices) if (v.isActive() && v.getNote() == note) { target = &v; break; }
        if (target == nullptr) for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
        if (target == nullptr)
        {
            float best = 1e9f;   // steal: quietest releasing voice, else oldest
            for (auto& v : voices) if (v.isReleasing() && v.getLevel() < best) { best = v.getLevel(); target = &v; }
            if (target == nullptr)
            {
                juce::uint32 oldest = std::numeric_limits<juce::uint32>::max();
                for (auto& v : voices) if (v.getAge() < oldest) { oldest = v.getAge(); target = &v; }
            }
        }
        target->start (note, velocity, (float) lastNote, P, lin, ++stamp, true);
    }
    else              // mono / legato
    {
        // push onto note stack
        for (int k = 0; k < stackSize; ++k) if (noteStack[(size_t) k] == note) { std::memmove (&noteStack[(size_t) k], &noteStack[(size_t) k + 1], sizeof (int) * (size_t) (stackSize - k - 1)); --stackSize; break; }
        if (stackSize < 128) noteStack[(size_t) stackSize++] = note;

        auto& v = voices[0];
        if (mode == 2 && v.isActive() && ! v.isReleasing()) v.glideTo (note);
        else v.start (note, velocity, (float) lastNote, P, lin, ++stamp, true);
    }
    lastNote = note;
}

void MikroProcessor::noteOff (int note)
{
    const int mode = juce::roundToInt (rp (PID::vmode)->load());
    if (mode == 0)
    {
        for (auto& v : voices)
            if (v.isActive() && ! v.isReleasing() && v.getNote() == note)
            {
                if (sustain) v.sustained = true; else v.stop (true);
            }
        return;
    }

    for (int k = 0; k < stackSize; ++k)
        if (noteStack[(size_t) k] == note) { std::memmove (&noteStack[(size_t) k], &noteStack[(size_t) k + 1], sizeof (int) * (size_t) (stackSize - k - 1)); --stackSize; break; }

    auto& v = voices[0];
    if (! v.isActive() || v.isReleasing()) return;
    if (stackSize > 0) { if (v.getNote() == note) { v.glideTo (noteStack[(size_t) stackSize - 1]); lastNote = noteStack[(size_t) stackSize - 1]; } }
    else if (sustain) v.sustained = true;
    else v.stop (true);
}

void MikroProcessor::allNotesOff (bool tails)
{
    for (auto& v : voices) v.stop (tails);
    stackSize = 0;
}

void MikroProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn()) { noteOn (m.getNoteNumber(), m.getFloatVelocity()); return; }
    if (m.isNoteOff()) { noteOff (m.getNoteNumber()); return; }
    if (m.isPitchWheel()) { gm.bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f; return; }
    if (m.isChannelPressure()) { gm.aftertouch = (float) m.getChannelPressureValue() / 127.0f; return; }
    if (m.isAftertouch())
    {
        for (auto& v : voices) if (v.isActive() && v.getNote() == m.getNoteNumber()) v.setAftertouch ((float) m.getAfterTouchValue() / 127.0f);
        return;
    }
    if (m.isAllNotesOff() || m.isAllSoundOff()) { allNotesOff (! m.isAllSoundOff()); return; }
    if (m.isController())
    {
        const int cc = m.getControllerNumber(), val = m.getControllerValue();
        // MIDI learn takes priority
        const int learn = learnIndex.load();
        if (learn >= 0)
        {
            for (auto& c : ccMap) if (c.load() == learn) c.store (-1);
            ccMap[(size_t) cc].store (learn);
            learnIndex.store (-1);
        }
        const int mapped = ccMap[(size_t) cc].load();
        if (mapped >= 0)
        {
            auto& params = getParameters();
            if (mapped < params.size()) params[mapped]->setValueNotifyingHost ((float) val / 127.0f);
        }
        if (cc == 1) gm.wheel = (float) val / 127.0f;
        if (cc == 121)                                                  // reset all controllers
        {
            gm.wheel = gm.aftertouch = gm.bend = 0.0f;
            // The pedal is a controller too. Leaving it down here left every
            // sustained note hanging with no way to release it.
            for (auto& v : voices) if (v.sustained) { v.sustained = false; v.stop (true); }
            sustain = false;
        }
        // All notes off. Hosts send this on transport stop and when switching
        // tracks; without it anything sounding at that moment keeps sounding.
        // The pedal state itself is left alone -- this is not a controller reset.
        if (cc == 123)
        {
            for (auto& v : voices) { v.sustained = false; if (v.isActive() && ! v.isReleasing()) v.stop (true); }
            stackSize = 0; lastNote = -1;
        }
        if (cc == 64)
        {
            const bool down = val >= 64;
            if (sustain && ! down)
                for (auto& v : voices) if (v.sustained) { v.sustained = false; v.stop (true); }
            sustain = down;
        }
    }
}

// -----------------------------------------------------------------------------
void MikroProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    readParams();
    buffer.clear();

    // A change of voice mode -- by hand or by loading a preset -- leaves the old
    // mode's voices and note stack behind. In mono and legato, note off only ever
    // looks at voices[0], so a chord held in poly keeps sounding for good once the
    // mode has changed. Release everything and start the stack clean.
    {
        const int vmodeNow = juce::roundToInt (rp (PID::vmode)->load());
        if (vmodeNow != lastVmode)
        {
            if (lastVmode >= 0)
            {
                for (auto& v : voices) { v.sustained = false; if (v.isActive() && ! v.isReleasing()) v.stop (true); }
                stackSize = 0; lastNote = -1;
            }
            lastVmode = vmodeNow;
        }
    }

    // The effects chain and the master gain are stereo throughout. When a host
    // hands us a mono bus, render into a private stereo buffer and fold it down
    // at the very end. Versions up to 1.2 returned early instead, so a mono
    // instance got no effects, no Level and no safety clipping.
    const bool mono = buffer.getNumChannels() < 2;
    if (mono && monoScratch.getNumSamples() < n) monoScratch.setSize (2, n, false, false, true);
    juce::AudioBuffer<float> work (mono ? monoScratch.getArrayOfWritePointers()
                                        : buffer.getArrayOfWritePointers(), 2, n);
    if (mono) work.clear();

    float* L = work.getWritePointer (0);
    float* R = work.getWritePointer (1);

    // host tempo / position for the synced LFO
    hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) hostBpm = juce::jlimit (20.0, 999.0, *b);
            if (auto q = pos->getPpqPosition()) { hostPpq = *q; hostPlaying = pos->getIsPlaying(); }
        }

    auto it = midi.cbegin();
    int pos = 0;
    while (pos < n)
    {
        const int chunk = juce::jmin (Voice::kBlock, n - pos);
        for (; it != midi.cend() && (*it).samplePosition < pos + chunk; ++it)
            handleMidi ((*it).getMessage());

        gm.lfo = nextLfo (chunk, pos);
        for (auto& v : voices) v.render (L + pos, R + pos, chunk, P, gm);
        pos += chunk;
    }
    for (; it != midi.cend(); ++it) handleMidi ((*it).getMessage());

    // lineage: keep the most recent voice's strand as the template for the next note
    Voice* dv = findDisplayVoice();
    if (P.inherit && dv != nullptr && dv->getStrand().len > 0) lineage = dv->getStrand();

    // ---------- FX --------------------------------------------------------------
    const float drive = rp (PID::drive)->load();
    if (drive > 0.001f)
    {
        const float g = 1.0f + 6.0f * drive, comp = 1.0f / std::sqrt (g);
        for (int c = 0; c < 2; ++c)
        {
            auto* d = work.getWritePointer (c);
            for (int k = 0; k < n; ++k) d[k] = std::tanh (d[k] * g) * comp;
        }
    }

    const float chorusMix = rp (PID::chorus)->load();
    // An effect that is turned down is skipped rather than processed, so whatever
    // was in its buffer stays there and plays back when it is turned up again,
    // minutes later. Clear it once on the way down.
    if (chorusMix <= 0.001f) { if (! chorusIdle) { chorus.reset(); chorusIdle = true; } }
    else chorusIdle = false;
    if (chorusMix > 0.001f)
    {
        chorus.setMix (chorusMix * 0.5f);
        juce::dsp::AudioBlock<float> block (work);
        chorus.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    // ping-pong echo ("replication fork": two strands copied in alternation)
    const float dmix = rp (PID::dmix)->load(), dfb = rp (PID::dfb)->load();
    const float dTarget = rp (PID::dtime)->load();
    {
        const int size = delayBuf.getNumSamples();
        float* bl = delayBuf.getWritePointer (0); float* br = delayBuf.getWritePointer (1);
        float* l = work.getWritePointer (0); float* r = work.getWritePointer (1);
        const float lpC = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 4500.0f / (float) sr);
        const float dtC = 1.0f - std::exp (-1.0f / (0.045f * (float) sr));   // echo-time glide, ~45 ms
        for (int k = 0; k < n; ++k)
        {
            delayTimeSm += (dTarget - delayTimeSm) * dtC;
            const float dSamp = juce::jlimit (1.0f, (float) size - 2.0f, delayTimeSm * (float) sr);
            float rpos = (float) delayWrite - dSamp; if (rpos < 0) rpos += (float) size;
            const int i0 = (int) rpos; const float fr = rpos - (float) i0; const int i1 = (i0 + 1) % size;
            const float yl = bl[i0] + fr * (bl[i1] - bl[i0]);
            const float yr = br[i0] + fr * (br[i1] - br[i0]);
            fbLpL += (yl - fbLpL) * lpC; fbLpR += (yr - fbLpR) * lpC;
            const float mono = 0.5f * (l[k] + r[k]);
            bl[delayWrite] = mono + fbLpR * dfb;      // cross-feed = ping-pong
            br[delayWrite] = fbLpL * dfb;
            if (++delayWrite >= size) delayWrite = 0;
            l[k] += yl * dmix; r[k] += yr * dmix;
        }
    }

    const float rmix = rp (PID::rmix)->load();
    if (rmix <= 0.001f) { if (! reverbIdle) { reverb.reset(); reverbIdle = true; } }
    else reverbIdle = false;
    if (rmix > 0.001f)
    {
        juce::Reverb::Parameters rpm;
        rpm.roomSize = 0.3f + 0.68f * rp (PID::rsize)->load();
        rpm.damping = 0.45f; rpm.width = 1.0f;
        rpm.wetLevel = rmix * 0.6f; rpm.dryLevel = 1.0f - rmix * 0.35f;
        reverb.setParameters (rpm);
        reverb.processStereo (work.getWritePointer (0), work.getWritePointer (1), n);
    }

    masterGain.setTargetValue (juce::Decibels::decibelsToGain (rp (PID::level)->load()));
    for (int k = 0; k < n; ++k)
    {
        const float g = masterGain.getNextValue();
        for (int c = 0; c < 2; ++c)
        {
            float& s = work.getWritePointer (c)[k];
            s *= g;
            s = juce::jlimit (-1.0f, 1.0f, s);   // safety clip
        }
    }

    if (mono)
    {
        auto* out = buffer.getWritePointer (0);
        const auto* wl = work.getReadPointer (0); const auto* wr = work.getReadPointer (1);
        for (int k = 0; k < n; ++k) out[k] = 0.5f * (wl[k] + wr[k]);
    }

    updateDisplay (dv);
}

Voice* MikroProcessor::findDisplayVoice()
{
    Voice* best = nullptr;
    for (auto& v : voices)
        if (v.isActive() && (best == nullptr || v.getAge() > best->getAge())) best = &v;
    return best;
}

void MikroProcessor::updateDisplay (Voice* v)
{
    int act = 0; for (auto& vv : voices) act += vv.isActive() ? 1 : 0;
    display.activeVoices.store (act);
    if (v == nullptr)
    {
        // idle: show the reference strand
        uint8_t m[8] {}; const int ml = motifToBases (P.motif, m);
        int len = 0;
        for (int r = 0; r < P.repeats; ++r) for (int k = 0; k < ml && len < Strand::kMax; ++k)
        { display.base[(size_t) len].store (m[k]); display.orig[(size_t) len].store (m[k]); ++len; }
        display.len.store (len); display.refLen.store (len); display.motifLen.store (ml);
        display.load.store (0); display.arrested.store (false);
        display.reporter.store (0.0f); display.frameOffset.store (0);
        return;
    }
    const auto& s = v->getStrand();
    for (int k = 0; k < s.len; ++k) { display.base[(size_t) k].store (s.base[(size_t) k]); display.orig[(size_t) k].store (s.orig[(size_t) k]); }
    display.len.store (s.len); display.refLen.store (v->getRefLen()); display.motifLen.store (v->getMotifLen());
    display.load.store (s.load()); display.arrested.store (v->isArrested());
    display.reporter.store (v->getReporter()); display.frameOffset.store (v->getFrameOffset());
    if (++displayCounter >= 8)
    {
        displayCounter = 0;
        const float* t = v->getTable();
        for (int k = 0; k < 256; ++k) display.wave[(size_t) k].store (t[k * (Voice::kTable / 256)]);
        display.serial.fetch_add (1);
    }
}

// -----------------------------------------------------------------------------
//  MIDI learn helpers
// -----------------------------------------------------------------------------
int MikroProcessor::getCcForParam (int paramIndex) const
{
    for (int c = 0; c < 128; ++c) if (ccMap[(size_t) c].load() == paramIndex) return c;
    return -1;
}

void MikroProcessor::clearMidiForParam (int paramIndex)
{
    for (auto& c : ccMap) if (c.load() == paramIndex) c.store (-1);
}

// -----------------------------------------------------------------------------
//  Presets
// -----------------------------------------------------------------------------
int MikroProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String MikroProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, (int) factoryPresets().size())) return factoryPresets()[(size_t) index].name;
    return {};
}

void MikroProcessor::applyDefaults()
{
    for (auto* p : getParameters())
        if (auto* rp2 = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp2->setValueNotifyingHost (rp2->getDefaultValue());
}

void MikroProcessor::loadFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) factoryPresets().size())) return;
    const auto& fp = factoryPresets()[(size_t) index];
    applyDefaults();
    for (auto& [id, value] : fp.values)
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (value));
    currentFactory = index; presetName = fp.name; presetDescription = fp.description;
    presetSerial.fetch_add (1);
}

// Musical randomiser: varies the sound-shaping controls inside useful ranges and
// leaves playing setup (voice mode, bend range, level) alone.
void MikroProcessor::randomizePatch()
{
    juce::Random r;
    auto set = [this] (const juce::String& id, float realValue)
    {
        if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (realValue));
    };
    auto rr = [&r] (float lo, float hi) { return lo + (hi - lo) * r.nextFloat(); };
    auto lg = [&r] (float lo, float hi) { return lo * std::pow (hi / lo, r.nextFloat()); };

    set (PID::motif, (float) r.nextInt (motifNames().size()));
    set (PID::repeats, (float) (4 + r.nextInt (20)));
    set (PID::focus, rr (0.1f, 0.95f));   set (PID::contrast, rr (0.35f, 1.0f));
    set (PID::sub, rr (0.0f, 0.5f));      set (PID::noise, r.nextFloat() < 0.25f ? rr (0.0f, 0.15f) : 0.0f);
    set (PID::spread, r.nextFloat() < 0.5f ? rr (0.1f, 0.6f) : 0.0f);
    set (PID::slip, rr (0.0f, 0.7f));     set (PID::mismatch, rr (0.0f, 0.5f));
    set (PID::stress, r.nextFloat() < 0.3f ? rr (0.0f, 0.3f) : 0.0f);
    set (PID::fidelity, rr (0.0f, 0.6f));
    set (PID::repair, rr (0.15f, 0.9f));
    set (PID::checkpoint, r.nextFloat() < 0.3f ? rr (0.4f, 0.85f) : 0.0f);
    set (PID::arrest, lg (0.05f, 0.5f));  set (PID::depth, rr (0.3f, 0.9f));
    set (PID::fmode, (float) (r.nextFloat() < 0.7f ? r.nextInt (2) : 2 + r.nextInt (2)));
    set (PID::cutoff, lg (300.0f, 8000.0f)); set (PID::reso, rr (0.0f, 0.6f));
    set (PID::fenv, rr (-0.3f, 0.8f));
    const bool pad = r.nextBool();
    set (PID::aA, pad ? lg (0.1f, 2.0f) : lg (0.001f, 0.03f));
    set (PID::aD, lg (0.15f, 2.5f)); set (PID::aS, pad ? rr (0.6f, 1.0f) : rr (0.0f, 0.6f));
    set (PID::aR, pad ? lg (0.5f, 4.0f) : lg (0.08f, 0.8f));
    set (PID::fA, lg (0.001f, pad ? 2.0f : 0.05f)); set (PID::fD, lg (0.1f, 2.5f));
    set (PID::fS, rr (0.0f, 0.8f)); set (PID::fR, lg (0.1f, 2.0f));
    set (PID::lforate, lg (0.05f, 8.0f)); set (PID::lfoshape, (float) r.nextInt (6));
    set (PID::chorus, rr (0.0f, 0.6f)); set (PID::drive, rr (0.0f, 0.3f));
    set (PID::dmix, rr (0.0f, 0.3f)); set (PID::dtime, lg (0.1f, 0.6f)); set (PID::dfb, rr (0.1f, 0.6f));
    set (PID::rmix, rr (0.05f, 0.45f)); set (PID::rsize, rr (0.3f, 0.95f));
    presetName = "Random strand"; presetDescription = "Randomised patch. Save it if you like it.";
    currentFactory = -1;
    presetSerial.fetch_add (1);
}

juce::File MikroProcessor::getUserPresetFolder()
{
   #if JUCE_MAC
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Application Support");
   #else
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #endif
    return base.getChildFile ("trockenmoos").getChildFile ("MIKROSATELLIT").getChildFile ("Presets");
}

juce::Array<juce::File> MikroProcessor::getUserPresetFiles() const
{
    auto files = getUserPresetFolder().findChildFiles (juce::File::findFiles, false, "*.mkspreset");
    files.sort();
    return files;
}

void MikroProcessor::setTestSeed (juce::int64 s)
{
    instanceSeed = s;
    for (int i = 0; i < kVoices; ++i) voices[(size_t) i].prepare (getSampleRate(), fft.get(), i, instanceSeed);
}

double MikroProcessor::getTailLengthSeconds() const
{
    // 1.3.0 reported a flat 4 s, which is far short of what echo feedback and a
    // large reverb actually produce: at 1.5 s and 95 % the tail was still at
    // -53 dB after 40 s. Report what the current settings imply, capped at 30 s
    // because a near-unity feedback tail has no finite end worth reporting.
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const double release = juce::jmax ((double) g (PID::aR), (double) g (PID::fR));

    double echo = 0.0;
    if (g (PID::dmix) > 0.001f)
    {
        const double fb = juce::jlimit (0.0, 0.999, (double) g (PID::dfb));
        if (fb > 0.01) echo = (double) g (PID::dtime) * 60.0 / juce::jmax (0.05, -20.0 * std::log10 (fb));
        else           echo = (double) g (PID::dtime);
    }
    const double verb = g (PID::rmix) > 0.001f ? 1.0 + 8.0 * (double) g (PID::rsize) : 0.0;

    return juce::jlimit (0.5, 30.0, release + juce::jmax (echo, verb) + 0.2);
}

bool MikroProcessor::saveUserPreset (const juce::String& name, const juce::String& description)
{
    auto folder = getUserPresetFolder();
    if (! folder.createDirectory()) return false;
    juce::XmlElement root ("MikrosatellitPreset");
    root.setAttribute ("name", name);
    root.setAttribute ("description", description);
    root.setAttribute ("version", 1);
    if (auto xml = apvts.copyState().createXml()) root.addChildElement (xml.release());
    const auto file = folder.getChildFile (juce::File::createLegalFileName (name) + ".mkspreset");
    if (! root.writeTo (file)) return false;
    presetName = name; presetDescription = description; currentFactory = -1;
    presetSerial.fetch_add (1);
    return true;
}

bool MikroProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName ("MikrosatellitPreset")) return false;
    if (auto* params = xml->getChildByName (apvts.state.getType()))
    {
        applyDefaults();
        apvts.replaceState (juce::ValueTree::fromXml (*params));
        presetName = xml->getStringAttribute ("name", file.getFileNameWithoutExtension());
        presetDescription = xml->getStringAttribute ("description", "User preset");
        currentFactory = -1;
        presetSerial.fetch_add (1);
        return true;
    }
    return false;
}

// -----------------------------------------------------------------------------
//  Host state
// -----------------------------------------------------------------------------
void MikroProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto xml = apvts.copyState().createXml();
    if (xml == nullptr) return;
    xml->setAttribute ("presetName", presetName);
    xml->setAttribute ("presetDescription", presetDescription);
    xml->setAttribute ("factoryIndex", currentFactory);
    // juce::AudioParameterBool has a range that snaps to 0 or 1, so a raw value
    // such as 0.28 is rounded away inside the APVTS tree and comes back as 0 after
    // a state round trip. The switch itself is right either way, but pluginval
    // compares raw values, so keep them alongside.
    auto* raws = xml->createNewChildElement ("RawBools");
    for (auto* pp : getParameters())
        if (auto* b = dynamic_cast<juce::AudioParameterBool*> (pp))
        {
            auto* e = raws->createNewChildElement ("P");
            e->setAttribute ("id", b->paramID); e->setAttribute ("v", (double) pp->getValue());
        }

    auto* map = xml->createNewChildElement ("MidiMap");
    auto& params = getParameters();
    for (int c = 0; c < 128; ++c)
    {
        const int idx = ccMap[(size_t) c].load();
        if (idx >= 0 && idx < params.size())
            if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (params[idx]))
            {
                auto* e = map->createNewChildElement ("Map");
                e->setAttribute ("cc", c); e->setAttribute ("param", p->paramID);
            }
    }
    copyXmlToBinary (*xml, destData);
}

void MikroProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;

    for (auto& c : ccMap) c.store (-1);
    if (auto* map = xml->getChildByName ("MidiMap"))
    {
        auto& params = getParameters();
        for (auto* e : map->getChildIterator())
        {
            const int cc = e->getIntAttribute ("cc", -1);
            const auto id = e->getStringAttribute ("param");
            for (int k = 0; k < params.size(); ++k)
                if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (params[k]))
                    if (p->paramID == id && juce::isPositiveAndBelow (cc, 128)) ccMap[(size_t) cc].store (k);
        }
        xml->removeChildElement (map, true);
    }
    std::vector<std::pair<juce::String, float>> rawBools;
    if (auto* raws = xml->getChildByName ("RawBools"))
    {
        for (auto* e : raws->getChildIterator())
            rawBools.emplace_back (e->getStringAttribute ("id"), (float) e->getDoubleAttribute ("v"));
        xml->removeChildElement (raws, true);
    }

    presetName = xml->getStringAttribute ("presetName", presetName);
    presetDescription = xml->getStringAttribute ("presetDescription", presetDescription);
    currentFactory = xml->getIntAttribute ("factoryIndex", -1);
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    for (auto& rb : rawBools)
        for (auto* pp : getParameters())
            if (auto* b = dynamic_cast<juce::AudioParameterBool*> (pp))
                if (b->paramID == rb.first) pp->setValueNotifyingHost (rb.second);
    presetSerial.fetch_add (1);
}

juce::AudioProcessorEditor* MikroProcessor::createEditor() { return new MikroEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MikroProcessor(); }
