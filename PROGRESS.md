# ReviVerb 224 - progress notes

- 2026-12-03: v1.0.0 project created at ~/workspace/vst-retro-verb-224/
  - Vendor keiso, manufacturer Keis, plugin code RV24, bundle ID
    com.keiso.retroverb224, JUCE 8.0.10. Product name / GUI title is
    "Retro Verb 224" only - no original maker name, no vendor name in the GUI.
  - Spec confirmed by user on 2026-12-02 (SPEC.md). Series: Retro Verb
    (480 = RV48 / QRS = RVQR / RM = RVRM are future members).
  - DSP (Source/Verb224Reverb.h, original implementation): simplified
    modulated tank - input bandwidth limit (~15 kHz), tapped early
    reflections, 4 diffusion allpasses, cross-coupled feedback tank
    whose first allpass per branch is modulated. Chorus knob scales
    the modulation depth (0 % = exactly no modulation). Programs
    (Small Hall / Large Hall / Vocal Plate / Room) switch tank tuning
    only: effective delay lengths, diffusion scaling, modulation
    scaling, ER/tank balance. Damping = feedback lowpass, Bass Decay
    = low-band decay multiplier. No Freeze / Gate / Vintage
    degradation. Mix default 100 % (user uses sends). ON/OFF ~40 ms
    crossfade, DSP runs while bypassed.
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 in CMakeLists (before project())
    and in the workflow configure step; runner macos-15-intel; workflow
    .github/workflows/build-mac.yml with the strict vtool minos check
    (FAILS if a value is empty/unparseable; limits Intel 10.13 /
    arm64 11.0), artifact name RetroVerb224-macOS. Workflow YAML parses
    (verified with PyYAML).
  - LICENSE: AGPL-3.0 full text, copied from vst-retro-verb-rm and
    verified identical (md5 eb1e647870add0502f8f010b19de32af for both).
    README licence section states Copyright (C) 2026 keiso and JUCE 8
    used under AGPLv3.
- 2026-12-03: Local Linux build completed and verified.
  - Configure used the shared local JUCE source
    (FETCHCONTENT_SOURCE_DIR_JUCE -> vst-simple-exciter's _deps/juce-src,
    JUCE 8.0.10); the shipped CMakeLists still fetches JUCE 8.0.10
    itself on GitHub Actions.
  - `cmake --build build` (Release, tests ON) succeeded with no errors:
    VST3 ("Retro Verb 224.vst3", .so 4.9 MB), Standalone ("Retro Verb
    224", 5.6 MB) and the RetroVerb224Test harness all built. Code
    check only; it does not prove the macOS build.
  - DSP sanity test (impulse at 48 kHz, Mix 100%, Pre-Delay 0):
    ALL 15 checks PASSED (final run; measured values below).
    - Small Hall: Decay 0.5 s -> -60 dB tail 1.07 s; Decay 2.0 s ->
      2.20 s (monotonic with Decay; the 0.5 s value measures long
      because the window-RMS method counts the density build-up -
      sanity range, same behaviour as Simple Plate / Retro Verb RM).
      Peaks 0.058, finite. Stereo diff/out RMS = 1.41 (uncorrelated).
    - Programs at Decay 2.0 s, Chorus 0: render diff vs Small Hall
      Room 0.00078 / Large Hall 0.00079 / Vocal Plate 0.00082 against
      base out RMS 0.00062 (all > 0.3 x) - tank tuning audibly switches.
    - Chorus 80 vs 0: diff 0.00055 = 0.89 x out RMS (modulation
      clearly present), peak 0.058, finite.
    - Bypass: peak 1.000, -60 dB tail 0.03 s (dry impulse at unity,
      no reverb tail). All renders finite (no NaN/inf).
  - One real DSP design flaw was found and fixed during testing (not
    a test calibration error): the first Chorus run differed from
    Chorus 0 by only 0.036 x out RMS. Two causes in Verb224Reverb:
    (1) the modulated allpass read position was clamped at
    length-1, flattening the positive half of the LFO sweep whatever
    the depth; (2) the depth (max ~23 samples at 48 kHz) and LFO
    rates (0.27/0.39 Hz) were too small to matter - about 1.4 cents
    of pitch wobble. Fix: the sweep is now centred inside the line
    (base = length-1-depth), max depth is 30 x (fs/29761) samples
    (~48 samples at 48 kHz) and the LFO rates are 0.55/0.83 Hz.
    After the fix the direct DSP probe measured diff/base = 0.82
    and the processor-level test passes at 0.89 x. No test
    thresholds were changed.
  - GUI layout verified arithmetically against PluginEditor.cpp
    (window 680x380, padding 16 -> content 648x348, y 16..344):
    title 30 + gap 6 + selector row 28 + gap 10 + row A 150 + gap 6
    + row B 98 = 328, y 16..344. Selector row: 64+6+170+12+56+6+190
    +76 (toggle) = 580 <= 648. Row A: Decay 200 + gap 12 + 3 x 145
    = 647 <= 648. Row B: 7 x 92 = 644 <= 648; row B text boxes are
    72 wide, inside the 92-wide columns. Version label sits at
    y 364..378, below the content area (ends 344). No overflow.
- GitHub upload set for the new repo keiso2026/retro-verb-224-plugin
  (repo path = local path below; build/, configure.log, build.log,
  build2.log and test.log are excluded):
  - LICENSE
  - README.md
  - SPEC.md
  - PROGRESS.md
  - CMakeLists.txt
  - .gitignore
  - Source/Verb224Reverb.h
  - Source/PluginProcessor.h
  - Source/PluginProcessor.cpp
  - Source/PluginEditor.h
  - Source/PluginEditor.cpp
  - Test/TestMain.cpp
  - .github/workflows/build-mac.yml
- 2026-12-03: GitHub upload / Mac build COMPLETED via the signed-in
  browser route. Repo keiso2026/retro-verb-224-plugin (Public), all
  13 files verified present. Actions Run #1 succeeded on
  macos-15-intel: https://github.com/keiso2026/retro-verb-224-plugin/actions/runs/46992665672
  Artifact RetroVerb224-macOS (12.2 MB) contains VST3 + AU. vtool
  minos values were actually printed in the log: VST3 / AU /
  Standalone all Intel 10.13 / Apple Silicon 11.0 (verified).
  Note: this PROGRESS.md update is local only; the copy in the repo
  is the pre-build version.
- GitHub upload / Mac build: PENDING (superseded by the entry above) - needs the signed-in browser
  route (same as Simple Plate / Retro Verb RM / Retro Verb QR).
  Checked 2026-12-03 by the build subagent: GitHub connector status
  is not_connected and `gh auth status` is not logged in, and a
  generic subagent cannot operate the live browser. The parent agent
  should create keiso2026/retro-verb-224-plugin (Public) in the
  signed-in browser, upload the 13 files listed above (LICENSE can
  also be copied from the sister repo retro-verb-rm-plugin), verify
  all files are present, then confirm Actions Run #1: success on
  macos-15-intel, artifact RetroVerb224-macOS containing VST3 + AU,
  and the vtool minos values actually printed in the log (VST3 / AU /
  Standalone, Intel 10.13 / arm64 11.0 expected). The workflow is
  already pinned to macos-15-intel, so no runner switch is needed.
- DAW check by user: not yet.

- 2026-12-03: DAW check by user done (brief use). One issue reported:
  moving a parameter quickly (Pre-Delay in this case) produces a
  brief "mowatto" smeared / pitchy artefact. Root cause confirmed in
  code: Pre-Delay is smoothed over 30 ms and applied to the delay
  line every sample, so a fast change varispeeds the read position
  (pitch wobble); the other parameters are smoothed over only 50 ms
  per block, so fast moves step the feedback coefficients.
  PENDING FIX (user decision 2026-12-03: do NOT rebuild for this
  alone; apply at the next build, together with any other changes,
  as a common rule for all keiso reverbs):
  1. Pre-Delay: replace time-smoothing with a dual-tap crossfade
     (old tap and new tap, 80-100 ms fade, taps themselves static).
     Start the fade when the target changes by more than ~1-2 ms;
     smaller changes follow immediately. No pitch wobble.
  2. Other parameters (Decay / Damping / Bass Decay / Diffusion /
     Chorus, and Low/High Cut): lengthen smoothing from 50 ms
     (30 ms for cuts) to 100-150 ms.
  3. Program change: add a short wet fade (50-100 ms) instead of
     switching the tank tuning instantly.
  Static sound is unchanged; the only cost is parameters following
  the knob with up to ~0.1 s lag and one extra delay tap.
  The same memo was added to Simple Plate, Retro Verb RM,
  Retro Verb QR and Retro Verb 480 PROGRESS.md files.

- 2026-12-03: v1.1.0 implemented in source (NOT uploaded, NO Mac
  build - awaiting user instruction, same as Retro Verb 480 v1.1).
  Design ported from Retro Verb 480 v1.1, adapted to this plugin's
  parameter set (namespace rv224, preset folder "Retro Verb 224",
  format string "RetroVerb224UserPreset").
  - User presets: new Source/ParameterSnapshot.h. A snapshot holds
    every parameter except the factory preset selector (bypass,
    program, decay, preDelay, bassDecay, damping, diffusion,
    chorus, lowCut, highCut, width, mix, output) as JSON; named
    presets are one file each under userApplicationDataDirectory /
    keiso / "Retro Verb 224" / "User Presets". Editor preset menu
    is now manual (no attachment): factory 5, separator + "User
    Presets" heading + "User: <name>" items, separator, "Save
    Current as User Preset..." (name dialog + overwrite confirm)
    and "Delete User Preset..." (chooser + confirm). File IO on the
    message thread only.
  - A/B comparison: two snapshot slots in the processor, edits
    auto-kept in the active side, A/B TextButtons in the selector
    row, uninitialised side starts as a copy. Slots + active side
    persist as an "ABState" child tree (JSON strings) of the APVTS
    state; v1.0.0 state without the child loads with empty slots.
  - Pending reverb common fixes - all three implemented:
    (1) Pre-Delay dual-tap crossfade: delay time never smoothed;
        a target change > ~1.5 ms starts a 90 ms crossfade between
        the static old and new taps (retargetable mid-fade);
        smaller changes follow immediately.
    (2) Smoothing for Decay / Damping / Bass Decay / Diffusion /
        Chorus / Low Cut / High Cut lengthened 50 ms (30 ms for
        cuts) -> 120 ms. (Width / Mix / Output stay 20 ms, bypass
        40 ms.)
    (3) Program change wet fade: wet dips to zero over 50 ms, tank
        tuning (dspProgram) switches at the bottom, fades back in
        over 50 ms; flipping back mid-fade-out just fades back in.
  - Version 1.0.0 -> 1.1.0 in CMakeLists project VERSION, the test
    app VERSION and JucePlugin_VersionString. Plugin code RV24,
    vendor keiso, manufacturer Keis unchanged. (Also fixed a stale
    "Retro Verb RM" copy-paste in the test-option description.)
  - GUI layout re-verified arithmetically (680x380, padding 16 ->
    content 648x348, y 16..344): selector row now 64+6+170 + 12 +
    56+6+168 + 8 + 26+4+26 + 8 + 76 = 630 <= 648 (preset combo
    narrowed 190 -> 168 for the A/B buttons); row A 200+12+3x145
    = 647 <= 648; row B 7x92 = 644 <= 648; version label y 364..378
    below the content area. No overflow.
  - Local Linux build: VST3 / Standalone / test harness build
    (Release; the parallel build was OOM-killed once compiling
    juce_gui_basics, the serial -j1 build completed it - an
    environment memory limit, not a code error).
  - DSP sanity test: ALL 37 checks PASSED - the original 15 with
    their original thresholds and identical measured values to
    v1.0.0 (Small Hall tails 1.07 s / 2.20 s, program diffs
    0.00078 / 0.00079 / 0.00082 vs base out RMS 0.00062, Chorus
    diff 0.00055 = 0.89 x, bypass peak 1.000 / tail 0.03 s), plus
    22 new checks:
    - Pre-Delay change 20 -> 200 ms mid-render (440 Hz sine):
      finite, peak 0.285, max sample step after the change 0.0204
      vs steady-state 0.0107 (thresholds: < 0.30 absolute and
      < 6 x steady + 0.05) - no click, no glide artefact.
    - Program change Small Hall -> Large Hall mid-render: finite,
      peak 0.476, step after 0.0623 vs steady 0.0107 (same
      thresholds) - the wet fade keeps it click-free.
    - Snapshot JSON round-trip (2), user preset file save / load /
      list / delete / sanitise (6, self-cleaning test preset),
      A/B capture/apply/auto-keep (4), A/B persistence through
      get/setStateInformation (3), v1.0.0-style state without the
      AB child loads with empty slots (1) - plus the 2x3 continuity
      checks above = 22 new.
    No existing threshold was changed and no test-side calibration
    issue occurred.
  - SPEC.md gained section 10 (v1.1 additions); README updated
    (features, preset notes, project structure, v1.1.0 history;
    xattr commands verified to contain plain quotes, no
    backslashes).
  - GitHub upload / Mac build of v1.1.0: NOT done - awaiting user
    instruction. The repo still holds v1.0.0. DAW check of v1.1.0
    is therefore also still outstanding.

- 2026-12-03: Product renamed "Retro Verb 224" -> "ReviVerb 224"
  (SOURCE ONLY - GitHub upload / Mac build NOT done; they remain for
  a later, separately instructed build). The user renamed the whole
  series from "Retro Verb" to "ReviVerb" (existing products use
  similar names).
  Version stays 1.1.0. Same pattern as the ReviVerb RM rename.
  - Changed: CMakeLists PRODUCT_NAME and the test target's
    JucePlugin_Name -> "ReviVerb 224" (plus the test-harness option
    description); GUI title label "Retro Verb 224" -> "ReviVerb 224"
    (single centred label across the full 648 px inner width, and
    the new text is shorter than the old, so the 680x380 layout
    arithmetic is unchanged - no repositioning needed, unlike RM's
    two-label header); user preset folder
    userApplicationDataDirectory / keiso / "ReviVerb 224" /
    "User Presets" (ParameterSnapshot.h getUserPresetDirectory);
    SPEC.md and README.md now use the new name throughout (README
    history section records the rename); source comments updated.
  - Deliberately UNCHANGED: plugin code RV24, manufacturer code
    Keis, bundle ID com.keiso.retroverb224 (DAW recognition
    preserved), parameter IDs, state format (v1.0.0 / v1.1.0 states
    still load), DSP behaviour, CMake project/target names
    (RetroVerb224 / RetroVerb224Test - internal identifiers only),
    C++ class names (RetroVerb224AudioProcessor etc.), the
    user-preset file format string "RetroVerb224UserPreset" (never
    shown to the user; loadUserPreset does not check it, so old and
    new files stay interchangeable), the workflow artifact name
    RetroVerb224-macOS (derived from the project name), and the
    GitHub repository name retro-verb-224-plugin. No migration from
    the old preset folder: the user confirmed they have never saved
    a user preset.
  - Historical entries above keep the old name as the record of
    v1.0.0 / v1.1.0 at the time; this entry is the rename record.
  - Verification: local Linux build succeeded (exit 0; VST3
    "ReviVerb 224.vst3", Standalone "ReviVerb 224", RetroVerb224Test
    all built; generated JuceHeader.h ProjectInfo::projectName is
    "ReviVerb 224", versionString still "1.1.0"; stale old-name
    artefacts from the previous build were removed from build/).
    DSP test harness: ALL 38 checks PASSED - the 37 pre-existing
    checks with thresholds unchanged (the rename does not touch
    DSP), plus 1 new check asserting the user preset directory is
    keiso/ReviVerb 224/User Presets. The test run created the new
    folder (~/.config/keiso/ReviVerb 224) and the fresh test binary
    contains "ReviVerb 224" and no "Retro Verb 224". Grep of the
    tree (excluding build/ and logs): no current/user-visible
    "Retro Verb" remains - the only hits are internal identifiers
    (class / project / target names, bundle ID, preset format
    string, workflow artifact name), the historical entries above,
    and the rename records in SPEC.md / README.md / this entry.

- 2026-12-03: PENDING at next build: rename the GitHub repository
  retro-verb-224-plugin -> reviverb-224-plugin (series rename
  follow-up; RM already renamed retro-verb-rm-plugin ->
  reviverb-rm-plugin on 2026-12-03). Do this together with the
  v1.1.0 upload/build, not separately. Old URL redirects
  automatically on GitHub.

- 2026-12-03: v1.2.0 implemented in source (NOT uploaded, NO Mac
  build - awaiting user instruction). Two additions, requested by
  the user ("presets look few; add some, and reproduce the real
  hardware presets if possible") plus the A/B copy button from the
  follow-up instruction (same design as ReviVerb 480 v1.2).
  - Factory presets 5 -> 13 (existing 5 unchanged). The 8 new ones
    are mapped from the documented DEFAULT parameter values of the
    original hardware's final-firmware (v4.4) programs, published
    in a published plug-in emulation's manual (program
    descriptions + its default-parameter-values table).
    Research findings:
    - The hardware has programs (algorithms), not named factory
      presets with published values. v4.4 = 8 reverb programs +
      Chorus A (an 8-voice chorus, not a reverb - not reproduced):
      P1 Small Concert Hall B (same algorithm as P3, optimised
      1.5-5 s, moderate initial density), P2 Vocal Plate (low
      initial density/coloration, clear/bright, same algorithm as
      P5 with different inherent diffusion), P3 Large Concert
      Hall B (low density, minimal coloration, long times),
      P4 Acoustic Chamber (best 2-5 s, Diffusion fixed, mono
      in/out), P5 Percussion Plate A (high initial density/
      coloration, shorter times; P2+P5 defined the 80s drum
      sound), P6 Small Concert Hall A (brighter than P1, gentler
      Treble Decay), P7 Room A (moderate-high initial density,
      wide stereo), P8 Constant Density Plate A (high initial
      density, density does not build up over time).
    - The original 1979/80 hardware (V1.1 ROM, Studio Sound
      March 1980 review) had only 4 programs: Small Concert Hall,
      Plate, Large Concert Hall, Acoustic Chamber. Bass/Mid
      reverb times 0.6-70 s, Crossover 100 Hz-10.9 kHz, Treble
      Decay 100 Hz-10.9 kHz, Pre-delay 0-250 ms (mono) /
      0-125 ms (stereo).
    - The plug-in emulation's artist presets exist, but their
      parameter values are NOT published
      in the manual - so an exact "hardware factory preset"
      reproduction is impossible; what is documented is the
      per-program default table, and that is what was used.
    - Mapping into this plugin's space (SPEC.md section 11):
      Decay = Mid time, Bass Decay = Bass/Mid ratio, Damping =
      Treble Decay frequency, Diffusion = hardware 0-63 scale
      rescaled to %, Pre-Delay as documented; Crossover and Depth
      have no counterpart here and are not mapped. Program
      assignment shares the 4 tank tunings (Concert Halls ->
      Small Hall, Large Hall B -> Large Hall, all plates ->
      Vocal Plate, Chamber/Room A -> Room). Two hand choices,
      documented in SPEC/README: P4 Diffusion 50 % (hardware
      value fixed/undocumented) and P4 Width 0 % (for the
      hardware's mono output).
    - New presets: Concert Hall B (P1: 2.0 s / 1.50x / 4.4 kHz /
      33 % / 24 ms), Concert Hall A (P6: 2.0 / 1.50 / 6.6 kHz /
      44 % / 24 ms), Large Hall B (P3: 2.6 / 1.31 / 4.0 kHz /
      2 % / 24 ms), Vocal Plate (P2: 2.2 / 1.00 / 10.9 kHz /
      6 % / 0 ms), Percussion Plate (P5: 2.2 / 1.00 / 10.9 kHz /
      59 % / 0 ms), Acoustic Chamber (P4: 2.2 / 1.27 / 6.6 kHz /
      50 % / 25 ms / Width 0), Room A (P7: 1.8 / 1.00 / 4.4 kHz /
      38 % / 24 ms), Constant Density Plate (P8: 1.8 / 1.00 /
      10.9 kHz / 59 % / 5 ms). Mix convention unchanged: only
      Init sets Mix (reset to 100 %); the new presets do not
      touch Mix, like presets 1-4, so send use keeps 100 %.
    - Sources: the published plug-in emulation's manual
      (program descriptions and default-values table, two
      editions); a magazine review of that emulation; a
      March 1980 magazine review of the original hardware;
      a third-party program-science page quoting the manual.
      (Full citations were genericised in the 2026-12-26
      public-text trademark scrub.)
  - A/B copy button (A -> B): ported from ReviVerb 480 v1.2 -
    processor method copyABSlotAToB() (refreshes/seeds A from the
    live settings when A is active or A/B is unused, then
    duplicates A into B; slot-only: never applies, never switches
    the active slot, never changes the live sound; the copied B
    persists via the existing ABState child, no format change)
    and a "→" TextButton between the A and B buttons in the
    editor (title/tooltip "Copy A to B", same colours as 480).
    Layout re-verified arithmetically: the button costs 22+4 px,
    paid for by narrowing the preset combo 168 -> 152; selector
    row = 64+6+170 + 12 + 56+6+152 + 8 + 26+4+22+4+26 + 8 + 76
    = 640 <= 648 (slack 8); window stays 680x380, all other rows
    unchanged.
  - Version 1.1.0 -> 1.2.0 in CMakeLists project VERSION, the
    test app VERSION and JucePlugin_VersionString (generated
    JuceHeader.h confirms projectName "ReviVerb 224",
    versionString "1.2.0"). Plugin code RV24, vendor keiso,
    manufacturer Keis unchanged.
  - Local Linux build: succeeded (VST3 "ReviVerb 224.vst3",
    Standalone, test harness; serial -j1. One transient failure
    during the first full build - the assembler could not open
    its /tmp temp file while compiling juce_graphics_Harfbuzz
    for the test target, an environment accident, not a code
    error; the retry and the final full build both completed).
  - DSP sanity test: ALL 61 checks PASSED (exit 0), no existing
    threshold changed. The 38 pre-existing checks pass with the
    same measured values as v1.1.0 (Small Hall tails 1.07 s /
    2.20 s, etc.). 23 new checks:
    - A/B copy (7): unused A/B seeds A from live settings
      (Decay 3.3), B is an exact duplicate of A, active slot and
      live settings unchanged, A refreshed from live settings
      before copying (4.4), copy while B is active writes A's
      stored snapshot (5.0) into B, slot/live sound untouched
      while B is active, copied B survives state save/load.
    - Factory presets (16): preset count is 13; every preset
      applies cleanly over a 2.5 s impulse render - all finite,
      peaks 0.013-0.058 (< 4.0 bound), every parameter value
      inside its range after application; spot checks confirm
      the documented mappings (Percussion Plate = Vocal Plate /
      Decay 2.2 / Diffusion 59; Concert Hall B = Damping 4400 /
      Bass Decay 1.50).
  - SPEC.md gained section 11 (research summary, mapping table,
    honest limits, copy button as 11.3) and its section 6 / status
    header were updated; README preset table now lists all 13,
    with the mapping note and a v1.2.0 history entry.
  - GitHub upload / Mac build of v1.2.0: NOT done - awaiting user
    instruction (the repo rename to reviverb-224-plugin is still
    scheduled to happen together with that build). DAW check of
    v1.2.0 is therefore also still outstanding.

## 2026-12-10 - Pending for next update: preset re-selection fix

- User decision (2026-12-10): port the preset re-selection fix
  (corrected pattern in ReviDrum V v1.2.2) into this plugin as part of its
  NEXT update. Do NOT rebuild or release for this fix alone.
- Defect: re-selecting the currently displayed preset does
  nothing - the ComboBox suppresses the change notification
  when the selected id is unchanged, and the processor's
  preset-apply poll skips unchanged selector values - so after
  tweaking knobs there is no way to re-apply the shown preset.
- Fix pattern (CORRECTED 2026-12-10): editor-side plain
  button trigger (PresetMenuButton -> openPresetMenu() showing
  the editor's own PopupMenu) plus processor-side
  requestPresetReapply() honoured by the apply poll, as
  implemented in ReviDrum V v1.2.2 and now in the shared
  template (~/workspace/vst-template/, see TEMPLATE-NOTES.md).
  Do NOT use the earlier v1.2.1 PresetComboBox showPopup()
  override: it latches JUCE ComboBox's private menuActive
  flag, so the menu opens only once (user-reported in DAW).
- Registration only: no source changes, no version bump.
- -> Folded into the v1.2.0 build on 2026-12-26 (see the
  2026-12-26 entry at the end of this file).

## Pending for next update (recorded 2026-12-11, user request)
- README install section: Automator folder-action explanation added
  locally (auto-remove quarantine on copy into VST3/Components).
  Include README.md in the next GitHub upload/build; no standalone
  rebuild or upload for this alone.
  -> Included in the v1.2.0 upload on 2026-12-26 (verified present
  in the uploaded README, with real-path xattr commands).


## 元ネタ固有名詞のぼかし（保留・2026-12-13）

- 次回のソース修正・ビルド・GitHub反映のタイミングで、README.md / SPEC.md / PROGRESS.md / ソース・テスト内コメントに残る元ネタ固有名詞を、一般的な表現へぼかすか削除する（ユーザー指示 2026-12-13）。この作業だけのための単独アップロード・単独ビルドはしない。→ 2026-12-26 の v1.2.0 ビルドで実施済み（grep 0件を確認）。
- 型番だけの表記（オペアンプ型番、テープ型番など）はそのままでよい。ハース効果・Dattorro型のような学術・一般用語も残す。
- 免責文でメーカー名を挙げる形も対象。製品名・プラグインコード・バンドルID・パラメーターID・保存形式は変えない。

## Pending - at next build (noted 2026-12-14)
- Rename the build artifact RetroVerb224-macOS -> ReviVerb224-macOS (user rule 2026-12-14:
  renamed plugins' artifact names follow the new product name, past
  and future; fold into the next build, no standalone rebuild).
  Edit .github/workflows/build-mac.yml: the ditto zip name, the
  upload-artifact name, and the artifact path. Also update
  README/PROGRESS artifact-name mentions if any. Plugin contents
  unchanged.
  -> Done in the v1.2.0 build on 2026-12-26 (workflow + README).

## 2026-12-26 - v1.2.0 build: pending items folded in
- User instructed the Mac build. Folded in all registered
  pending items first: preset re-selection fix (template pattern -
  PresetMenuButton + editor PopupMenu with factory presets,
  "User: <name>" user presets and Save/Delete in the one menu +
  requestPresetReapply; JUCE_MODAL_LOOPS_PERMITTED=1 added to the
  TEST target only for the editor-sequence tests), A->B copy
  button already ">" (ASCII) at 28 px (selector row 646 <= 648,
  slack 2; stale layout comment corrected), public-text trademark
  scrub (README/SPEC/PROGRESS/source+test comments, grep 0 hits
  for the original maker/product names), artifact rename
  RetroVerb224-macOS -> ReviVerb224-macOS (workflow zip /
  upload-artifact name / path + README), README Automator
  folder-action explanation + real-path xattr commands verified
  present. SPEC.md gained section 12; README changelog updated.
- Local Linux build OK (serial -j1, shared JUCE source,
  x11-headers include workaround); test harness ALL 69 checks
  PASSED (61 previous, thresholds unchanged + 8 editor-sequence:
  editor creates headlessly; preset menu opens (1st time);
  selecting Vocal Hall applies it (Decay 2.80); menu opens again
  after selecting; re-selecting the shown preset after editing
  Decay to 4.0 restores 2.80; closing the menu without selecting
  changes nothing; A/B buttons found; A/B edits survive switching
  away and back (A 1.70 / B 2.90)). ui-capture.png re-rendered
  (1360x760, 2x; old file deleted first) and checked by eye:
  title "ReviVerb 224", Program combo + Preset menu button
  showing "Init" with drop arrow, A / ">" / B, ON toggle, all 11
  knobs with labels and value boxes, v1.2.0 bottom right - no
  overflow, overlap or clipped labels.
- Upload set (14 files; Tools/ and ui-capture.png are local-only
  and NOT uploaded): LICENSE, README.md, SPEC.md, PROGRESS.md,
  CMakeLists.txt, .gitignore, Source/Verb224Reverb.h,
  Source/ParameterSnapshot.h (NEW - not yet in the repo; its
  omission breaks CMake configure), Source/PluginProcessor.h,
  Source/PluginProcessor.cpp, Source/PluginEditor.h,
  Source/PluginEditor.cpp, Test/TestMain.cpp,
  .github/workflows/build-mac.yml.
- GitHub upload / repository rename (retro-verb-224-plugin ->
  reviverb-224-plugin) / Actions Mac build: to be done via the
  signed-in browser route together with this build; the result
  (run number/URL, artifact, vtool minos) is appended here after
  the build. DAW check of v1.2.0 pending.

## 2026-12-26 - v1.2.0 Mac build succeeded

- Folded in before upload: preset re-selection fix (button +
  own PopupMenu + requestPresetReapply, editor sequence tests
  added), A/B copy button confirmed ">" 28 px, trademark cleanup
  of public text (grep 0 hits on the upload set), artifact rename
  to ReviVerb224-macOS, README Automator explanation.
- Local Linux build OK, all 69 tests passed (61 existing,
  thresholds unchanged + 8 editor sequence), ui-capture.png
  checked, no overflow/overlap/clipping.
- Repository renamed retro-verb-224-plugin ->
  reviverb-224-plugin; 14 files uploaded via signed-in browser
  (4 commits; LICENSE/.gitignore unchanged). New file
  Source/ParameterSnapshot.h confirmed present in the repo.
- Actions Run #5 attempt 1 failed to acquire a runner
  (hosted runner / internal server error); rerun with no code
  change, attempt 2 succeeded, total 17m50s (job 14m23s):
  https://github.com/keiso2026/reviverb-224-plugin/actions/runs/51892201299
- Artifact ReviVerb224-macOS (12.6 MB) downloaded and verified:
  contains ReviVerb 224.vst3 and ReviVerb 224.component,
  version 1.2.0.
- vtool minos actually printed: VST3 / AU / Standalone all
  Intel 10.13 / Apple Silicon 11.0.
- DAW check of v1.2.0: not yet.
- DAW check of v1.2.0: confirmed by user 2026-12-26.
- 2026-12-26: user requested a UI redesign in the style of
  ReviVerb 480 v1.3.0 (dark panel, LCD-style Program/Preset
  displays, knob value arcs), with a different accent colour
  than 480's green, knob layout top row 5 (Pre-Delay at top
  right) / bottom row 6 (Bass Decay + Damping bottom left,
  Mix + Output bottom right), Low Cut / High Cut placed with a
  future 480 addition in mind for a unified layout, same font
  as 480, uppercase labels only.

## 2026-12-26 - v1.3.0 UI redesign (source only, not built)

- User approved mockup B (blue accent) on 2026-12-26. Editor
  rewritten in the ReviVerb 480 v1.3.0 design language: dark
  panel + corner screws, LCD-style Program/Preset display-frame
  buttons with own PopupMenus, red LED ON, A / ">" (28 px) / B,
  knobs with blue value arcs (accent 0xff3ec7ff sampled from the
  mockup), uppercase letter-spaced labels, same font spec as
  480, window 720x420 (was 680x380), title "REVIVERB 224".
- Knob layout: top row 5 = Decay / Diffusion / Chorus / Width /
  Pre-Delay (top-right end); bottom row 6 = Bass Decay / Damping
  (bottom-left) / Low Cut / High Cut (centre, to unify with a
  future 480 addition) / Mix / Output (bottom-right). Top-row
  values in LCD boxes, bottom-row values as blue text.
- Program selector moved from ComboBox to the same LCD button +
  own PopupMenu pattern as Preset (preset re-selection fix and
  user preset Save/Delete behaviour unchanged). Factory preset /
  program menu names now read from the choice parameters.
- Editor-only change: DSP, parameter IDs/ranges/defaults, state
  format, user preset format/folder, code RV24, bundle ID
  unchanged. Version 1.2.0 -> 1.3.0.
- Local Linux build OK (serial -j1, x11-headers include
  workaround). Tests ALL 73 PASSED (69 existing, thresholds
  unchanged + 4 new program-menu editor sequence checks: menu
  opens with 4 programs, selecting applies, menu reopens,
  dismiss changes nothing). ui-capture.png re-rendered and
  checked against mockup B: no overflow/overlap/clipping
  (BASS DECAY / PRE-DELAY labels fit). One deliberate deviation
  from the mockup: Program/Preset LCD widths follow 480
  (264/208) so long preset names fit.
- Public-text trademark grep on the upload set: 0 hits (one
  pre-existing original-product type name in SPEC section 8
  genericised).
- GitHub upload / Mac build: NOT done - awaiting user
  instruction.
