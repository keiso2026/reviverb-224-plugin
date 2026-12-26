# ReviVerb 224 - Specification v1.0 (Confirmed) + v1.1 / v1.2 additions

Status: v1.0 confirmed by user on 2026-12-02 ("recommended plan", name
"Retro Verb 224" chosen by user on 2026-12-02). v1.0.0 built and
DAW-checked on 2026-12-03. v1.1 additions (section 10) implemented
in source on 2026-12-03, following the ReviVerb 480 v1.1 design;
v1.2 additions (section 11, factory presets 5 -> 13) implemented
in source on 2026-12-03. On 2026-12-26 the user instructed the
v1.2.0 build; all registered pending items were folded in first
(section 12) and the repository / artifact renames scheduled
with this build.
On 2026-12-03 the user renamed the whole series from
"Retro Verb" to "ReviVerb" (existing products use similar names),
so this product is now "ReviVerb 224"; the rename is applied in
source only (version stays 1.1.0; plugin code, bundle ID and state
format unchanged).
Date: 2026-12-02 (v1.1 additions: 2026-12-03)

## 1. Basic Information
- Name: ReviVerb 224
- Series: ReviVerb (reverb series, separate from the Simple series;
  called "Retro Verb" until the 2026-12-03 rename)
  - Other members: ReviVerb 480 (code RV48), ReviVerb QR
    (code RVQR), ReviVerb RM (code RVRM)
- Type: Digital hall / plate reverb effect in the style of a
  classic late-1970s hardware digital reverb. The product name
  and GUI do not use the original maker's or product's name;
  the hardware is the sonic model only.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: RV24
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later, fixed in
  both CMakeLists.txt (before project()) and the workflow; verified with
  vtool after the build. An empty/unparseable vtool result counts as
  unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID (proposed): com.keiso.retroverb224
- Version display: small version label in the bottom-right corner of the
  GUI, taken from the project version definition (no hard-coded copy)
- Licence: AGPLv3 (LICENSE file and README licence section, same as all
  other keiso plugins)

## 2. What is modelled from the original hardware
- An early digital reverb from 1978. Unlike modern high-resolution
  reverbs, its bandwidth is limited (about 15 kHz internally) and the
  tail is comparatively dark and dense.
- The signature trait is the chorusing modulation inside the reverb
  tank (modulated allpasses), which makes the tail slowly move and
  undulate. This is distinct from the metallic, immediately dense
  character of a plate (Simple Plate).
- The hardware is operated from a separate remote control unit:
  select a program, then adjust mainly Decay plus a few
  parameters. This layout is followed here.
- Target character: vocals and synth pads immediately sound like that
  era of digital reverb. An acoustically accurate large hall is NOT
  a goal.

Difference from Simple Plate: the plate is dense from the very start
and sits forward; this plugin starts sparser, is darker, and its tail
moves because of the modulation.

## 3. DSP
- Algorithm: simplified modulated tank - modulated allpass network
  plus a cross-coupled feedback loop (not the Dattorro plate design).
- Internal bandwidth is tuned dark inside the tank, separately from
  the user-facing High Cut control.
- Modulation: exposed as a user knob (Chorus), because it is the
  signature of the original hardware. This differs from Simple Plate, where
  modulation is internal only.
- Input mono is spread to both channels; stereo in / stereo out.
- Sample rates: 44.1 kHz to 192 kHz (coefficients recomputed per rate)
- Latency: 0 samples. Tail length reported to the host follows Decay.
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).

## 4. Programs (v1.0: 4 programs)
Program changes only switch the tank tuning (sizes, diffusion and
modulation depth scaling). Parameters stay as set by the user.
- Small Hall (default)
- Large Hall
- Vocal Plate
- Room

Not in v1.0: the full 8 programs of the hardware.

## 5. Parameters
| Parameter    | Range              | Default | Notes |
|--------------|--------------------|---------|-------|
| Program      | 4 programs         | Small Hall | See section 4 |
| Pre-Delay    | 0-250 ms           | 20 ms   | |
| Decay        | 0.3-12.0 s (log)   | 2.5 s   | Main control |
| Bass Decay   | 0.5-2.0 x          | 1.0 x   | Low-frequency decay multiplier (hardware Bass RT equivalent) |
| Damping      | 2-16 kHz equiv.    | 7 kHz   | High-frequency decay / darkness |
| Diffusion    | 0-100 %            | 70 %    | Lower values sound grainier |
| Chorus       | 0-100 %            | 35 %    | Tank modulation depth, 0 = no modulation |
| Low Cut      | 20-500 Hz          | 80 Hz   | Input side |
| High Cut     | 4-20 kHz           | 12 kHz  | 224 character sits around 12 kHz |
| Width        | 0-100 %            | 100 %   | |
| Mix          | 0-100 %            | 100 %   | Default 100 %: user uses sends, not inserts (preference set 2026-12-02) |
| Output       | -24 to +12 dB      | 0 dB    | |
| ON/OFF       | -                  | ON      | 40 ms crossfade |

Not in v1.0 (revisit in v1.1 or later if wanted):
Freeze, Gate, Ducking, Vintage degradation (12-bit / noise
emulation), the full 8 hardware programs, MIDI Learn.

Note on Vintage: the early-digital character is produced only by the
bandwidth limit and the modulation in v1.0. No bit reduction or added
noise, so that DAW checks are not confused by intentional noise.

## 6. Presets (applied only on selection, program included)
v1.0 set (unchanged in v1.2):
- Init: Small Hall, the defaults above
- Vocal Hall: Small Hall / Decay 2.8 s / Chorus 40 %
- 80s Plate: Vocal Plate / Decay 3.5 s / High Cut 10 kHz
- Small Room: Room / Decay 0.8 s
- Long Hall: Large Hall / Decay 6.0 s / Bass Decay 1.4 x

v1.2 additions (section 11): Concert Hall B / Concert Hall A /
Large Hall B / Vocal Plate / Percussion Plate / Acoustic Chamber /
Room A / Constant Density Plate - 13 factory presets in total.
Like presets 1-4, the v1.2 presets set only the listed parameters;
Mix is not touched (it stays at the current value, 100 % by
default, for send use).

## 7. GUI
- Title: "ReviVerb 224" only (no developer name in the GUI)
- Layout (remote-control inspired): Program selector and a large Decay knob on
  the upper row; Bass Decay / Damping / Diffusion / Chorus on the
  lower row; Mix / Output / Width and ON/OFF on the right
- Version label: small, bottom-right, from the project version definition
- Size (proposed): about 680 x 380 px. Verify before delivery that no
  knob row or label overflows the window.

## 8. Confirmed decisions (2026-12-02)
1. Name is ReviVerb 224, code RV24. History: the user chose the
   name "Retro Verb 224" on 2026-12-02, with "Retro Verb" as the
   series name for the 480 / QR / RM-type plugins (codes RV48 /
   RVQR / RVRM); on 2026-12-03 the series name changed from
   "Retro Verb" to "ReviVerb" (existing products use similar
   names), giving "ReviVerb 224".
2. Programs are the 4 listed in section 4 (not the full 8).
3. Chorus (modulation) has a user knob.
4. No Vintage degradation in v1.0.

## 9. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- Mac build on GitHub Actions; if the arm64 runner fails to start, switch
  to macos-15-intel instead of re-queueing the same runner.
- vtool minos reported separately for Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user (load, sound, Decay/Damping/Chorus behaviour,
  ON/OFF click check) is still required after delivery; do not call the
  plugin finished before that confirmation.

## 10. v1.1 additions (implemented in source 2026-12-03)

Version becomes 1.1.0. Plugin code RV24, vendor keiso and
manufacturer code Keis are unchanged. The design is the same as
ReviVerb 480 v1.1 (see its ParameterSnapshot.h design), adapted to
this plugin's parameter set.

### 10.1 User presets
- A snapshot captures every parameter EXCEPT the factory preset
  selector (bypass, program, decay, pre-delay, bass decay, damping,
  diffusion, chorus, low/high cut, width, mix, output).
- Named user presets are saved as one JSON file per preset under
  userApplicationDataDirectory / "keiso" / "ReviVerb 224" /
  "User Presets" (format string "RetroVerb224UserPreset", v1;
  the format string is an internal identifier and was deliberately
  NOT changed by the ReviVerb rename).
- The editor's preset menu lists them below a separator under a
  "User Presets" heading as "User: <name>", plus "Save Current as
  User Preset..." and "Delete User Preset..." entries at the end.
  Save uses a name-entry dialog with an overwrite confirmation when
  the (sanitised) name already exists; delete uses a chooser dialog
  with a final confirmation.
- File IO happens only on the message thread, never on the audio
  thread.

### 10.2 A/B comparison
- Two snapshot slots (A / B). Edits are auto-kept in the currently
  selected side; one-button toggle (A / B buttons in the selector
  row) restores the other side. An uninitialised side starts as a
  copy of the current settings.
- Both slots and the selected side persist in the plugin state saved
  by the DAW (an "ABState" child tree of the APVTS state holding
  JSON strings). State saved by v1.0.0 (without the child) still
  loads: the slots simply start empty.

### 10.3 Parameter-change fixes (reverb common rule)
Reported from the v1.0.0 DAW check: moving a parameter quickly
(Pre-Delay in particular) produced a brief smeared / pitchy
artefact. All three fixes from the 2026-12-03 memo are implemented:
1. Pre-Delay: the delay time is no longer smoothed (smoothing a
   delay time varispeeds the read position and pitch-bends the
   signal). Instead a dual-tap crossfade is used: when the target
   changes by more than ~1.5 ms, the old tap and the new tap -
   both held static - are crossfaded over 90 ms. Smaller changes
   follow immediately. No pitch wobble.
2. Other DSP parameters (Decay / Damping / Bass Decay / Diffusion /
   Chorus, and Low Cut / High Cut): smoothing lengthened from
   50 ms (30 ms for the cuts) to 120 ms.
3. Program change: the wet signal dips to zero over 50 ms, the tank
   tuning is switched at the bottom of the dip, then it fades back
   in over 50 ms, instead of switching the tuning instantly.
Static sound is unchanged; the only cost is parameters following
the knob with up to ~0.1 s lag and one extra delay tap.

### 10.4 GUI
- Selector row gains the A / B buttons; the preset combo narrows
  from 190 to 168 px to make room. Window stays 680 x 380 and the
  layout was re-verified arithmetically (selector row total
  630 <= 648; all other rows unchanged).

## 11. v1.2 additions (implemented in source 2026-12-03)

Version becomes 1.2.0. Factory presets grow from 5 to 13; the
existing 5 are unchanged. Plugin code RV24, vendor keiso and
manufacturer code Keis are unchanged. No GUI layout change (the
preset menu simply gains entries).

### 11.1 What the real 224 actually has (research summary)
The hardware has PROGRAMS (algorithms), not named factory presets
with published parameter sets. Final firmware v4.4 has 8 reverb
programs plus Chorus A (an 8-voice chorus, not a reverb, so it is
not reproduced here):
- P1 Small Concert Hall B - same algorithm as P3; optimised for
  reverb times of 1.5-5 s; moderate initial density, moderately
  non-uniform decay; Bass and Mid best kept relatively close.
- P2 Vocal Plate - plate optimised for voice; low initial density
  and coloration, clear and bright; same algorithm as P5 with
  different inherent diffusion.
- P3 Large Concert Hall B - low density, minimal coloration,
  optimised for long reverb times.
- P4 Acoustic Chamber - less initial density, best at 2-5 s;
  Diffusion is fixed (not user-adjustable); mono in / mono out.
- P5 Percussion Plate A - high initial density and coloration,
  best with shorter reverb times; defined the 80s drum sound
  together with P2.
- P6 Small Concert Hall A - like P1 but brighter overall, with a
  gentler Treble Decay control.
- P7 Room A - room simulator, moderate-to-high initial density,
  low-to-moderate coloration, wide stereo output.
- P8 Constant Density Plate A - high initial density and
  coloration, but the density does not build up over time.
Earlier hardware differed: the original (1979/80, V1.1 ROM)
shipped only 4 programs (Small Concert Hall, Plate, Large
Concert Hall, Acoustic Chamber). A published plug-in emulation
additionally ships artist presets, but their parameter values
are not published in its manual.

### 11.2 What IS documented, and the mapping used here
The manual of a published plug-in emulation of the hardware
publishes a table of DEFAULT parameter values for each v4.4
program (Bass /
Mid reverb times, Crossover, Treble Decay, Depth, Diffusion,
Pre-delay). The 8 new presets are built from that table, mapped
into this plugin's parameter space:
- Decay = the hardware Mid reverb time (seconds)
- Bass Decay = Bass / Mid ratio
- Damping = the hardware Treble Decay frequency
- Diffusion = hardware Diffusion (0-63 scale) x 100/63 (percent)
- Pre-Delay = the documented pre-delay (ms)
- Program = Small Hall for the Concert Halls, Large Hall for
  Large Concert Hall B, Vocal Plate for all three plates, Room
  for Acoustic Chamber and Room A (this plugin has only 4 tank
  tunings, so several hardware programs share one tuning and are
  told apart by the mapped values)
- Crossover and Depth have no counterpart in this plugin and are
  not mapped. Chorus is a plugin-specific control and is left
  untouched, as are Low Cut / High Cut / Mix / Output.
Honest limits: this is a mapping of documented program defaults
into a different, simplified parameter space - NOT a reproduction
of hardware presets. Exact named factory presets with full
parameter values for the hardware are not published, and the
hardware programs are separate algorithms while this plugin has
4 tank tunings. Two documented details are approximated by hand:
P4's Diffusion is fixed on the hardware and undocumented, so
50 % is this plugin's own choice; P4's mono output is expressed
as Width 0 %.

| Preset | Hardware | Program | Decay | Bass | Damping | Diff. | Pre-Delay | Extra |
|---|---|---|---|---|---|---|---|---|
| Concert Hall B | P1 | Small Hall | 2.0 s | 1.50x | 4.4 kHz | 33 % | 24 ms | |
| Concert Hall A | P6 | Small Hall | 2.0 s | 1.50x | 6.6 kHz | 44 % | 24 ms | |
| Large Hall B | P3 | Large Hall | 2.6 s | 1.31x | 4.0 kHz | 2 % | 24 ms | |
| Vocal Plate | P2 | Vocal Plate | 2.2 s | 1.00x | 10.9 kHz | 6 % | 0 ms | |
| Percussion Plate | P5 | Vocal Plate | 2.2 s | 1.00x | 10.9 kHz | 59 % | 0 ms | |
| Acoustic Chamber | P4 | Room | 2.2 s | 1.27x | 6.6 kHz | 50 %* | 25 ms | Width 0 % |
| Room A | P7 | Room | 1.8 s | 1.00x | 4.4 kHz | 38 % | 24 ms | |
| Constant Density Plate | P8 | Vocal Plate | 1.8 s | 1.00x | 10.9 kHz | 59 % | 5 ms | |

* not a hardware value (see above).

Sources: the published plug-in emulation's manual (program
descriptions and the default-parameter-values table); a magazine
review of that emulation (program descriptions); a March 1980
magazine review of the original 4-program hardware (Bass/Mid
0.6-70 s, pre-delay ranges).

### 11.3 A/B copy button (A -> B)
Same design as ReviVerb 480 v1.2. A small ">" button (ASCII, 28 px
wide; the U+2192 arrow renders as "..." in some DAWs) sits between
the A and B buttons in the selector row. Pressing it copies A's
snapshot into B:
- If A is the active slot, A's stored snapshot is first refreshed
  from the live settings (the same capture used when switching
  away from A). If neither slot has been used yet, A is seeded
  from the live settings the same way, so B always ends up
  holding what A currently shows.
- The copy never applies a snapshot, never switches the active
  slot and never changes the live sound.
- The copied B persists in the DAW state through the existing
  ABState child tree (section 10.2), with no state-format change.
Layout: the button costs 28 + 4 px; the preset field narrows
168 -> 152 to pay for it. Selector row total becomes
64+6+170 + 12 + 56+6+152 + 8 + 26+4+28+4+26 + 8 + 76 = 646
<= 648 (slack 2). Window stays 680 x 380; all other rows are
unchanged.

## 12. v1.2.0 build: pending items folded in (2026-12-26)
- Preset re-selection fix (shared-template pattern): the preset
  trigger is a plain button (PresetMenuButton -> openPresetMenu())
  showing the editor's own PopupMenu - factory presets, "User:
  <name>" user presets and the Save/Delete actions in the one
  menu - plus the processor's requestPresetReapply(). Choosing
  the currently displayed preset again re-applies it. Not a
  ComboBox showPopup() override (that latches the menu shut
  after one open). Headless editor-sequence tests cover: menu
  opens, selecting applies, menu opens again, re-selecting the
  shown preset restores its value, dismissing changes nothing,
  A/B edits survive switching away and back.
- A->B copy button label is ">" (ASCII) at 28 px (see 11.3).
- Public-text trademark scrub: original-hardware maker/product
  names removed from README / SPEC / PROGRESS / source and test
  comments, described generically instead (grep-verified).
- Build artifact renamed RetroVerb224-macOS -> ReviVerb224-macOS
  (workflow zip / upload-artifact name / path), and the GitHub
  repository renamed to match the product name at this build.
  Plugin code RV24, bundle ID, parameter IDs and state format
  are unchanged.

## 13. v1.3.0 UI redesign (implemented in source 2026-12-26)
- Same design language as ReviVerb 480 v1.3.0 (dark charcoal
  panel, corner screws, LCD-style Program/Preset display frames,
  knobs with value arcs, uppercase letter-spaced labels, red LED
  ON, version label bottom-right), with a BLUE accent (mockup B
  approved by the user 2026-12-26) instead of 480's green. Window
  720 x 420 (was 680 x 380). Same font specification as 480.
- Knob layout: top row 5 = Decay / Diffusion / Chorus / Width /
  Pre-Delay (Pre-Delay at the top-right end); bottom row 6 =
  Bass Decay / Damping (bottom-left) / Low Cut / High Cut
  (centre, placed to unify with a future 480 addition) / Mix /
  Output (bottom-right). Top-row values in LCD boxes, bottom-row
  values as blue text (480's convention).
- Program and Preset are LCD display-frame buttons with the
  editor's own PopupMenu (preset re-selection fix and user
  preset Save/Delete behaviour unchanged from v1.2.0; the Program
  selector moved from a ComboBox to the same button + menu
  pattern). A / ">" / B and ON as in 480; copy button ">" 28 px.
- Editor-only change: DSP, parameter IDs/ranges/defaults, state
  format, user preset format/folder, plugin code RV24 and bundle
  ID are unchanged, so existing DAW projects and user presets
  load identically.
