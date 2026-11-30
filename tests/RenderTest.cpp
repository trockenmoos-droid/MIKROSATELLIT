// Offline test tool: renders every factory preset to WAV, checks for NaN/clipping,
// and (optionally) writes a PNG snapshot of the editor.
//   MksRenderTest <outDir> [--snapshot]
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/Presets.h"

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

    int failures = 0;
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
