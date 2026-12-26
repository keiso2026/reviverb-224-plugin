#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Preset menu trigger - a plain juce::Button, NOT a ComboBox.
// Re-selecting the currently shown preset must re-apply it, but a
// stock ComboBox never fires onChange for an unchanged id. The
// corrected pattern (shared template, as built in ReviVerb 140):
// the trigger carries NO popup state - every click fires onClick,
// the editor shows its own PopupMenu (which reports EVERY chosen
// id, including the current preset, and 0 on dismiss), and the
// processor half (requestPresetReapply()) makes the re-apply land.
// Do NOT use a ComboBox showPopup() override: it latches JUCE
// ComboBox's private menuActive flag and the menu opens only once.
class PresetMenuButton final : public juce::Button
{
public:
    PresetMenuButton() : juce::Button ({}) {}
    void setDisplayedText (const juce::String& text) { displayedText = text; repaint(); }
    juce::String getDisplayedText() const { return displayedText; }
    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff2f3b46));
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (juce::Colour (0xff9aa4ac));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);
        const float arrowW = 26.0f;
        g.setColour (highlighted || down ? juce::Colour (0xff4da3ff) : juce::Colour (0xff8e8e96));
        juce::Path arrow;
        const float cx = bounds.getRight() - arrowW * 0.5f, cy = bounds.getCentreY();
        arrow.addTriangle (cx - 5.0f, cy - 3.0f, cx + 5.0f, cy - 3.0f, cx, cy + 4.0f);
        g.fillPath (arrow);
        g.setColour (juce::Colours::whitesmoke);
        g.setFont (juce::FontOptions (13.5f));
        g.drawText (displayedText, getLocalBounds().withWidth ((int) (bounds.getWidth() - arrowW - 4)).reduced (8, 0),
                    juce::Justification::centredLeft, true);
    }
private:
    juce::String displayedText;
};

class RetroVerb224AudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RetroVerb224AudioProcessorEditor (RetroVerb224AudioProcessor& processor);
    ~RetroVerb224AudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
    // Preset menu path (public for the headless editor-sequence
    // tests): the trigger button's onClick calls openPresetMenu()
    // and nothing else; the async result lands in
    // handlePresetMenuResult() (0 = dismissed, change nothing).
    void openPresetMenu();
    void handlePresetMenuResult (int result);
    void applyPresetMenuChoice (int itemId);
    int getPresetMenuOpenCount() const noexcept { return presetMenuOpenCount; }
    using PresetMenuPresenter = std::function<void (juce::PopupMenu, std::function<void (int)>)>;
    void setPresetMenuPresenter (PresetMenuPresenter presenter) { presetMenuPresenter = std::move (presenter); }
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label,
                            const juce::String& name, int textBoxWidth, int textBoxHeight);
    // Preset menu: factory presets + user presets + Save/Delete
    // actions in the editor's own PopupMenu (see PresetMenuButton
    // above). User presets live in the same menu, marked
    // "User: <name>", as in the shared template.
    int currentPresetMenuId();
    void rebuildPresetMenu();
    void refreshPresetSelectionDisplay();
    void saveUserPresetFlow();
    void deleteUserPresetFlow();
    void updateABButtons();
    RetroVerb224AudioProcessor& audioProcessor;
    juce::Label titleLabel, programLabel, presetLabel, versionLabel;
    juce::ComboBox programBox;
    PresetMenuButton presetBox;
    int displayedPresetId = 0;
    int presetMenuOpenCount = 0;
    PresetMenuPresenter presetMenuPresenter;
    juce::ToggleButton powerToggle { "ON" };
    juce::TextButton abButtonA { "A" }, abCopyButton, abButtonB { "B" };
    juce::StringArray userPresetNames;
    juce::String currentUserPresetName; // empty = factory selection shown
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    SliderWithLabel decaySlider, preDelaySlider, bassDecaySlider, dampingSlider,
                    diffusionSlider, chorusSlider, lowCutSlider, highCutSlider,
                    widthSlider, mixSlider, outputSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment, preDelayAttachment, bassDecayAttachment,
                                      dampingAttachment, diffusionAttachment, chorusAttachment,
                                      lowCutAttachment, highCutAttachment, widthAttachment,
                                      mixAttachment, outputAttachment;
    std::unique_ptr<ComboBoxAttachment> programAttachment; // presetBox is a plain button (see above)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerb224AudioProcessorEditor)
};
