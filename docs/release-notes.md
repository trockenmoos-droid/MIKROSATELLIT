Public beta ahead of the release on 24 December. Everything works; a rough edge here and there is possible, and that is exactly what I would like to hear about.

**Install**

| File | Where it goes |
|---|---|
| `MIKROSATELLIT-Windows.zip` | VST3 → `C:\Program Files\Common Files\VST3\` · Standalone runs as-is |
| `MIKROSATELLIT-macOS.zip` | VST3 → `~/Library/Audio/Plug-Ins/VST3/` · AU → `~/Library/Audio/Plug-Ins/Components/` |
| `MIKROSATELLIT-Linux.zip` | VST3 → `~/.vst3/` |

macOS builds are unsigned. If Gatekeeper blocks the plugin, run `xattr -cr` on it.

**What it is**

A playable synthesizer: each note is built from a short repeating sequence that slips, mutates and is repaired while you hold it. 24 presets, 4-slot mod matrix, tempo-synced LFO, MIDI learn on every knob.

`MIKROSATELLIT_booklet.pdf` explains the background and how it was built.

**Feedback welcome** — especially on preset balance, CPU load, and anything that behaves oddly in your DAW.
