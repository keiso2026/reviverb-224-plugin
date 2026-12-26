// Headless DSP sanity test for ReviVerb 224.
// Renders an impulse through the processor at 48 kHz and checks:
//  - Small Hall: -60 dB tail time follows Decay (0.5 s vs 2.0 s).
//  - Programs differ: Room and Large Hall renders of the same impulse
//    are measurably different from Small Hall (tank tuning switches).
//  - Chorus: Chorus 80 render differs measurably from Chorus 0
//    (modulation present); Chorus 0 render is finite and stable.
//  - All renders finite and bounded; stereo decorrelated; bypass is
//    dry-only with no tail.
// v1.1 additions:
//  - Pre-Delay change mid-render (dual-tap crossfade): output stays
//    finite and click-free (no varispeed glide artefacts).
//  - Program change mid-render (wet fade): finite and click-free.
//  - Snapshot JSON / user preset file round-trips, A/B capture /
//    apply, A/B persistence in the DAW state, and loading a
//    v1.0.0-style state without A/B data.
// v1.2 additions:
//  - Factory presets: 13 in total; every preset applies cleanly
//    (finite, bounded render, all parameter values in range), and
//    two of the hardware-mapped presets match their documented
//    values.
//  - A/B copy A -> B: seeds / refreshes A as specified, duplicates
//    it into B, never switches the active slot or changes the live
//    settings, and the copied B persists in the DAW state.
// Editor sequences (preset re-selection fix, folded in 2026-12-26):
//  - preset menu opens, selecting applies, menu opens again,
//    re-selecting the shown preset restores its value, closing
//    without selecting changes nothing, A/B edits survive
//    switching away and back (headless, via the editor's
//    presenter test hook and the actual A/B buttons).
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/ParameterSnapshot.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int impulseSample = 5120; // block 10

void setParam (RetroVerb224AudioProcessor& proc, const char* id, float plainValue)
{
    if (auto* param = proc.getValueTreeState().getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

struct RenderResult
{
    std::vector<float> left, right;
    double peak = 0.0;
    bool finite = true;
    double diffRms = 0.0, outRms = 0.0;

    double tailMinus60dB() const
    {
        const int win = 1200; // 25 ms
        std::vector<double> wins;
        for (int s = impulseSample; s + win <= (int) left.size(); s += win)
        {
            double sum = 0.0;
            for (int i = s; i < s + win; ++i)
                sum += 0.5 * ((double) left[(size_t) i] * left[(size_t) i]
                            + (double) right[(size_t) i] * right[(size_t) i]);
            wins.push_back (std::sqrt (sum / win));
        }
        double peakRms = 0.0; int peakIdx = 0;
        for (int i = 0; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] > peakRms) { peakRms = wins[(size_t) i]; peakIdx = i; }
        const double thr = peakRms * 0.001;
        for (int i = peakIdx + 1; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] < thr) return (i - peakIdx) * 0.025;
        return -1.0;
    }
};

// RMS of (a - b) over both channels, relative measure for render pairs.
double pairDiffRms (const RenderResult& a, const RenderResult& b)
{
    const size_t n = std::min (a.left.size(), b.left.size());
    if (n == 0) return 0.0;
    double sum = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double dl = (double) a.left[i] - b.left[i];
        const double dr = (double) a.right[i] - b.right[i];
        sum += 0.5 * (dl * dl + dr * dr);
    }
    return std::sqrt (sum / (double) n);
}

RenderResult renderImpulse (int program, float decaySeconds, float chorusPercent, bool bypass, double seconds)
{
    RetroVerb224AudioProcessor proc;
    proc.prepareToPlay (sampleRate, 512);
    setParam (proc, RetroVerb224AudioProcessor::mixParameterID, 100.0f);
    setParam (proc, RetroVerb224AudioProcessor::preDelayParameterID, 0.0f);
    setParam (proc, RetroVerb224AudioProcessor::programParameterID, (float) program);
    setParam (proc, RetroVerb224AudioProcessor::decayParameterID, decaySeconds);
    setParam (proc, RetroVerb224AudioProcessor::chorusParameterID, chorusPercent);
    if (bypass)
        setParam (proc, RetroVerb224AudioProcessor::bypassParameterID, 1.0f);

    const int blockSize = 512;
    const int numBlocks = (int) (seconds * sampleRate / blockSize);
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    RenderResult result;
    result.left.reserve ((size_t) numBlocks * blockSize);
    result.right.reserve ((size_t) numBlocks * blockSize);
    double diffSum = 0.0, outSum = 0.0;
    long long total = 0;
    bool impulseDone = false;
    for (int b = 0; b < numBlocks; ++b)
    {
        buffer.clear();
        if (! impulseDone && b >= 10)
        {
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            impulseDone = true;
        }
        proc.processBlock (buffer, midi);
        for (int n = 0; n < blockSize; ++n)
        {
            const float l = buffer.getSample (0, n);
            const float r = buffer.getSample (1, n);
            if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
            result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
            result.left.push_back (l);
            result.right.push_back (r);
            diffSum += (double) (l - r) * (l - r);
            outSum += 0.5 * ((double) l * l + (double) r * r);
            ++total;
        }
    }
    result.diffRms = std::sqrt (diffSum / (double) std::max<long long> (1, total));
    result.outRms  = std::sqrt (outSum  / (double) std::max<long long> (1, total));
    proc.releaseResources();
    return result;
}

// --- v1.1: parameter change continuity -------------------------------------
// Feeds a steady 440 Hz sine (amplitude 0.5) and changes one parameter
// at t = 1.0 s. Reports the largest sample-to-sample step of the mono
// mix in a steady window before the change and in the 0.35 s after
// it. A click / glide artefact would show up as a step far above the
// steady-state slope of the signal.
struct ChangeResult
{
    bool finite = true;
    double peak = 0.0;
    double maxStepSteady = 0.0;
    double maxStepAfterChange = 0.0;
};

ChangeResult renderSineChange (bool changePreDelay, bool changeProgram)
{
    RetroVerb224AudioProcessor proc;
    proc.prepareToPlay (sampleRate, 512);
    setParam (proc, RetroVerb224AudioProcessor::mixParameterID, 100.0f);
    setParam (proc, RetroVerb224AudioProcessor::preDelayParameterID, 20.0f);
    setParam (proc, RetroVerb224AudioProcessor::programParameterID, (float) Verb224Reverb::SmallHall);
    setParam (proc, RetroVerb224AudioProcessor::decayParameterID, 2.0f);
    setParam (proc, RetroVerb224AudioProcessor::chorusParameterID, 0.0f);

    const int blockSize = 512;
    const int totalSamples = (int) (3.0 * sampleRate);
    const int changeAt = (int) sampleRate; // t = 1.0 s
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    ChangeResult result;
    double phase = 0.0;
    const double phaseInc = 2.0 * 3.141592653589793 * 440.0 / sampleRate;
    double prevMono = 0.0;
    bool changed = false;
    for (int start = 0; start < totalSamples; start += blockSize)
    {
        buffer.clear();
        for (int n = 0; n < blockSize; ++n)
        {
            const int idx = start + n;
            if (! changed && idx >= changeAt)
            {
                if (changePreDelay)
                    setParam (proc, RetroVerb224AudioProcessor::preDelayParameterID, 200.0f);
                if (changeProgram)
                    setParam (proc, RetroVerb224AudioProcessor::programParameterID, (float) Verb224Reverb::LargeHall);
                changed = true;
            }
            const float s = (float) (0.5 * std::sin (phase));
            phase += phaseInc;
            buffer.setSample (0, n, s);
            buffer.setSample (1, n, s);
        }
        proc.processBlock (buffer, midi);
        for (int n = 0; n < blockSize; ++n)
        {
            const int idx = start + n;
            const float l = buffer.getSample (0, n);
            const float r = buffer.getSample (1, n);
            if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
            result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
            const double mono = 0.5 * ((double) l + (double) r);
            const double step = std::abs (mono - prevMono);
            prevMono = mono;
            if (idx >= changeAt / 2 && idx < changeAt)
                result.maxStepSteady = std::max (result.maxStepSteady, step);
            if (idx >= changeAt && idx < changeAt + (int) (0.35 * sampleRate))
                result.maxStepAfterChange = std::max (result.maxStepAfterChange, step);
        }
    }
    proc.releaseResources();
    return result;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    int failures = 0;
    auto check = [&failures] (bool ok, const char* what)
    {
        std::printf ("%s: %s\n", ok ? "PASS" : "FAIL", what);
        if (! ok) ++failures;
    };

    // --- Small Hall: tail follows Decay ---
    auto short_ = renderImpulse (Verb224Reverb::SmallHall, 0.5f, 0.0f, false, 4.0);
    auto long_  = renderImpulse (Verb224Reverb::SmallHall, 2.0f, 0.0f, false, 8.0);
    const double shortTail = short_.tailMinus60dB();
    const double longTail  = long_.tailMinus60dB();
    std::printf ("SmallHall 0.5s: peak=%.3f tail-60dB=%.2fs finite=%d\n", short_.peak, shortTail, (int) short_.finite);
    std::printf ("SmallHall 2.0s: peak=%.3f tail-60dB=%.2fs diff/out=%.2f finite=%d\n",
                 long_.peak, longTail,
                 long_.outRms > 0.0 ? long_.diffRms / long_.outRms : 0.0, (int) long_.finite);
    check (short_.finite && long_.finite, "Small Hall renders finite (no NaN/inf)");
    check (short_.peak > 0.01 && short_.peak < 4.0 && long_.peak > 0.01 && long_.peak < 4.0,
           "Small Hall peaks audible and bounded");
    check (shortTail > 0.1 && shortTail < 1.8, "Decay 0.5 tail roughly 0.5 s");
    check (longTail > 1.0 && longTail < 4.5, "Decay 2.0 tail roughly 2 s");
    check (shortTail < longTail, "tail length follows Decay");
    check (long_.outRms > 0.0 && long_.diffRms > 0.5 * long_.outRms,
           "stereo output decorrelated (diff RMS > 0.5 x output RMS)");

    // --- Programs differ (same Decay 2.0, Chorus 0) ---
    auto room = renderImpulse (Verb224Reverb::Room, 2.0f, 0.0f, false, 6.0);
    auto large = renderImpulse (Verb224Reverb::LargeHall, 2.0f, 0.0f, false, 6.0);
    auto plate = renderImpulse (Verb224Reverb::VocalPlate, 2.0f, 0.0f, false, 6.0);
    auto base6 = renderImpulse (Verb224Reverb::SmallHall, 2.0f, 0.0f, false, 6.0);
    const double dRoom = pairDiffRms (base6, room);
    const double dLarge = pairDiffRms (base6, large);
    const double dPlate = pairDiffRms (base6, plate);
    std::printf ("Program diff vs SmallHall: Room=%.5f LargeHall=%.5f VocalPlate=%.5f (base outRms=%.5f)\n",
                 dRoom, dLarge, dPlate, base6.outRms);
    check (room.finite && large.finite && plate.finite, "all program renders finite");
    check (room.peak > 0.01 && large.peak > 0.01 && plate.peak > 0.01, "all programs audible");
    check (dRoom > 0.3 * base6.outRms, "Room render differs from Small Hall (diff > 0.3 x out RMS)");
    check (dLarge > 0.3 * base6.outRms, "Large Hall render differs from Small Hall (diff > 0.3 x out RMS)");
    check (dPlate > 0.3 * base6.outRms, "Vocal Plate render differs from Small Hall (diff > 0.3 x out RMS)");

    // --- Chorus: 80 vs 0 must differ (modulation present) ---
    auto chorusOn = renderImpulse (Verb224Reverb::SmallHall, 2.0f, 80.0f, false, 6.0);
    const double dChorus = pairDiffRms (base6, chorusOn);
    std::printf ("Chorus diff (80 vs 0): %.5f (base outRms=%.5f) chorusOn peak=%.3f finite=%d\n",
                 dChorus, base6.outRms, chorusOn.peak, (int) chorusOn.finite);
    check (chorusOn.finite && chorusOn.peak > 0.01 && chorusOn.peak < 4.0, "Chorus 80 render finite, audible, bounded");
    check (dChorus > 0.2 * base6.outRms, "Chorus 80 differs from Chorus 0 (modulation present, diff > 0.2 x out RMS)");

    // --- Bypass: dry only, no tail ---
    auto bypassed = renderImpulse (Verb224Reverb::SmallHall, 2.0f, 35.0f, true, 3.0);
    const double byTail = bypassed.tailMinus60dB();
    std::printf ("Bypass: peak=%.3f tail-60dB=%.2fs finite=%d\n", bypassed.peak, byTail, (int) bypassed.finite);
    check (bypassed.finite && bypassed.peak > 0.9 && bypassed.peak < 1.1, "bypass passes the dry impulse at unity");
    check (byTail >= 0.0 && byTail < 0.3, "bypass has no reverb tail");

    // --- v1.1: Pre-Delay change (dual-tap crossfade, no varispeed) ---
    {
        auto ch = renderSineChange (true, false);
        std::printf ("PreDelay change 20->200 ms: peak=%.3f stepSteady=%.4f stepAfter=%.4f finite=%d\n",
                     ch.peak, ch.maxStepSteady, ch.maxStepAfterChange, (int) ch.finite);
        check (ch.finite && ch.peak > 0.01 && ch.peak < 4.0, "Pre-Delay change render finite and bounded");
        check (ch.maxStepAfterChange < 0.30, "Pre-Delay change produces no click (max step < 0.30)");
        check (ch.maxStepAfterChange < 6.0 * ch.maxStepSteady + 0.05,
               "Pre-Delay change step stays near the steady-state slope (no glide artefact)");
    }

    // --- v1.1: Program change (wet fade) ---
    {
        auto ch = renderSineChange (false, true);
        std::printf ("Program change SmallHall->LargeHall: peak=%.3f stepSteady=%.4f stepAfter=%.4f finite=%d\n",
                     ch.peak, ch.maxStepSteady, ch.maxStepAfterChange, (int) ch.finite);
        check (ch.finite && ch.peak > 0.01 && ch.peak < 4.0, "Program change render finite and bounded");
        check (ch.maxStepAfterChange < 0.30, "Program change produces no click (max step < 0.30)");
        check (ch.maxStepAfterChange < 6.0 * ch.maxStepSteady + 0.05,
               "Program change step stays near the steady-state slope (wet fade works)");
    }

    // --- Snapshot JSON round-trip (user preset / A/B serialisation) ---
    {
        rv224::ParameterSnapshot snap;
        snap.initialised = true;
        snap.values["program"] = 2.0f;
        snap.values["decay"] = 2.5f;
        snap.values["damping"] = 12345.0f;
        snap.values["mix"] = 100.0f;
        const auto roundTripped = rv224::snapshotFromJSONString (rv224::snapshotToJSONString (snap));
        check (roundTripped == snap, "snapshot JSON round-trip preserves all values");
        check (! rv224::snapshotFromJSONString ("").initialised,
               "empty JSON string yields an uninitialised snapshot");
    }

    // --- User preset file round-trip (self-cleaning test preset) ---
    {
        const juce::String testName = "__TestRoundTrip__";
        rv224::ParameterSnapshot snap;
        snap.initialised = true;
        snap.values["decay"] = 4.25f;
        snap.values["preDelay"] = 33.0f;
        check (rv224::getUserPresetDirectory().getFullPathName()
                   .contains (juce::File::getSeparatorString() + "ReviVerb 224"
                              + juce::File::getSeparatorString() + "User Presets"),
               "user preset directory is keiso/ReviVerb 224/User Presets (renamed folder)");
        check (rv224::saveUserPreset (testName, snap), "user preset file saves");
        check (rv224::userPresetExists (testName), "user preset file exists after save");
        rv224::ParameterSnapshot loaded;
        const bool okLoad = rv224::loadUserPreset (testName, loaded);
        check (okLoad && loaded == snap, "user preset file round-trip preserves all values");
        check (rv224::listUserPresetNames().contains (testName), "user preset appears in the name list");
        check (rv224::deleteUserPreset (testName) && ! rv224::userPresetExists (testName),
               "user preset file deletes");
        check (rv224::sanitiseUserPresetName ("a/b:c") == "a-b-c", "preset name sanitiser strips path characters");
    }

    // --- A/B capture / apply on a processor instance ---
    {
        RetroVerb224AudioProcessor proc;
        auto rawValue = [&proc] (const char* id)
        {
            return proc.getValueTreeState().getRawParameterValue (id)->load();
        };
        setParam (proc, RetroVerb224AudioProcessor::decayParameterID, 5.0f);
        setParam (proc, RetroVerb224AudioProcessor::dampingParameterID, 4000.0f);
        proc.setActiveABSlot (1); // A captured; B starts as a copy
        check (proc.getActiveABSlot() == 1, "A/B: active slot switches to B");
        check (std::abs (rawValue (RetroVerb224AudioProcessor::decayParameterID) - 5.0f) < 0.01f,
               "A/B: first switch to B keeps the current settings (copy)");
        setParam (proc, RetroVerb224AudioProcessor::decayParameterID, 1.0f);
        proc.setActiveABSlot (0); // B edits auto-kept; A applied
        check (std::abs (rawValue (RetroVerb224AudioProcessor::decayParameterID) - 5.0f) < 0.01f
               && std::abs (rawValue (RetroVerb224AudioProcessor::dampingParameterID) - 4000.0f) < 1.0f,
               "A/B: switching back restores A's settings");
        proc.setActiveABSlot (1);
        check (std::abs (rawValue (RetroVerb224AudioProcessor::decayParameterID) - 1.0f) < 0.01f,
               "A/B: B's edits were auto-kept while away");

        // A/B persists through the DAW state
        juce::MemoryBlock stateData;
        proc.getStateInformation (stateData);
        RetroVerb224AudioProcessor proc2;
        proc2.setStateInformation (stateData.getData(), (int) stateData.getSize());
        check (proc2.getActiveABSlot() == 1, "A/B: active slot survives state save/load");
        check (proc2.getABSlot (0).initialised
               && std::abs (proc2.getABSlot (0).values.at ("decay") - 5.0f) < 0.01f,
               "A/B: slot A snapshot survives state save/load");
        check (proc2.getABSlot (1).initialised
               && std::abs (proc2.getABSlot (1).values.at ("decay") - 1.0f) < 0.01f,
               "A/B: slot B snapshot survives state save/load");

        // v1.0.0-style state (APVTS only, no AB child) still loads
        RetroVerb224AudioProcessor proc3;
        auto plainState = proc3.getValueTreeState().copyState();
        std::unique_ptr<juce::XmlElement> plainXml (plainState.createXml());
        juce::MemoryBlock plainData;
        proc3.copyXmlToBinary (*plainXml, plainData);
        proc3.setStateInformation (plainData.getData(), (int) plainData.getSize());
        check (! proc3.getABSlot (0).initialised && ! proc3.getABSlot (1).initialised
               && proc3.getActiveABSlot() == 0,
               "state without A/B data loads with empty slots (v1.0.0 compatible)");
    }

    // --- v1.2: A/B copy A -> B ---
    {
        // Unused A/B (both slots uninitialised): the copy seeds A
        // from the live settings first, then duplicates it into B.
        RetroVerb224AudioProcessor proc;
        auto rawValue = [&proc] (const char* id)
        {
            return proc.getValueTreeState().getRawParameterValue (id)->load();
        };
        setParam (proc, RetroVerb224AudioProcessor::decayParameterID, 3.3f);
        proc.copyABSlotAToB();
        check (proc.getABSlot (0).initialised
               && std::abs (proc.getABSlot (0).values.at ("decay") - 3.3f) < 0.01f,
               "A/B copy: unused A/B seeds A from the live settings");
        check (proc.getABSlot (1).initialised && proc.getABSlot (1) == proc.getABSlot (0),
               "A/B copy: B is an exact duplicate of A");
        check (proc.getActiveABSlot() == 0
               && std::abs (rawValue (RetroVerb224AudioProcessor::decayParameterID) - 3.3f) < 0.01f,
               "A/B copy: active slot and live settings unchanged");

        // A active with edits: copying refreshes A from the live
        // settings before duplicating.
        setParam (proc, RetroVerb224AudioProcessor::decayParameterID, 4.4f);
        proc.copyABSlotAToB();
        check (std::abs (proc.getABSlot (1).values.at ("decay") - 4.4f) < 0.01f,
               "A/B copy: A refreshed from live settings before copying");

        // B active: copying writes A's stored snapshot into B
        // without switching the active slot or touching the sound.
        RetroVerb224AudioProcessor procB;
        auto rawValueB = [&procB] (const char* id)
        {
            return procB.getValueTreeState().getRawParameterValue (id)->load();
        };
        setParam (procB, RetroVerb224AudioProcessor::decayParameterID, 5.0f);
        procB.setActiveABSlot (1); // A captured (5.0); B starts as copy
        setParam (procB, RetroVerb224AudioProcessor::decayParameterID, 1.0f); // B edits
        procB.copyABSlotAToB();
        check (procB.getABSlot (1).initialised
               && std::abs (procB.getABSlot (1).values.at ("decay") - 5.0f) < 0.01f,
               "A/B copy: while B is active, B receives A's stored snapshot");
        check (procB.getActiveABSlot() == 1
               && std::abs (rawValueB (RetroVerb224AudioProcessor::decayParameterID) - 1.0f) < 0.01f,
               "A/B copy: while B is active, slot and live sound stay untouched");

        // The copied B rides along in the DAW state (ABState).
        juce::MemoryBlock stateData;
        procB.getStateInformation (stateData);
        RetroVerb224AudioProcessor procB2;
        procB2.setStateInformation (stateData.getData(), (int) stateData.getSize());
        check (procB2.getABSlot (1).initialised
               && std::abs (procB2.getABSlot (1).values.at ("decay") - 5.0f) < 0.01f,
               "A/B copy: copied B survives state save/load");
    }

    // --- v1.2: factory presets - count, clean application, ranges ---
    {
        RetroVerb224AudioProcessor countProc;
        auto* presetChoice = dynamic_cast<juce::AudioParameterChoice*> (
            countProc.getValueTreeState().getParameter (
                RetroVerb224AudioProcessor::presetParameterID));
        check (presetChoice != nullptr && presetChoice->getAllValueStrings().size() == 13,
               "factory preset count is 13 (v1.2)");

        const auto presetNames = presetChoice != nullptr
                                     ? presetChoice->getAllValueStrings()
                                     : juce::StringArray {};
        for (int idx = 0; idx < presetNames.size(); ++idx)
        {
            RetroVerb224AudioProcessor proc;
            proc.prepareToPlay (sampleRate, 512);
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            buffer.clear();
            proc.processBlock (buffer, midi); // settle lastPreset tracking
            setParam (proc, RetroVerb224AudioProcessor::presetParameterID, (float) idx);

            bool finite = true;
            double peak = 0.0;
            const int blocks = (int) (2.5 * sampleRate / 512);
            for (int b = 0; b < blocks; ++b)
            {
                buffer.clear();
                if (b == 0)
                {
                    buffer.setSample (0, 0, 1.0f);
                    buffer.setSample (1, 0, 1.0f);
                }
                proc.processBlock (buffer, midi);
                for (int n = 0; n < buffer.getNumSamples(); ++n)
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        const float s = buffer.getSample (ch, n);
                        if (! std::isfinite (s)) finite = false;
                        peak = std::max (peak, (double) std::abs (s));
                    }
            }

            bool inRange = true;
            for (auto* p : proc.getParameters())
            {
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                {
                    const auto range = rp->getNormalisableRange();
                    const double v = range.convertFrom0to1 (rp->getValue());
                    const double eps = 0.001 * (range.end - range.start) + 1.0e-4;
                    if (v < range.start - eps || v > range.end + eps)
                        inRange = false;
                }
            }

            char msg[256];
            std::snprintf (msg, sizeof (msg),
                           "factory preset %d (%s) applies cleanly (finite, bounded, all values in range)",
                           idx, presetNames[idx].toRawUTF8());
            std::printf ("Preset %d (%s): peak=%.3f finite=%d inRange=%d\n",
                         idx, presetNames[idx].toRawUTF8(), peak, (int) finite, (int) inRange);
            check (finite && peak > 0.001 && peak < 4.0 && inRange, msg);
            proc.releaseResources();
        }

        // Spot-check the documented hardware mapping (SPEC.md 11):
        // Percussion Plate = Vocal Plate program, Decay 2.2 (Mid),
        // Diffusion 59 (37/63); Concert Hall B Damping 4400 (Treble
        // Decay), Bass Decay 1.50 (3.0 / 2.0).
        auto applyAndGet = [] (int presetIdx, const char* id)
        {
            RetroVerb224AudioProcessor proc;
            proc.prepareToPlay (sampleRate, 512);
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            buffer.clear();
            proc.processBlock (buffer, midi);
            setParam (proc, RetroVerb224AudioProcessor::presetParameterID, (float) presetIdx);
            buffer.clear();
            proc.processBlock (buffer, midi);
            const float v = proc.getValueTreeState().getRawParameterValue (id)->load();
            proc.releaseResources();
            return v;
        };
        check (std::abs (applyAndGet (9, RetroVerb224AudioProcessor::programParameterID)
                         - (float) Verb224Reverb::VocalPlate) < 0.01f
               && std::abs (applyAndGet (9, RetroVerb224AudioProcessor::decayParameterID) - 2.2f) < 0.01f
               && std::abs (applyAndGet (9, RetroVerb224AudioProcessor::diffusionParameterID) - 59.0f) < 0.6f,
               "Percussion Plate matches the documented P5 mapping (Vocal Plate / 2.2 s / Diffusion 59)");
        check (std::abs (applyAndGet (5, RetroVerb224AudioProcessor::dampingParameterID) - 4400.0f) < 15.0f
               && std::abs (applyAndGet (5, RetroVerb224AudioProcessor::bassDecayParameterID) - 1.50f) < 0.01f,
               "Concert Hall B matches the documented P1 mapping (Damping 4400 / Bass Decay 1.50)");
    }


    // ---- Editor sequences (preset re-selection fix, folded in
    // 2026-12-26 from the shared template / ReviVerb 140 pattern:
    // plain PresetMenuButton -> openPresetMenu() + processor
    // requestPresetReapply()). These drive the actual editor +
    // menu-callback path headlessly via the presenter test hook,
    // not just processor functions. ----
    {
        RetroVerb224AudioProcessor proc;
        proc.prepareToPlay (sampleRate, 512);
        std::unique_ptr<RetroVerb224AudioProcessorEditor> editor (
            dynamic_cast<RetroVerb224AudioProcessorEditor*> (proc.createEditor()));
        check (editor != nullptr, "editor: editor creates headlessly");

        std::function<void (int)> menuCallback;
        int menuItems = 0;
        editor->setPresetMenuPresenter (
            [&menuCallback, &menuItems] (juce::PopupMenu menu, std::function<void (int)> cb)
            {
                menuItems = menu.getNumItems();
                menuCallback = std::move (cb);
            });
        auto rawDecayEd = [&proc] {
            return proc.getValueTreeState()
                .getRawParameterValue (RetroVerb224AudioProcessor::decayParameterID)->load();
        };
        auto runBlock = [&proc] {
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            buffer.clear();
            proc.processBlock (buffer, midi);
        };

        runBlock(); // audio running: syncs lastPreset, as in a DAW
        // Sequence 1+2: open menu -> select Vocal Hall (id 2,
        // Decay 2.8 s) -> edit Decay -> open menu again ->
        // re-select the SAME preset -> the preset value is
        // restored. (Also proves the menu opens a second time:
        // no latched popup state.)
        editor->openPresetMenu();
        check (editor->getPresetMenuOpenCount() == 1 && menuCallback != nullptr && menuItems > 0,
               "editor sequence: preset menu opens (1st time)");
        menuCallback (2); // Vocal Hall: Decay 2.8 s
        runBlock();
        std::printf ("Editor: after selecting Vocal Hall, decay=%.2f (expect 2.80)\n", rawDecayEd());
        check (std::abs (rawDecayEd() - 2.8f) < 0.02f,
               "editor sequence: selecting a preset applies it");
        setParam (proc, RetroVerb224AudioProcessor::decayParameterID, 4.0f); // edit
        editor->openPresetMenu();
        check (editor->getPresetMenuOpenCount() == 2,
               "editor sequence: preset menu opens again after selecting");
        menuCallback (2); // re-select the currently shown preset
        runBlock();
        std::printf ("Editor: after re-selecting Vocal Hall, decay=%.2f (expect 2.80)\n", rawDecayEd());
        check (std::abs (rawDecayEd() - 2.8f) < 0.02f,
               "editor sequence: re-selecting the shown preset restores its value");

        // Sequence 3: open menu -> close without selecting (0)
        // -> nothing changes.
        setParam (proc, RetroVerb224AudioProcessor::decayParameterID, 1.1f); // edit
        editor->openPresetMenu();
        menuCallback (0); // dismissed
        runBlock();
        check (std::abs (rawDecayEd() - 1.1f) < 0.02f,
               "editor sequence: closing the menu without selecting changes nothing");

        // Sequence 4: edit -> switch A/B away and back (through
        // the actual A/B buttons) -> the edit survives on its side.
        juce::Button* buttonA = nullptr;
        juce::Button* buttonB = nullptr;
        for (auto* child : editor->getChildren())
            if (auto* b = dynamic_cast<juce::Button*> (child))
            {
                if (b->getButtonText() == "A") buttonA = b;
                if (b->getButtonText() == "B") buttonB = b;
            }
        check (buttonA != nullptr && buttonB != nullptr,
               "editor sequence: A/B buttons found in the editor");
        // triggerClick() posts a command message; dispatch it.
        auto clickButton = [] (juce::Button* b)
        {
            b->triggerClick();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
        };
        setParam (proc, RetroVerb224AudioProcessor::decayParameterID, 1.7f); // edit on A
        clickButton (buttonB); // switch to B (starts as a copy of A)
        std::printf ("Editor A/B: after B click active=%d decay=%.2f\n", proc.getActiveABSlot(), rawDecayEd());
        setParam (proc, RetroVerb224AudioProcessor::decayParameterID, 2.9f); // edit on B
        clickButton (buttonA); // back to A
        std::printf ("Editor A/B: after A click active=%d decay=%.2f\n", proc.getActiveABSlot(), rawDecayEd());
        const float backOnA = rawDecayEd();
        clickButton (buttonB); // and back to B
        std::printf ("Editor A/B: back on A decay=%.2f (expect 1.70), back on B decay=%.2f (expect 2.90)\n",
                     backOnA, rawDecayEd());
        check (std::abs (backOnA - 1.7f) < 0.02f && std::abs (rawDecayEd() - 2.9f) < 0.02f,
               "editor sequence: A/B edits survive switching away and back");

        // Sequence 5 (v1.3.0 LCD program menu, same button + own
        // PopupMenu pattern): open -> select Room (id 4) -> open
        // again -> dismiss (0) -> program unchanged.
        std::function<void (int)> programCallback;
        int programItems = 0;
        editor->setProgramMenuPresenter (
            [&programCallback, &programItems] (juce::PopupMenu menu, std::function<void (int)> cb)
            {
                programItems = menu.getNumItems();
                programCallback = std::move (cb);
            });
        auto rawProgram = [&proc] {
            return (int) proc.getValueTreeState()
                .getRawParameterValue (RetroVerb224AudioProcessor::programParameterID)->load();
        };
        editor->openProgramMenu();
        check (editor->getProgramMenuOpenCount() == 1 && programCallback != nullptr && programItems == 4,
               "editor sequence: program menu opens (1st time, 4 programs)");
        programCallback (4); // Room
        runBlock();
        check (rawProgram() == 3,
               "editor sequence: selecting a program applies it");
        editor->openProgramMenu();
        check (editor->getProgramMenuOpenCount() == 2,
               "editor sequence: program menu opens again after selecting");
        programCallback (0); // dismissed
        runBlock();
        check (rawProgram() == 3,
               "editor sequence: closing the program menu without selecting changes nothing");

        editor.reset();
        proc.releaseResources();
    }

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
