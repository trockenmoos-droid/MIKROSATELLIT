The 1.0 release. Thanks to everyone who tried the beta and wrote in.

**Install**

| File | Where it goes |
|---|---|
| `MIKROSATELLIT-Windows.zip` | VST3 → `C:\Program Files\Common Files\VST3\` · Standalone runs as-is |
| `MIKROSATELLIT-macOS.zip` | VST3 → `~/Library/Audio/Plug-Ins/VST3/` · AU → `~/Library/Audio/Plug-Ins/Components/` |
| `MIKROSATELLIT-Linux.zip` | VST3 → `~/.vst3/` |

The macOS build is a universal binary (Apple silicon and Intel) and is ad-hoc signed, not notarised. If Gatekeeper still blocks it, run `xattr -cr` on the bundle.

**What it is**

A playable synthesizer: each note is built from a short repeating sequence that slips, mutates and is repaired while you hold it. 25 presets, a 4-slot mod matrix, a tempo-synced LFO, and MIDI learn on every knob.

`MIKROSATELLIT_booklet.pdf` explains the scientific background and how the instrument was built.

**New since the beta**

- **Reporter.** A reading-frame indicator, after the frameshift reporter constructs the source papers used. It stays dark while the strand sits at its reference length; when slippage shifts it by one or two bases it comes into frame, lights up the strand view in green or red, and is available as a modulation source. New preset *Reporter Gate* uses it to open the filter.
- **macOS is now a universal binary.** Earlier builds were Apple silicon only, so they would not load on Intel Macs at all. The architecture settings were being applied after CMake had already fixed the target, and CI now fails the build if either slice is missing.
- **A transposed voice no longer rebuilds its wavetable on every control block.** The band-limiting test ignored Tune, pitch bend and pitch modulation, so any transposition above roughly two semitones put the voice into a permanent rebuild loop. A single voice at Tune +12 cost about eighteen times what it should.
- **Mono instances now get the full signal path.** On a mono output bus the effects chain, the Level control and the safety clipping were all skipped.
- The checkpoint duck and the echo-time glide now have the same timing at any sample rate.
