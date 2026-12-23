# MIKROSATELLIT

*repeat · slip · repair* — a playable polyphonic synthesizer (VST3 / AU / Standalone)
from **trockenmoos audio**.

![MIKROSATELLIT](docs/screenshot.png)

Each note builds its waveform from a short repeated "strand" of letters, such as `CA`
repeated 13 times. While the note sounds, the strand changes: units slip in and out and
single letters swap. A repair process pulls it back toward the original. You set how much
change gets in, how quickly it is undone, and what happens when too much piles up. The
result is a tone that repeats, varies and resolves while you play.

The concept was inspired by research on microsatellite instability and mismatch repair
(see [`docs/SCIENCE_NOTES.md`](docs/SCIENCE_NOTES.md)). Those links are **metaphors
only**: the plugin is not a biological model and makes no clinical claims.

The release booklet [`docs/MIKROSATELLIT_booklet.pdf`](docs/MIKROSATELLIT_booklet.pdf)
(35 pages) covers all of this in depth: a tour of the instrument, the source publications —
reproduced in the authors' own words where the article's licence permits it, each with its
full reference list and a free full-text link — the mapping from those texts to the controls,
and notes on how the plugin was built and tested.

---

## Build & install

Requirements: CMake ≥ 3.22, a C++17 compiler (Visual Studio 2022, Xcode 14+, or GCC/Clang),
and Git. JUCE 8.0.4 is downloaded automatically unless a `JUCE/` folder sits next to
`CMakeLists.txt` or you pass `-DJUCE_PATH=/path/to/JUCE`.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Output (`build/Mikrosatellit_artefacts/Release/`):

| Format | Copy to |
|---|---|
| `VST3/MIKROSATELLIT.vst3` | Windows: `C:\Program Files\Common Files\VST3\` · macOS: `~/Library/Audio/Plug-Ins/VST3/` · Linux: `~/.vst3/` |
| `AU/MIKROSATELLIT.component` (macOS) | `~/Library/Audio/Plug-Ins/Components/` |
| `Standalone/` | run directly (choose MIDI input + audio device in *Options*) |

**Linux packages:** `libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libxcomposite-dev libfreetype-dev libfontconfig1-dev`.

**GitHub Actions:** `.github/workflows/build.yml` builds Windows, macOS (universal) and
Linux on every push and uploads them as artefacts. The macOS job verifies with `lipo`
that both the arm64 and the x86_64 slice are present and fails if either is missing, then
ad-hoc signs the bundles. They are not notarised, so if macOS still blocks the plugin, run
`xattr -cr ~/Library/Audio/Plug-Ins/VST3/MIKROSATELLIT.vst3`.

Note that `CMAKE_OSX_ARCHITECTURES` has to be set **before** `project()` in
`CMakeLists.txt`. Setting it afterwards is silently ignored, which is how the 1.1 and 1.2
builds shipped Apple-silicon-only.

**Test tool (optional):** `-DMKS_BUILD_TESTS=ON` builds `MksRenderTest <outDir> [--snapshot]`.
It renders every factory preset to WAV, checks for NaN and clipping, runs MIDI-learn,
state and preset round-trip tests, and saves a GUI screenshot.

**Licence note:** JUCE 8 is dual-licensed (AGPLv3 or a JUCE licence, including a free
Starter tier). Choose one before distributing binaries.

---

## Signal flow

```
SOURCE (strand oscillator + sub + noise)
   └─ 1 VARIATION (slippage, mismatch, stress) ─ 2 REPAIR (repair, checkpoint)
        └─ 3 FILTER (+ filter env) ─ 4 AMP ─ 5 EFFECTS (drive → chorus → echo → space)
```
8 voices · Poly / Mono / Legato · glide · stereo spread.

## Controls

### SOURCE
| Control | What it does |
|---|---|
| **Motif** | The repeat unit: `A`, `G`, `CA`, `AAAG`, `CAG`, `GATC`, `TTAGGG`. Letters map to shapes: **A** sine, **C** triangle, **G** ramp, **T** pulse. Single-letter motifs give pure tones until mismatches add colour. |
| **Repeats** | How many units make up the cycle (2–32). With **Focus** up, this places a bright formant near *Repeats × pitch*. |
| **Focus** | 0 = each letter colours a slice of one smooth cycle (warm). 1 = each unit becomes its own micro-cycle (buzzy, vocal formant). |
| **Contrast** | 0 = pure sine whatever the strand is. 1 = full letter shapes. Sets how audible the variation is. |
| **Tune / Fine** | ±24 semitones / ±50 cents. |
| **Sub** | Sine one octave down. |
| **Noise** | White noise before the filter. |
| **Spread** | Unison: two extra detuned copies of the strand per voice (up to ~±20 cents). Thickens pads and leads. |

### 1 VARIATION — where change enters
| Control | What it does |
|---|---|
| **Slippage** | Rate at which units are added or removed (up to ~30/s). 20% of slips are single letters, which knock the cycle "out of frame" for a rougher sound. |
| **Mismatch** | Rate at which single letters swap for another. Adds flickering partials. |
| **Stress** | Multiplies both rates (up to 5×) and adds drive and noise. The mod wheel controls it by default. |
| **Fidelity** | Reduces the rate of new changes (down to 10%). Use it to keep sound stable while Stress is high. |
| **Hold** | *frozen*: stops variation and repair. The strand stays exactly as it is, so the tone holds still until you switch Hold off. Useful once a note has drifted somewhere you like. |
| **Inherit** | *lineage*: each new note starts from the previous note's altered strand, so phrases drift over time. Changing Motif or Repeats starts a fresh lineage. |

### 2 REPAIR — and checkpoint
| Control | What it does |
|---|---|
| **Repair** | How fast changes are undone, most recent first, back to the reference. 0 = changes pile up for the whole note. |
| **Checkpoint** | 0 = off. Higher = triggers sooner. When unrepaired *load* reaches the threshold, the voice holds (shown as **G2/M hold** in the display). |
| **Arrest** | How long a hold lasts (20 ms–1.5 s). Repair runs 6× faster during a hold. |
| **Depth** | How far the level dips during a hold. Short arrest with high depth gives rhythmic "breathing". |

### REPORTER
A nod to the frameshift reporter constructs used in the source papers, and a modulation
source in its own right.

| Control | What it does |
|---|---|
| **Frame** | Which reading frame counts as expressed: `+1`, `+2` or `any`. The strand is "out of frame" at its reference length; slippage shifts it. |
| **Colour** | `green` or `red` — how the display glows. Cosmetic, after GFP and RFP. |
| **Rise / Fall** | How quickly expression builds once the frame is right, and how slowly it fades when it is lost again. |

When the net length change puts the strand into the chosen frame, the display lights up and
the **Reporter** modulation source rises — route it to cutoff, amp or anything else for a gate
that comes out of the strand itself rather than from a clock. Motifs whose length divides by
three (`CAG`, `TTAGGG`) only shift the frame on the rarer single-letter slips, so the reporter
fires far less often with those.

### 3 FILTER · FILTER ENV
State-variable filter: **LP 12 / LP 24 / BP / HP** · **Cutoff** · **Resonance** ·
**Env Amt** (±5 octaves, bipolar) · **Key Track** · **Velocity** (velocity → cutoff) ·
**Attack/Decay/Sustain/Release** for the filter envelope.

### 4 AMP
**Attack / Decay / Sustain / Release** · **Velocity** (0 = fixed level, 1 = full velocity
response) · **Level** (output dB).

### PLAY
**Voices** Poly / Mono / Legato (last-note priority) · **Glide** · **Bend** (pitch-bend
range, 0–24 semitones) · **Width** (stereo voice spread).

### MODULATION
**LFO** (Sine, Triangle, Saw, Square, Sample & Hold, Drift; 0.02–20 Hz). **Sync** locks the LFO to the
host tempo (4 bars … 1/16, plus triplet and dotted); on *free* the Rate knob applies. When the host is
playing, a synced LFO follows its musical position, so gated patches stay in time. Four routing
slots (*source → destination × amount*, bipolar). The network on the right shows active
routings.

* **Sources:** LFO · Mod Wheel · Aftertouch (channel or poly) · Velocity · Key · Load (live amount of unrepaired change) · Filter Env · Note Random · Reporter
* **Destinations:** Pitch (±12 st) · Cutoff (±4 oct) · Resonance · Focus · Contrast · Slippage · Mismatch · Repair · Stress · Sub · Noise · Amp · Pan

Defaults: *Mod Wheel → Stress*, *Aftertouch → Cutoff*, *LFO → Pitch* (amount 0, ready for vibrato).

### EFFECTS
**Drive** · **Chorus** · **Echo** (ping-pong delay with darkened feedback: Time,
Feedback, Mix) · **Space** (reverb: Size, Mix).

## Playing & MIDI
* **Velocity, pitch bend, mod wheel (CC1), channel and poly aftertouch, sustain (CC64)**
  are built in. CC121 resets controllers. All-notes-off is honoured.
* **MIDI learn:** right-click any knob → *MIDI learn*, then move a hardware control.
  The knob then shows `CC n`. Right-click → *Forget CC* to clear it. Mappings are saved
  with the project. Every parameter is also automatable from the host.
* **Double-click** a knob to reset it. Hover for its value.
* The on-screen keyboard plays the synth, which helps in Standalone.

## The STRAND display
Shows the strand of the most recently played voice. Each letter is drawn as a four-colour
peak trace (A green, C blue, G pale, T red). **Changed letters** are underlined and dotted
in lichen green. The **ref / now** rulers compare the original and current length, with
ticks at repeat-unit boundaries. The readout below shows the length change ("+4 nt (+1
unit)" or "out of frame") and the current **load**. *One cycle* shows the waveform being
played. The **G1 · S · G2/M** bar at the top right parks in G2/M during a checkpoint hold.

## Presets
Factory presets are in the preset menu (with ◀ ▶ to step through them). The line under the
menu describes the selected preset. **Random** randomises the sound-shaping controls within musical ranges and leaves the playing setup
(voice mode, bend range, level) alone — a quick way to find a starting point. **Save** stores the current sound as a user preset
(`.mkspreset`) in:

* Windows: `%APPDATA%\trockenmoos\MIKROSATELLIT\Presets`
* macOS: `~/Library/Application Support/trockenmoos/MIKROSATELLIT/Presets`
* Linux: `~/.config/trockenmoos/MIKROSATELLIT/Presets`

User presets appear under *User* in the same menu. They are plain XML, so you can share them.

| Preset | Character |
|---|---|
| Reference Strand | Clean starting point. Gentle slippage held in check. |
| A10 Glass Keys | Pure-tone keys. Mismatches make the partials flicker and settle. |
| (CA)13 Pluck | Bright formant pluck. No two repeated notes are identical. |
| AAAG Drift Pad | Slow pad that wanders off its reference and drifts back. LFO moves Focus. |
| Checkpoint Pulse | High error rate with a sensitive checkpoint: held chords breathe irregularly. |
| Stressed Lead | Mono lead with glide. Mod wheel = Stress, aftertouch = filter. |
| Fidelity Bass | Tight legato bass that stays nearly stable with a faint living edge. |
| Lineage Bells | Inherit on: a melody gradually evolves its own timbre. |
| Unrepaired Drone | No repair: the tone coarsens the longer you hold it. |
| Fork Echo Arp | Short plucks with ping-pong echoes, made for arpeggiators. |
| Scavenger Strings | Wide strings. Ride the mod wheel (Stress) against high Fidelity. |
| G16 Reed | Nasal band-passed reed with slow tremolo. |
| Tetra Choir | Wide vocal pad; unison Spread and a slow LFO on Focus. |
| Slip Bass | Legato bass with a moving edge; velocity adds slippage. |
| Sixteenth Gate | Tempo-synced gated pad (square LFO on 1/16). |
| Glass Drift | Bright partials appear and dissolve; soft keys. |
| TTAGGG Bells | Metallic, slightly inharmonic bells. |
| GATC Organ | Drawbar-like organ with chorus and tremolo. |
| Stress Riser | Build-up texture; mod wheel raises Stress, load darkens the filter. |
| Frameshift Brass | Brassy stabs with filter bite and drive. |
| Sync Wobble Bass | Mono bass, LFO locked to 1/8 on the filter. |
| Lineage Arp | Arp plucks whose timbre evolves along the phrase. |
| Quiet Repair | Soft ambient wash; changes stay subtle. |
| Reporter Gate | The reading frame opens the filter: slippage shifts the strand into frame, the reporter lights up. |
| Init | Neutral starting point, all defaults. |

`previews/` contains a short MP3 test render of each factory preset: the same chord, phrase and mod-wheel sweep every time, played dry from the test tool.

## Sound-design tips
* **The main trio is Slippage, Repair and Contrast.** Raise Slippage until it moves,
  use Repair to set how quickly it settles, and use Contrast to set how much of it you hear.
* **Focus + Repeats** set the formant. Try Focus 0.8 and sweep Repeats on a held note.
* **Rhythm without a sequencer:** Checkpoint 70%+, Arrest 80–150 ms, Depth 80%, plus fast Slippage.
* **Load as a mod source:** route *Load → Cutoff* (negative) so the sound darkens as changes build up and opens again as repair catches up.
* **Evolving melodies:** Inherit on, Repair low, Slippage moderate. Play a phrase and repeat it.
* **Keep a happy accident:** when a held note has drifted somewhere good, switch **Hold** on to freeze that strand, then save the preset.
* **In time with the track:** set LFO **Sync** and route the LFO to Amp or Cutoff; press **Random** a few times for new material.
* **A gate with no clock:** route **Reporter → Cutoff**, pick a motif whose length isn't a multiple of three (`CA`, `AAAG`, `A`), and set Slippage and Repair so the frame keeps flipping.

## Project layout
```
Source/Params.h          parameter IDs & ranges
Source/Strand.h          the repeat "strand": slippage, mismatch, repair (allocation-free)
Source/Voice.h           voice: strand → band-limited wavetable, SVF, envelopes, checkpoint
Source/PluginProcessor.* voice allocation, MIDI, mod matrix, FX, presets, MIDI learn, state
Source/PluginEditor.*    UI: strand display, sections, routing network
Source/Presets.h         factory presets
tests/RenderTest.cpp     offline render / self-test / screenshot tool
docs/SCIENCE_NOTES.md    source papers vs. artistic choices
```

The DSP was written with Claude (AI-assisted development).

## Licence

MIKROSATELLIT is free software: you can redistribute it and/or modify it under the terms of the **GNU Affero General Public License, version 3**, as published by the Free Software Foundation. See [LICENSE](LICENSE) for the full text.

The plugin is built with [JUCE](https://juce.com), used here under the AGPLv3 arm of its dual licence, and with the Steinberg VST3 SDK bundled with JUCE 8.0.4 (version 3.7.12), used under its GPLv3 option. Choosing AGPLv3 for this project is what keeps those two compatible, and it is why the complete source is published here.

It comes with no warranty.
