# MIKROSATELLIT — source material and artistic choices

MIKROSATELLIT is a musical instrument. Everything below separates **what the source
papers report** from **what the instrument does with it as metaphor**. The plugin
does not model biology. Nothing in it, in its presets or in this text says anything
about clinical effectiveness, prevention or treatment, and none of it is medical advice.

## Source papers (supplied with the brief)

| Short name | Publication |
|---|---|
| Gut 2008 | Campregher C, Luciani MG, Gasche C. *Activated neutrophils induce an hMSH2-dependent G2/M checkpoint arrest and replication errors at a (CA)13-repeat in colon epithelial cells.* Gut 2008;57:780–787 |
| Clin Cancer Res 2010 | Campregher C, Honeder C, Chung H, Carethers JM, Gasche C. *Mesalazine reduces mutations in TGFBR2 and ACVR2 by improvement of replication fidelity in mononucleotide repeats.* Clin Cancer Res 2010;16:1950–1956 |
| Hum Mol Genet 2010 | Campregher C, Scharl T, Nemeth M, et al., Gasche C. *The nucleotide composition of microsatellites impacts both replication fidelity and mismatch repair in human colorectal cells.* Hum Mol Genet 2010;19:2648–2657 |
| Int J Oncol 2012 | Honeder C, Campregher C, Zens B, Scharl T, Gasche C. *Improvement of replication fidelity by certain mesalazine derivatives.* Int J Oncol 2012;40:1331–1338 |
| PLoS ONE 2012 | Campregher C, Schmid G, Ferk F, et al., Gasche C. *MSH3-deficiency initiates EMAST without oncogenic transformation of human colon epithelial cells.* PLoS ONE 2012;7:e50541 |
| Gut 2015 | Kortüm B, Campregher C, Lang M, et al., Gasche C. *Mesalazine and thymoquinone attenuate intestinal tumour development in Msh2loxP/loxP Villin-Cre mice.* Gut 2015;64:1905–1912 |
| Carcinogenesis 2018 | Granofszky N, Lang M, Khare V, et al., Campregher C, Gasche C. *Identification of PMN-released mutagenic factors in a co-culture model for colitis-associated cancer.* Carcinogenesis 2018;39:146–157 |

## Themes taken from the papers → musical metaphor

| From the papers (paraphrased) | In the instrument (artistic choice) |
|---|---|
| Microsatellites are short repeat units such as A10, G10/G16, (CA)13/(CA)26 and (AAAG)17; these were used in EGFP frameshift reporter constructs. | **Motif** + **Repeats** build the tone: a repeat unit is laid across one waveform cycle. Motifs A, G, CA and AAAG come from those constructs. CAG, GATC and TTAGGG are artistic additions and do **not** come from these papers. |
| Repeat composition (mono- vs dinucleotide, G vs A) affects how often replication errors occur (Hum Mol Genet 2010). | Each letter gets its own waveshape (A sine, C triangle, G ramp, T pulse), so the motif sets the timbre. These shape assignments are arbitrary design choices. |
| Frameshift mutations in repeats add or remove units; the reporter fluoresces when a frameshift occurs. | **Slippage** randomly adds or removes one unit (in frame) or one letter (out of frame) while a note plays. The STRAND display shows *ref* vs *now* length and "in frame / out of frame". |
| Mismatch repair corrects errors; deficiency of MMR proteins (e.g. MSH3) leaves repeats unstable (PLoS ONE 2012). | **Repair** undoes changes (most recent first) at an adjustable rate. Repair at zero lets changes accumulate ("Unrepaired Drone"). |
| Activated neutrophils and released factors (superoxide, H2O2, cytokines) induced replication errors in co-culture models (Gut 2008; Carcinogenesis 2018). | **Stress** multiplies the change rates and adds grit, drive and noise. By default the mod wheel controls it. |
| An hMSH2-dependent G2/M checkpoint arrest followed oxidative stress (Gut 2008, model figure 7: sensor → transducer → effector, G1 / S / G2/M). | **Checkpoint**: when unrepaired changes pass a threshold the voice "arrests" for the **Arrest** time. Its level dips by **Depth** while repair runs faster, then it resumes. The cell-cycle bar in the display is drawn after the G1 / S / G2/M strip in that figure. |
| In reporter cell lines, mesalazine, certain derivatives and thymoquinone reduced mutant fractions at repeats ("improved replication fidelity") (Clin Cancer Res 2010; Int J Oncol 2012; Gut 2015). | **Fidelity** reduces the rate of new changes. It is a neutral sound-design control. No compound names appear on the panel, and no preset suggests a substance "fixes" anything. |
| MSH3 interaction partners shown as a network (PLoS ONE 2012, Fig. 4). | The MODULATION panel draws routings as a small node-and-edge network. It shows only the plugin's own routing and contains no data from the paper. |
| Sequencing chromatograms with four coloured traces (PLoS ONE 2012, Fig. 1A). | The STRAND display draws the **plugin's own live state** as four-trace, chromatogram-like peaks. Peak heights are decorative and fixed per position. They are not measurement data. |

## What was deliberately *not* done

* No figure from the papers is reproduced, traced or shown in the interface. Plots,
  blots, histograms and bar charts were used only as visual vocabulary (repeating
  units, four-colour traces, gates, a pathway flow, a network).
* No numbers from the papers drive the DSP. Rates, thresholds and ranges were tuned by ear.
* "Inherit" (each note starts from the previous note's altered strand) is a musical
  idea. It is not a claim about clonal evolution.
* Controls added in v1.1 — Spread (unison), Hold (freeze the strand), LFO tempo sync
  and the Random button — are ordinary synthesizer features with no scientific reading
  intended. "Hold" refers to the plugin's own strand state, not to any biological arrest.
