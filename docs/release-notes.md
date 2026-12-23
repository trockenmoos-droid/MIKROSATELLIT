A bug-fix release. No new features, no changes to parameters or to the preset format: existing sessions and `.mkspreset` files load as before.

**Notes now end the way the Release knob says**

This is the one that matters. Every control block the voice pushed its envelope settings into JUCE's ADSR, which recalculates the release rate as *sustain ÷ release* — overwriting the rate worked out at note off from the level the note actually had. At sustain 0 that rate is zero and the envelope was reset on the spot, so the note was cut off with a click. At low sustain the tail stretched instead. Measured with release set to 1.0 s, a note held 0.2 s:

| Sustain | 1.3.0 | 1.3.1 |
|---|---|---|
| 0 % | 0.01 s, with a click | 1.00 s |
| 5 % | 16.4 s | 1.00 s |
| 10 % | 8.2 s | 1.00 s |
| 30 % | 2.9 s | 1.00 s |
| 50 % | 1.8 s | 1.00 s |
| 100 % | 1.0 s | 1.00 s |

Both the amplitude and the filter envelope were affected.

**Existing sessions can sound different because of this.** Notes released before the decay has finished now ring for as long as the Release knob says. Seven factory presets are affected: *(CA)13 Pluck*, *Lineage Bells*, *Fork Echo Arp*, *TTAGGG Bells* and *Lineage Arp* have sustain at 0 and were being cut off — they now have the tail they were always set up for, which for the two bell presets is a couple of seconds. *A10 Glass Keys* and *Glass Drift* go the other way and are now shorter, 0.8 s instead of about 2.4 s, and 1.2 s instead of about 2.9 s. Everything held long enough to reach its sustain level is unchanged.

**Also fixed**

- **Stuck notes when the voice mode changes.** Holding a chord in Poly, switching to Mono and letting go left two voices sounding for good: in Mono and Legato, note off only ever looked at the first voice. Loading a preset that changes the mode did the same. The voices are now released and the note stack cleared when the mode changes.
- **CC121 (reset all controllers) left the sustain pedal down**, so anything the pedal was holding stayed held with no way to release it.
- **A reverb or chorus turned down kept its buffer** and played it back on being turned up again, even minutes later: the old reverb came back at −19 dBFS in testing. Both are cleared when the mix reaches zero.
- **Saving a preset over an existing one** no longer happens silently. The name is compared the way it ends up on disk, ignoring case, and a failed write now says so instead of looking like success.
- **Retriggering a held note with a different velocity clicked.** The velocity jumped from one block to the next, in the amplitude, in the filter offset and in the modulation matrix at once; it now ramps over about 8 ms. The step at the retrigger was three and a half times the waveform's own steepest step, and is now below it.
- **Every instance mutated identically.** All copies of the plugin seeded their random generator from the voice index alone, so two tracks running the same preset drifted in exactly the same way. Each instance now gets its own seed, which is deliberately not saved with the session.
- **The reported tail length was a flat 4 seconds**, which cut off offline bounces: with echo at 1.5 s and 95 % feedback the tail was still at −53 dB after 40 s. It now follows release, echo and reverb, capped at 30 s.
- **pluginval level 10** no longer reports Inherit as not restored after a state round trip.
- **CC123 (all notes off) was ignored.** Hosts send it when the transport stops, so anything sounding at that moment kept sounding.
- **The window showed the wrong version.** It read v1.2.0 throughout 1.3.0, because the number was typed into the interface by hand. It now comes from the project version and cannot drift again.

Ten regression tests covering these were added to the offline test tool. All of them fail against 1.3.0 and pass here.
