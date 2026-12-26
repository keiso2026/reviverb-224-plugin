#include "PluginProcessor.h"
#include "PluginEditor.h"

// Layout (window 720x420, approved mockup B 2026-12-26; same
// geometry language as ReviVerb 480 v1.3.0, blue accent instead of
// green; all coordinates absolute):
//   title            y 12..44, centred, letter-spaced uppercase
//   selector row     y 58..92 (34): Program LCD 36..300 (264),
//                    gap 12, Preset LCD 312..520 (208), gap 12,
//                    A 532..576 (44) + 6 + copy ">" 582..610 (28)
//                    + 6 + B 616..660 (44), ON LED centred x 676
//                    (power button bounds 648..704, y 52..112)
//   top row (5)      labels y 114..134, knob centres y 188
//                    (slider bounds 104x104, body r 36 + ticks to
//                    r 48 -> y 140..236, clear of the labels),
//                    value LCD boxes y 248..270 (92 wide);
//                    centres x 84 / 222 / 360 / 498 / 636
//                    (step 138, columns 138 wide: "DIFFUSION" /
//                    "PRE-DELAY" at 12 px letter-spaced are
//                    ~85 px, value boxes 92 <= 138)
//   bottom row (6)   labels y 284..302, knob centres y 340
//                    (slider bounds 84x84, ticks to r 41 ->
//                    y 299..381), value text y 382..400;
//                    centres x 70 / 188 / 306 / 424 / 542 / 660
//                    (step 118, name labels 118 wide: the longest,
//                    "BASS DECAY" at 11 px letter-spaced, is
//                    ~95 px, so no clipping; rightmost label
//                    601..719, text itself centred well inside)
//   version label    bottom-right y 402..416, right edge x 694
//                    (clear of the corner screw at x 706 and of
//                    the Output value text ending y 400)

namespace
{
const juce::Colour panelTop    { 0xff26282c };
const juce::Colour panelBottom { 0xff18191c };
const juce::Colour panelBorder { 0xff464a50 };
const juce::Colour labelColour { 0xffc4c8ce };
const juce::Colour lcdBg       { 0xff04141f };
const juce::Colour lcdBlue    { 0xff3ec7ff };
const juce::Colour lcdBlueDim { 0xff2f86ad };
const juce::Colour ledRed      { 0xffff4637 };
const juce::Colour buttonFill  { 0xff282a2e };
const juce::Colour buttonFillOn { 0xff3a3e44 };
const juce::Colour buttonEdge  { 0xff60646a };

juce::Font trackedFont (float size, int style, float kerning)
{
    juce::Font font (juce::FontOptions (size, style));
    font.setExtraKerningFactor (kerning);
    return font;
}

juce::Font monoFont (float size)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                          size, juce::Font::bold));
}
} // namespace

//==============================================================================
// LCD-style menu trigger (Program / Preset)
void LcdMenuButton::setDisplayedText (const juce::String& newText)
{
    if (displayedText != newText)
    {
        displayedText = newText;
        repaint();
    }
}

void LcdMenuButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (lcdBg);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (juce::Colour (0xff05070a));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.5f);
    g.setColour (juce::Colours::white.withAlpha (highlighted || down ? 0.16f : 0.07f));
    g.drawRoundedRectangle (bounds.reduced (1.5f), 3.0f, 1.0f);

    // Small caption on the left, value in large mono type after it.
    g.setColour (lcdBlueDim);
    g.setFont (trackedFont (10.0f, juce::Font::plain, 0.18f));
    g.drawText (caption, getLocalBounds().withX (14).withWidth (72),
                juce::Justification::centredLeft, false);

    auto valueArea = getLocalBounds().withX (86).withRight (getWidth() - 10);
    float size = 16.0f;
    while (size > 9.0f
           && juce::GlyphArrangement::getStringWidth (monoFont (size), displayedText)
                  > (float) valueArea.getWidth())
        size -= 0.5f;
    g.setColour (highlighted || down ? lcdBlue.brighter (0.25f) : lcdBlue);
    g.setFont (monoFont (size));
    g.drawFittedText (displayedText, valueArea, juce::Justification::centredLeft, 1, 0.7f);
}

//==============================================================================
// A / B / copy panel buttons
void PanelButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto bounds = getLocalBounds().toFloat();
    const bool on = getToggleState();
    g.setColour (on ? buttonFillOn : (highlighted || down ? buttonFill.brighter (0.12f) : buttonFill));
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (buttonEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);

    auto textArea = getLocalBounds();
    if (led && on)
    {
        const float cx = 11.0f, cy = bounds.getCentreY();
        g.setColour (ledRed.withAlpha (0.25f));
        g.fillEllipse (cx - 6.0f, cy - 6.0f, 12.0f, 12.0f);
        g.setColour (ledRed);
        g.fillEllipse (cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
        textArea = textArea.withX (12);
    }
    g.setColour (on ? juce::Colours::white : labelColour);
    g.setFont (juce::FontOptions (13.5f, juce::Font::plain));
    g.drawText (getButtonText(), textArea, juce::Justification::centred, false);
}

//==============================================================================
// ON/OFF LED button
void PowerButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const bool on = getToggleState();
    const float cx = (float) getWidth() * 0.5f, cy = 20.0f;
    if (on)
    {
        g.setColour (ledRed.withAlpha (0.22f));
        g.fillEllipse (cx - 11.0f, cy - 11.0f, 22.0f, 22.0f);
        g.setColour (ledRed);
    }
    else
    {
        g.setColour (highlighted || down ? juce::Colour (0xff5a2a26) : juce::Colour (0xff3a2320));
    }
    g.fillEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
    g.setColour (juce::Colour (0xff0c0d0e));
    g.drawEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f, 1.0f);

    g.setColour (on ? labelColour : labelColour.withAlpha (0.45f));
    g.setFont (trackedFont (10.5f, juce::Font::plain, 0.15f));
    g.drawText ("ON", getLocalBounds().withY (34).withHeight (16),
                juce::Justification::centred, false);
}

//==============================================================================
// Knob rendering: dark body, tick marks, blue value arc, white
// pointer line (mockup B).
struct RetroVerb224AudioProcessorEditor::KnobLookAndFeel final : public juce::LookAndFeel_V4
{
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override
    {
        const auto centre = juce::Point<float> ((float) x + (float) width * 0.5f,
                                                (float) y + (float) height * 0.5f);
        const float outerR = (float) juce::jmin (width, height) * 0.5f;
        const float bodyR = outerR * 0.69f;
        const float arcR = bodyR + 4.0f;
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto pointAt = [&centre] (float radius, float a)
        {
            return juce::Point<float> (centre.x + radius * std::cos (a - juce::MathConstants<float>::halfPi),
                                       centre.y + radius * std::sin (a - juce::MathConstants<float>::halfPi));
        };

        // Tick marks
        g.setColour (juce::Colour (0xff787d84));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = rotaryStartAngle
                          + (rotaryEndAngle - rotaryStartAngle) * (float) i / 10.0f;
            g.drawLine (juce::Line<float> (pointAt (bodyR + 7.0f, a), pointAt (bodyR + 12.0f, a)), 1.0f);
        }

        // Arc track + value arc
        const float arcWidth = juce::jmax (2.0f, outerR * 0.055f);
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                             rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff3a3d42));
        g.strokePath (track, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        if (sliderPos > 0.005f)
        {
            juce::Path value;
            value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                                 rotaryStartAngle, angle, true);
            g.setColour (lcdBlue);
            g.strokePath (value, juce::PathStrokeType (arcWidth, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }

        // Body
        g.setColour (juce::Colour (0xff34373c));
        g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (juce::Colour (0xff5a5f66));
        g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);
        const float innerR = bodyR * 0.78f;
        g.setColour (juce::Colour (0xff3e4147));
        g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
        g.setColour (juce::Colour (0xff282a2e));
        g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        // Knurl dots around the rim
        g.setColour (juce::Colour (0xff1e1f22));
        for (int i = 0; i < 24; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 24.0f;
            const auto p = pointAt (bodyR * 0.9f, a);
            g.fillEllipse (p.x - 1.2f, p.y - 1.2f, 2.4f, 2.4f);
        }

        // Pointer line
        g.setColour (juce::Colour (0xfff0f2f5));
        g.drawLine (juce::Line<float> (pointAt (bodyR * 0.35f, angle),
                                       pointAt (bodyR * 0.72f, angle)),
                    juce::jmax (2.5f, outerR * 0.055f));
    }
};

//==============================================================================
RetroVerb224AudioProcessorEditor::RetroVerb224AudioProcessorEditor (RetroVerb224AudioProcessor& p)
    : AudioProcessorEditor (&p),
      knobLookAndFeel (std::make_unique<KnobLookAndFeel>()),
      audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();

    // Menu item names come from the choice parameters themselves,
    // so the menus can never drift from the processor's lists.
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (
            apvts.getParameter (RetroVerb224AudioProcessor::presetParameterID)))
        factoryPresetNames = choice->choices;
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (
            apvts.getParameter (RetroVerb224AudioProcessor::programParameterID)))
        programNames = choice->choices;

    titleLabel.setText ("REVIVERB 224", juce::dontSendNotification);
    titleLabel.setFont (trackedFont (19.0f, juce::Font::bold, 0.16f));
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xffe8ebee));
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);

    // LCD menu triggers: plain buttons, own PopupMenus (see header).
    programBox.setTitle ("Program");
    programBox.onClick = [this] { openProgramMenu(); };
    addAndMakeVisible (programBox);
    presetBox.setTitle ("Preset");
    presetBox.onClick = [this] { openPresetMenu(); };
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    refreshProgramDisplay();

    // A/B comparison buttons: the active slot carries the red LED.
    // Switching auto-keeps the edits of the slot being left
    // (processor side).
    abButtonA.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    abButtonB.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };
    addAndMakeVisible (abButtonA);
    addAndMakeVisible (abButtonB);

    // Copy A -> B sits between the slot buttons (" > " ASCII at
    // 28 px: the arrow glyph rendered as "..." in the DAW). It only
    // copies the stored snapshot; it does not switch slots or
    // change the sound.
    abCopyButton.setTitle ("Copy A to B");
    abCopyButton.setTooltip ("Copy A to B");
    abCopyButton.onClick = [this] { audioProcessor.copyABSlotAToB(); updateABButtons(); };
    addAndMakeVisible (abCopyButton);
    updateABButtons();

    powerButton.setTitle ("ON/OFF");
    powerButton.setToggleState (
        apvts.getRawParameterValue (RetroVerb224AudioProcessor::bypassParameterID)->load() < 0.5f,
        juce::dontSendNotification);
    powerButton.onClick = [this]
    {
        // Toggle from the parameter's current state (the button's
        // own toggle state is display-only, synced by the timer).
        const bool currentlyOn = audioProcessor.getValueTreeState()
            .getRawParameterValue (RetroVerb224AudioProcessor::bypassParameterID)->load() < 0.5f;
        if (auto* param = audioProcessor.getValueTreeState()
                .getParameter (RetroVerb224AudioProcessor::bypassParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (currentlyOn ? 1.0f : 0.0f));
            param->endChangeGesture();
        }
        powerButton.setToggleState (! currentlyOn, juce::dontSendNotification);
    };
    addAndMakeVisible (powerButton);

    struct KnobSetup { const char* name; const char* parameterID; };
    // Top row 5 (Pre-Delay at the right end), bottom row 6 (Bass
    // Decay / Damping bottom-left, Low/High Cut centre - placed to
    // unify with a future 480 addition - Mix / Output bottom-right).
    const KnobSetup setups[11] = {
        { "DECAY",     RetroVerb224AudioProcessor::decayParameterID },
        { "DIFFUSION", RetroVerb224AudioProcessor::diffusionParameterID },
        { "CHORUS",    RetroVerb224AudioProcessor::chorusParameterID },
        { "WIDTH",     RetroVerb224AudioProcessor::widthParameterID },
        { "PRE-DELAY", RetroVerb224AudioProcessor::preDelayParameterID },
        { "BASS DECAY", RetroVerb224AudioProcessor::bassDecayParameterID },
        { "DAMPING",   RetroVerb224AudioProcessor::dampingParameterID },
        { "LOW CUT",   RetroVerb224AudioProcessor::lowCutParameterID },
        { "HIGH CUT",  RetroVerb224AudioProcessor::highCutParameterID },
        { "MIX",       RetroVerb224AudioProcessor::mixParameterID },
        { "OUTPUT",    RetroVerb224AudioProcessor::outputParameterID },
    };
    for (int i = 0; i < 11; ++i)
    {
        auto& knob = knobs[i];
        knob.parameterID = setups[i].parameterID;
        knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob.slider.setLookAndFeel (knobLookAndFeel.get());
        knob.slider.setTitle (setups[i].name);
        knob.slider.onValueChange = [this] { refreshValueLabels(); };
        addAndMakeVisible (knob.slider);

        knob.nameLabel.setText (setups[i].name, juce::dontSendNotification);
        knob.nameLabel.setFont (trackedFont (i < 5 ? 12.0f : 11.0f, juce::Font::plain, 0.12f));
        knob.nameLabel.setColour (juce::Label::textColourId, labelColour);
        knob.nameLabel.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (knob.nameLabel);

        knob.valueLabel.setFont (monoFont (i < 5 ? 13.0f : 12.0f));
        knob.valueLabel.setColour (juce::Label::textColourId, lcdBlue);
        knob.valueLabel.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (knob.valueLabel);

        knobAttachments[i] = std::make_unique<SliderAttachment> (apvts, setups[i].parameterID, knob.slider);
    }
    refreshValueLabels();

    // Version from the project definition (CMake project VERSION
    // via ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (10.5f));
    versionLabel.setJustificationType (juce::Justification::centredRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colour (0xff8c9198));
    addAndMakeVisible (versionLabel);

    setSize (720, 420);
    startTimerHz (15);
}

RetroVerb224AudioProcessorEditor::~RetroVerb224AudioProcessorEditor()
{
    stopTimer();
    for (auto& knob : knobs)
        knob.slider.setLookAndFeel (nullptr);
}

void RetroVerb224AudioProcessorEditor::timerCallback()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerb224AudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerButton.getToggleState() != effectOn)
        powerButton.setToggleState (effectOn, juce::dontSendNotification);

    // Keep the A/B LED, the program display and the factory preset
    // display in sync with changes that did not come from this
    // editor (automation, state load). While a user preset is
    // shown it owns the preset display.
    updateABButtons();
    refreshProgramDisplay();
    if (currentUserPresetName.isEmpty())
        refreshPresetSelectionDisplay();
    refreshValueLabels();
}

void RetroVerb224AudioProcessorEditor::refreshValueLabels()
{
    auto& apvts = audioProcessor.getValueTreeState();
    for (auto& knob : knobs)
    {
        // parameterID is still null for knobs not set up yet (the
        // first attachment already fires onValueChange during
        // construction).
        if (knob.parameterID == nullptr)
            continue;
        if (auto* param = apvts.getParameter (knob.parameterID))
        {
            const auto text = param->getCurrentValueAsText();
            if (knob.valueLabel.getText() != text)
                knob.valueLabel.setText (text, juce::dontSendNotification);
        }
    }
}

void RetroVerb224AudioProcessorEditor::refreshProgramDisplay()
{
    const int index = (int) audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerb224AudioProcessor::programParameterID)->load();
    if (index >= 0 && index < programNames.size())
        programBox.setDisplayedText (programNames[index].toUpperCase());
}

//==============================================================================
// Preset menu (template pattern, v1.3.0): factory presets (ids
// 1..13, driven through the preset parameter exactly as before),
// user presets (ids 1000+index, applied from their JSON files),
// and the save / delete actions (ids 9001 / 9002). The editor's
// own PopupMenu reports every chosen id - including the currently
// shown preset - and 0 when dismissed, so re-selecting re-applies
// and cancelling changes nothing.

namespace
{
constexpr int userPresetIdBase = 1000;
constexpr int saveActionId = 9001;
constexpr int deleteActionId = 9002;
} // namespace

void RetroVerb224AudioProcessorEditor::openPresetMenu()
{
    userPresetNames = audioProcessor.getUserPresetNames();
    juce::PopupMenu menu;
    const int currentId = currentPresetMenuId();
    for (int i = 0; i < factoryPresetNames.size(); ++i)
        menu.addItem (i + 1, factoryPresetNames[i], true, currentId == i + 1);
    if (! userPresetNames.isEmpty())
    {
        menu.addSeparator();
        menu.addSectionHeader ("User Presets");
        for (int i = 0; i < userPresetNames.size(); ++i)
            menu.addItem (userPresetIdBase + i, "User: " + userPresetNames[i],
                          true, currentId == userPresetIdBase + i);
    }
    menu.addSeparator();
    menu.addItem (saveActionId, "Save Current as User Preset...");
    menu.addItem (deleteActionId, "Delete User Preset...");
    ++presetMenuOpenCount;
    juce::Component::SafePointer<RetroVerb224AudioProcessorEditor> safeThis (this);
    auto callback = [safeThis] (int result)
    {
        if (auto* self = safeThis.getComponent())
            self->handlePresetMenuResult (result);
    };
    if (presetMenuPresenter != nullptr)
        presetMenuPresenter (menu, callback); // test hook only
    else
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBox), callback);
}

void RetroVerb224AudioProcessorEditor::handlePresetMenuResult (int result)
{
    if (result == 0)
        return; // dismissed: change nothing
    displayedPresetId = result;
    applyPresetMenuChoice (result);
    refreshPresetSelectionDisplay();
}

int RetroVerb224AudioProcessorEditor::currentPresetMenuId()
{
    if (currentUserPresetName.isNotEmpty())
    {
        const int idx = userPresetNames.indexOf (currentUserPresetName);
        if (idx >= 0)
            return userPresetIdBase + idx;
        currentUserPresetName.clear(); // file vanished; fall back
    }
    const int factoryIndex = (int) audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerb224AudioProcessor::presetParameterID)->load();
    return juce::jlimit (0, factoryPresetNames.size() - 1, factoryIndex) + 1;
}

void RetroVerb224AudioProcessorEditor::rebuildPresetMenu()
{
    // The menu items live only in openPresetMenu()'s PopupMenu (the
    // trigger button holds no item list), so rebuilding just
    // refreshes the names and the display.
    userPresetNames = audioProcessor.getUserPresetNames();
    refreshPresetSelectionDisplay();
}

void RetroVerb224AudioProcessorEditor::refreshPresetSelectionDisplay()
{
    displayedPresetId = currentPresetMenuId();
    juce::String text;
    if (displayedPresetId >= userPresetIdBase
        && displayedPresetId < userPresetIdBase + userPresetNames.size())
        text = "User: " + userPresetNames[displayedPresetId - userPresetIdBase];
    else if (displayedPresetId >= 1 && displayedPresetId <= factoryPresetNames.size())
        text = factoryPresetNames[displayedPresetId - 1];
    presetBox.setDisplayedText (text.toUpperCase());
}

void RetroVerb224AudioProcessorEditor::applyPresetMenuChoice (int id)
{
    if (id >= 1 && id <= factoryPresetNames.size())
    {
        currentUserPresetName.clear();
        if (auto* param = audioProcessor.getValueTreeState()
                .getParameter (RetroVerb224AudioProcessor::presetParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 ((float) (id - 1)));
            param->endChangeGesture();
            // If this preset was already current, setting the
            // parameter changed nothing, so the processor's change
            // poll would never re-apply it; the request makes the
            // next poll apply it once. When the value DID change
            // the request is harmless - the preset is still
            // applied exactly once either way.
            audioProcessor.requestPresetReapply (id - 1);
        }
        return;
    }

    if (id >= userPresetIdBase && id < userPresetIdBase + userPresetNames.size())
    {
        const auto name = userPresetNames[id - userPresetIdBase];
        if (audioProcessor.loadUserPreset (name))
            currentUserPresetName = name;
        refreshPresetSelectionDisplay();
        return;
    }

    if (id == saveActionId)
    {
        saveUserPresetFlow();
        return;
    }

    if (id == deleteActionId)
    {
        deleteUserPresetFlow();
        return;
    }
}

//==============================================================================
// Program menu: same pattern; choosing a program drives the
// program parameter exactly as the old ComboBox attachment did
// (the wet-fade on program change is processor-side, unchanged).
void RetroVerb224AudioProcessorEditor::openProgramMenu()
{
    juce::PopupMenu menu;
    const int current = (int) audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerb224AudioProcessor::programParameterID)->load();
    for (int i = 0; i < programNames.size(); ++i)
        menu.addItem (i + 1, programNames[i], true, current == i);
    ++programMenuOpenCount;
    juce::Component::SafePointer<RetroVerb224AudioProcessorEditor> safeThis (this);
    auto callback = [safeThis] (int result)
    {
        if (auto* self = safeThis.getComponent())
            self->handleProgramMenuResult (result);
    };
    if (programMenuPresenter != nullptr)
        programMenuPresenter (menu, callback); // test hook only
    else
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&programBox), callback);
}

void RetroVerb224AudioProcessorEditor::handleProgramMenuResult (int result)
{
    if (result < 1 || result > programNames.size())
        return; // dismissed: change nothing
    if (auto* param = audioProcessor.getValueTreeState()
            .getParameter (RetroVerb224AudioProcessor::programParameterID))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) (result - 1)));
        param->endChangeGesture();
    }
    refreshProgramDisplay();
}

void RetroVerb224AudioProcessorEditor::saveUserPresetFlow()
{
    auto* window = new juce::AlertWindow ("Save User Preset",
                                          "Enter a name for the current settings:",
                                          juce::AlertWindow::NoIcon);
    window->addTextEditor ("name", currentUserPresetName);
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create (
        [this, window] (int result)
        {
            if (result != 1)
            {
                refreshPresetSelectionDisplay();
                return;
            }
            const auto name = rv224::sanitiseUserPresetName (window->getTextEditorContents ("name"));
            if (name.isEmpty())
            {
                refreshPresetSelectionDisplay();
                return;
            }
            auto doSave = [this, name]
            {
                if (audioProcessor.saveUserPreset (name))
                    currentUserPresetName = name;
                rebuildPresetMenu();
            };
            if (audioProcessor.userPresetExists (name) && name != currentUserPresetName)
            {
                juce::AlertWindow::showOkCancelBox (
                    juce::AlertWindow::QuestionIcon, "Overwrite User Preset?",
                    "A user preset named \"" + name + "\" already exists. Overwrite it?",
                    "Overwrite", "Cancel", nullptr,
                    juce::ModalCallbackFunction::create (
                        [this, doSave] (int confirmed)
                        {
                            if (confirmed == 1)
                                doSave();
                            else
                                refreshPresetSelectionDisplay();
                        }));
            }
            else
            {
                doSave();
            }
        }), true);
}

void RetroVerb224AudioProcessorEditor::deleteUserPresetFlow()
{
    if (userPresetNames.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync (
            juce::AlertWindow::InfoIcon, "Delete User Preset",
            "There are no user presets to delete.");
        refreshPresetSelectionDisplay();
        return;
    }

    auto* window = new juce::AlertWindow ("Delete User Preset",
                                          "Choose the user preset to delete:",
                                          juce::AlertWindow::NoIcon);
    window->addComboBox ("presetList", userPresetNames);
    if (currentUserPresetName.isNotEmpty())
        if (auto* box = window->getComboBoxComponent ("presetList"))
            box->setSelectedItemIndex (userPresetNames.indexOf (currentUserPresetName),
                                       juce::dontSendNotification);
    window->addButton ("Delete", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create (
        [this, window] (int result)
        {
            if (result != 1)
            {
                refreshPresetSelectionDisplay();
                return;
            }
            juce::String name;
            if (auto* box = window->getComboBoxComponent ("presetList"))
            {
                const int idx = box->getSelectedItemIndex();
                if (idx >= 0 && idx < userPresetNames.size())
                    name = userPresetNames[idx];
            }
            if (name.isEmpty())
            {
                refreshPresetSelectionDisplay();
                return;
            }
            juce::AlertWindow::showOkCancelBox (
                juce::AlertWindow::WarningIcon, "Delete User Preset?",
                "Delete the user preset \"" + name + "\"? This cannot be undone.",
                "Delete", "Cancel", nullptr,
                juce::ModalCallbackFunction::create (
                    [this, name] (int confirmed)
                    {
                        if (confirmed == 1)
                        {
                            audioProcessor.deleteUserPreset (name);
                            if (currentUserPresetName == name)
                                currentUserPresetName.clear();
                        }
                        rebuildPresetMenu();
                    }));
        }), true);
}

void RetroVerb224AudioProcessorEditor::updateABButtons()
{
    const bool aActive = audioProcessor.getActiveABSlot() == 0;
    if (abButtonA.getToggleState() != aActive)
        abButtonA.setToggleState (aActive, juce::dontSendNotification);
    if (abButtonB.getToggleState() == aActive)
        abButtonB.setToggleState (! aActive, juce::dontSendNotification);
}

void RetroVerb224AudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient (panelTop, 0.0f, 0.0f,
                                   panelBottom, 0.0f, bounds.getHeight(), false);
    g.setGradientFill (gradient);
    g.fillRect (bounds);

    // Subtle brushed-metal vertical lines
    g.setColour (juce::Colours::white.withAlpha (0.015f));
    for (int x = 0; x < getWidth(); x += 3)
        g.drawVerticalLine (x, 0.0f, bounds.getHeight());

    g.setColour (panelBorder);
    g.drawRect (bounds.reduced (0.5f), 1.0f);

    // Corner screws
    for (auto centre : { juce::Point<float> (14.0f, 14.0f),
                         juce::Point<float> ((float) getWidth() - 14.0f, 14.0f),
                         juce::Point<float> (14.0f, (float) getHeight() - 14.0f),
                         juce::Point<float> ((float) getWidth() - 14.0f, (float) getHeight() - 14.0f) })
    {
        g.setColour (juce::Colour (0xff2c2e32));
        g.fillEllipse (centre.x - 5.0f, centre.y - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colour (0xff60646a));
        g.drawEllipse (centre.x - 5.0f, centre.y - 5.0f, 10.0f, 10.0f, 1.0f);
        g.setColour (juce::Colour (0xff141517));
        g.drawLine (centre.x - 3.0f, centre.y, centre.x + 3.0f, centre.y, 1.0f);
    }

    // LCD frames behind the top-row value labels
    for (const auto& box : valueBoxBounds)
    {
        if (box.isEmpty())
            continue;
        const auto fb = box.toFloat();
        g.setColour (lcdBg);
        g.fillRoundedRectangle (fb, 3.0f);
        g.setColour (juce::Colour (0xff05070a));
        g.drawRoundedRectangle (fb.reduced (0.5f), 3.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawRoundedRectangle (fb.reduced (1.5f), 2.0f, 1.0f);
    }
}

void RetroVerb224AudioProcessorEditor::resized()
{
    titleLabel.setBounds (0, 12, getWidth(), 32);

    programBox.setBounds (36, 58, 264, 34);
    presetBox.setBounds (312, 58, 208, 34);
    abButtonA.setBounds (532, 58, 44, 34);
    abCopyButton.setBounds (582, 58, 28, 34);
    abButtonB.setBounds (616, 58, 44, 34);
    powerButton.setBounds (648, 52, 56, 60);

    const int rowACentres[5] = { 84, 222, 360, 498, 636 };
    for (int i = 0; i < 5; ++i)
    {
        const int cx = rowACentres[i];
        knobs[i].nameLabel.setBounds (cx - 69, 114, 138, 20);
        knobs[i].slider.setBounds (cx - 52, 136, 104, 104);
        valueBoxBounds[i] = { cx - 46, 248, 92, 22 };
        knobs[i].valueLabel.setBounds (valueBoxBounds[i]);
    }

    const int rowBCentres[6] = { 70, 188, 306, 424, 542, 660 };
    for (int i = 0; i < 6; ++i)
    {
        const int cx = rowBCentres[i];
        auto& knob = knobs[5 + i];
        knob.nameLabel.setBounds (cx - 59, 284, 118, 18);
        knob.slider.setBounds (cx - 42, 298, 84, 84);
        knob.valueLabel.setBounds (cx - 46, 382, 92, 18);
    }

    versionLabel.setBounds (getWidth() - 80, getHeight() - 18, 54, 14);
}
