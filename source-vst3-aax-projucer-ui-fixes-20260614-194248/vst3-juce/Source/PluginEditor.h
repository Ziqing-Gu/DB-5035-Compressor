#pragma once

#include <JuceHeader.h>
#include <array>
#include <functional>
#include <memory>
#include "PluginProcessor.h"

class PanelConstrainer : public juce::ComponentBoundsConstrainer
{
public:
    void setVintage (bool shouldUseVintage) { vintage = shouldUseVintage; }
    void setHelpExpanded (bool shouldExpand) { helpExpanded = shouldExpand; }

    int getMinimumWidth() const { return helpExpanded ? 900 : 400; }
    int getMaximumWidth() const
    {
        return juce::jmin (1920, juce::roundToInt (1200.0f * getBaseWidth() / getBaseHeight()));
    }

    int getHeightForWidth (int width) const
    {
        width = juce::jlimit (getMinimumWidth(), getMaximumWidth(), width);

        if (helpExpanded)
            return juce::roundToInt (width * 780.0f / 1200.0f);

        // The Vintage command strip keeps a fixed pixel height while only the
        // hardware panel below it is scaled.  Treating the entire editor as a
        // uniformly scaled 1200x227 surface clipped the panel at small sizes
        // and left unused space at larger sizes.
        if (vintage)
            return juce::jmax (100, 28 + juce::roundToInt (width * 199.0f / 1200.0f));

        return juce::roundToInt (width * getBaseHeight() / getBaseWidth());
    }

    void checkBounds (juce::Rectangle<int>& bounds,
                      const juce::Rectangle<int>& previousBounds,
                      const juce::Rectangle<int>& limits,
                      bool isStretchingTop,
                      bool isStretchingLeft,
                      bool,
                      bool) override
    {
        juce::ignoreUnused (limits);

        const auto width = juce::jlimit (getMinimumWidth(), getMaximumWidth(), bounds.getWidth());
        bounds.setSize (width, getHeightForWidth (width));

        if (isStretchingLeft)
            bounds.setRight (previousBounds.getRight());

        if (isStretchingTop)
            bounds.setBottom (previousBounds.getBottom());
    }

private:
    float getBaseWidth() const { return helpExpanded ? 1200.0f : (vintage ? 1200.0f : 1120.0f); }
    float getBaseHeight() const
    {
        return helpExpanded ? 780.0f : (vintage ? 227.0f : 450.0f);
    }

    bool vintage = false;
    bool helpExpanded = false;
};

class DB5035AudioProcessorEditor final : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit DB5035AudioProcessorEditor (DB5035AudioProcessor&);
    ~DB5035AudioProcessorEditor() override;
    void refreshAgentRead (bool failed);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    enum class UiStyle { classic = 0, vintage = 1 };

    class HardwareLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        void drawRotarySlider (juce::Graphics& g,
                               int x,
                               int y,
                               int width,
                               int height,
                               float sliderPos,
                               float rotaryStartAngle,
                               float rotaryEndAngle,
                               juce::Slider& slider) override;

        void drawButtonBackground (juce::Graphics& g,
                                   juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override;

        void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    };

    class FlatCommandLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        void drawButtonBackground (juce::Graphics& g,
                                   juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override;

        void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    };

    class ClassicLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        void drawRotarySlider (juce::Graphics& g,
                               int x,
                               int y,
                               int width,
                               int height,
                               float sliderPos,
                               float rotaryStartAngle,
                               float rotaryEndAngle,
                               juce::Slider& slider) override;

        void drawButtonBackground (juce::Graphics& g,
                                   juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override;

        void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    };

    class ScrewLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        void drawButtonBackground (juce::Graphics& g,
                                   juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override;

        void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    };

    class MeterBar final : public juce::Component
    {
    public:
        void setValue (float newValueDb, float newMinimumDb, float newMaximumDb, bool isReductionMeter);
        void setPeakHold (float newPeakDb);
        void paint (juce::Graphics& g) override;
        void mouseDown (const juce::MouseEvent& event) override;

        std::function<void()> onResetPeak;

    private:
        float valueDb = -80.0f;
        float minimumDb = -80.0f;
        float maximumDb = 6.0f;
        float heldPeakDb = 0.0f;
        bool showPeakHold = false;
        bool reduction = false;
    };

    class VUMeter final : public juce::Component
    {
    public:
        enum class Mode { input, output, reduction };
        void setMode (Mode newMode);
        Mode getMode() const { return mode; }
        void setValue (float newValueDb, float newMinimumDb, float newMaximumDb);
        void setPeakHold (float newPeakDb);
        void paint (juce::Graphics& g) override;
        void mouseDown (const juce::MouseEvent& event) override;

        std::function<void()> onResetPeak;

    private:
        static float dbToNormalised (float dB)
        {
            constexpr auto meterMin = -24.0f;
            constexpr auto meterMax = 3.0f;
            const auto levelMin = std::pow (10.0f, meterMin / 20.0f);
            const auto levelMax = std::pow (10.0f, meterMax / 20.0f);
            const auto level = std::pow (10.0f, juce::jlimit (meterMin, meterMax, dB) / 20.0f);
            return (level - levelMin) / (levelMax - levelMin);
        }

        float valueDb = -80.0f;
        float minimumDb = -80.0f;
        float maximumDb = 6.0f;
        float heldPeakDb = 0.0f;
        bool showPeakHold = false;
        Mode mode = Mode::output;
        float smoothedAngle = 0.0f;
        float targetAngle = 0.0f;
        double lastNeedleUpdateMs = 0.0;
        bool hasNeedlePosition = false;
    };

    class ParameterSlider final : public juce::Slider
    {
    public:
        void setValueLabel (juce::Label* labelToUse);
        void setNameLabel (juce::Label* labelToUse);

        void mouseDown (const juce::MouseEvent& event) override;
        void mouseDrag (const juce::MouseEvent& event) override;
        void mouseUp (const juce::MouseEvent& event) override;
        void mouseDoubleClick (const juce::MouseEvent& event) override;

        bool editable = true;
        bool showValueWhileDragging = false;
        std::function<juce::String()> valueTextFormatter;

    private:
        juce::Label* valueLabel = nullptr;
        juce::Label* nameLabel = nullptr;
        void showTransientValue();
        juce::String getDisplayText() const;

    };

    class KnobComponent final : public juce::Component
    {
    public:
        KnobComponent()
        {
            setPaintingIsUnclipped (true);
            slider.setPaintingIsUnclipped (true);
            addAndMakeVisible (slider);
            addAndMakeVisible (nameLabel);
            addChildComponent (valueLabel);
        }

        void paint (juce::Graphics& g) override;
        void resized() override;

        ParameterSlider slider;
        juce::Label nameLabel;
        juce::Label valueLabel;
        juce::Colour knobColour;
        bool stepped = false;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::StringArray scaleLabels;
        float scaleStartAngle = 0.0f;
        float scaleEndAngle = 0.0f;
        int scaleTickCount = 0;
        int labelYOffset = 0;
        bool vintageLayout = true;
    };

    struct ButtonControl
    {
        juce::TextButton button;
        juce::Label name;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };

    struct CommandButtonControl
    {
        juce::TextButton button;
        juce::Label name;
    };

    class HelpOverlay final : public juce::Component
    {
    public:
        HelpOverlay();
        void setAgentStyle (juce::LookAndFeel* style) { helpContent.agent.setLookAndFeel (style); }
        void updateAgent (const DB5035AudioProcessor&, bool failed = false);
        std::function<void()> onAgent;

        void paint (juce::Graphics& g) override;
        void resized() override;

        std::function<void()> onClose;

    private:
        class HelpContent final : public juce::Component
        {
        public:
            HelpContent();
            void paint (juce::Graphics& g) override;
            void resized() override;
            juce::TextButton agent;
        };

        juce::TextButton closeButton;
        HelpContent helpContent;
        juce::Viewport helpViewport;
    };

    void timerCallback() override;
    void configureKnob (KnobComponent& control,
                        const juce::String& parameterId,
                        const juce::String& labelText,
                        juce::Colour knobColour,
                        float startAngle,
                        float endAngle,
                        bool stepped);
    void configureButton (ButtonControl& control, const juce::String& parameterId, const juce::String& labelText);
    void configureCommandButton (CommandButtonControl& control, const juce::String& labelText);
    void layoutContent();
    void layoutCommandStrip();
    void layoutButton (ButtonControl& control, juce::Rectangle<int> bounds);

    static void drawSignature (juce::Graphics& g);

    void updateValueLabels();
    void layoutClassicContent();
    void layoutVintageContent();
    void layoutClassicButton (ButtonControl& control, juce::Rectangle<int> bounds);
    void layoutClassicKnob (KnobComponent& control, juce::Rectangle<int> bounds);
    void layoutClassicCommandButton (CommandButtonControl& control, juce::Rectangle<int> bounds);
    void applyUiStyle (UiStyle style, bool resizeEditor);
    void showHelpOverlay();
    void closeHelpOverlay();
    void updateUiStyleButton();
    void paintClassic (juce::Graphics& g);
    void drawClassicHardwareFrame (juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawClassicSignature (juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawClassicKnobScale (juce::Graphics& g,
                               juce::Rectangle<int> bounds,
                               const juce::StringArray& labels,
                               float startAngle, float endAngle, bool majorLabels);
    void updateUndoRedoButtons();
    void updateCompareButtons();
    void updateOversamplingButton();
    void updateLoudnessMeasurementButton();
    void updateMatchButton();
    void updateSidechainButtons();
    void updateVuModeFromProcessor();

    DB5035AudioProcessor& audioProcessor;
    PanelConstrainer panelConstrainer;
    HardwareLookAndFeel hardwareLookAndFeel;
    ClassicLookAndFeel classicLookAndFeel;
    FlatCommandLookAndFeel flatCommandLookAndFeel;
    ScrewLookAndFeel screwLookAndFeel;
    juce::Component scaledContent;
    juce::ImageComponent panelOverlay;
    struct TextOverlay final : public juce::Component
    {
        void paint (juce::Graphics& g) override;
        bool hitTest (int, int) override { return false; }
    } textOverlay;
    std::array<KnobComponent, 6> knobs;
    std::array<juce::String, 6> knobParameterIds;
    std::array<ButtonControl, 3> buttons;
    std::array<juce::String, 3> buttonParameterIds;
    std::array<CommandButtonControl, 2> historyButtons;
    std::array<CommandButtonControl, 3> compareButtons;
    CommandButtonControl helpButton;
    CommandButtonControl oversamplingButton;
    CommandButtonControl loudnessMeasurementButton;
    CommandButtonControl matchButton;
    CommandButtonControl keyButton;
    CommandButtonControl keyModeButton;
    CommandButtonControl listenButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> keyModeAttachment;
    juce::Component::SafePointer<juce::CallOutBox> keyPopup;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> loudnessMeasurementAttachment;
    juce::TextButton uiStyleButton;
    HelpOverlay helpOverlay;
    VUMeter vuMeter;
    juce::TextButton vuModeButton;
    MeterBar inputMeter;
    MeterBar gainReductionMeter;
    MeterBar outputMeter;
    juce::Label inputMeterLabel;
    juce::Label gainReductionMeterLabel;
    juce::Label outputMeterLabel;
    UiStyle uiStyle = UiStyle::classic;
    float gainReductionPeakHoldDb = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DB5035AudioProcessorEditor)
};
