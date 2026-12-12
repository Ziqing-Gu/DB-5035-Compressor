#pragma once
#include "PluginProcessor.h"
#include <sstream>

namespace db5035
{
class KeyLevel final : public juce::Label
{
public:
    enum class Gesture { single, first, moving, finish };
    std::function<void (float, Gesture)> onLevel;

    KeyLevel()
    {
        setEditable (false, true, false);
        setJustificationType (juce::Justification::centred);
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        setColour (backgroundColourId, juce::Colour (0xff101413));
        setColour (outlineColourId, juce::Colour (0xff525956));
        setColour (textColourId, juce::Colour (0xfff3e8cf));
        setColour (backgroundWhenEditingColourId, juce::Colour (0xff101413));
        setColour (textWhenEditingColourId, juce::Colour (0xffffcc22));
        setTooltip (juce::String::fromUTF8 (u8"上下拖动调节；Shift 微调，Alt / Option 单击归零。双击输入 dB 或 -inf 静音，回车确认，Esc 取消。"));
        onEditorShow = [this]
        {
            if (auto* input = getCurrentTextEditor())
            {
                input->setText (db <= KeyRoute::silence ? "-inf" : juce::String (db, 3), false);
                input->selectAll();
            }
        };
        onTextChange = [this]
        {
            auto input = getText().trim().toLowerCase().replace (juce::String::fromUTF8 (u8"−"), "-");
            if (input.endsWith ("db")) input = input.dropLastCharacters (2).trim();
            if (input == "-inf" || input == juce::String::fromUTF8 (u8"-∞"))
                commit (KeyRoute::silence, Gesture::single);
            else
            {
                std::istringstream parser (input.toStdString());
                parser.imbue (std::locale::classic());
                float value = 0;
                if ((parser >> value) && parser.eof() && std::isfinite (value))
                    commit (value, Gesture::single);
                else
                    display();
            }
        };
        display();
    }

    void sync (float level)
    {
        if (isBeingEdited() || dragging || level == db) return;
        db = level;
        display();
    }

    float value() const noexcept { return db; }

    void mouseDown (const juce::MouseEvent& e) override
    {
        previousY = e.getScreenY();
        dragging = false;
        resetClick = e.mods.isAltDown();
        if (resetClick) commit (0.f, Gesture::single);
        else juce::Label::mouseDown (e);
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (! e.mods.isAltDown()) juce::Label::mouseDoubleClick (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (resetClick || isBeingEdited() || ! e.mouseWasDraggedSinceMouseDown()) return;
        const int delta = previousY - e.getScreenY();
        if (delta == 0) return;
        previousY = e.getScreenY();
        const auto phase = dragging ? Gesture::moving : Gesture::first;
        dragging = true;
        commit (db + (float) delta / (e.mods.isShiftDown() ? 40.f : 4.f), phase);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (dragging && onLevel) onLevel (db, Gesture::finish);
        else if (! resetClick) juce::Label::mouseUp (e);
        dragging = false;
    }

private:
    void commit (float level, Gesture phase)
    {
        db = juce::jlimit (KeyRoute::silence, 24.f, level);
        display();
        if (onLevel) onLevel (db, phase);
    }

    void display()
    {
        const auto text = db <= KeyRoute::silence ? juce::String::fromUTF8 (u8"−∞") : juce::String (db, 2);
        setText (text + " dB", juce::dontSendNotification);
    }

    float db = 0.f;
    int previousY = 0;
    bool resetClick = false, dragging = false;
};

// A desktop callout keeps the mixer readable even on the short Vintage skin.
class KeyPanel final : public juce::Component, private juce::Timer
{
public:
    KeyPanel (juce::Component& editor, DB5035AudioProcessor& p) : owner (&editor), processor (p)
    {
        setSize (482, 290);
        addAndMakeVisible (reload);
        reload.setBounds (386, 9, 80, 26);
        reload.setButtonText ("Refresh");
        reload.onClick = [this] { if (owner) refresh(); };
        addAndMakeVisible (view);
        view.setBounds (8, 50, 466, 170);
        view.setViewedComponent (&rows, false);
        view.setScrollBarsShown (true, false);
        addAndMakeVisible (host);
        host.setButtonText ("Mix DAW sidechain");
        host.setBounds (14, 227, 195, 32);
        host.onClick = [this]
        {
            if (! owner) return;
            auto mix = processor.sidechainKeys().mix();
            mix.includeHost = host.getToggleState();
            change (mix, mix.includeHost);
        };
        addAndMakeVisible (clear);
        clear.setButtonText ("DAW only");
        clear.setBounds (235, 229, 112, 29);
        clear.onClick = [this]
        {
            if (! owner) return;
            auto mix = processor.sidechainKeys().mix();
            mix.dawOnly();
            change (mix, false);
        };
        addAndMakeVisible (done);
        done.setButtonText ("Done");
        done.setBounds (358, 229, 102, 29);
        done.onClick = [this] { dismiss(); };
        refresh();
        startTimer (400);
    }

    ~KeyPanel() override
    {
        stopTimer();
        view.setViewedComponent (nullptr, false);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff1c201f));
        g.setColour (juce::Colour (0xfff3e8cf));
        g.setFont (juce::FontOptions (16.f, juce::Font::bold));
        g.drawText ("MULTI   /   External Sidechain", 17, 9, 226, 26, juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (13.f));
        g.setColour (juce::Colour (0xffffcc22));
        g.drawText (status, 244, 9, 130, 26, juce::Justification::centredRight);
        g.setColour (juce::Colour (0xffbec7c8));
        if (entries.empty())
            g.drawText ("Enable Multi on a ChainScope A, B or C sender.", 0, 90, getWidth(), 60,
                        juce::Justification::centred);
        g.setFont (juce::FontOptions (12.f));
        g.drawFittedText ("Drag up/down   |   Shift: fine   |   Alt/Option: 0 dB   |   Double-click: dB or -inf",
                          12, 261, 458, 22, juce::Justification::centred, 1);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawHorizontalLine (43, 16, 465);
        g.drawHorizontalLine (222, 16, 465);
    }
private:
    struct Row
    {
        juce::ToggleButton enabled;
        KeyLevel gain;
        KeyRoute item;
    };

    void dismiss()
    {
        if (auto* box = findParentComponentOfClass<juce::CallOutBox>()) box->dismiss();
    }

    void timerCallback() override
    {
        if (! owner) { stopTimer(); dismiss(); return; }
        if (juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown()) return;
        for (const auto& row : entries)
            if (row->gain.isBeingEdited()) return;
        refresh();
    }

    void change (const KeyMix& mix, bool enableExternal, KeyLevel::Gesture phase = KeyLevel::Gesture::single)
    {
        auto& history = processor.getUndoManager();
        if (phase == KeyLevel::Gesture::single || phase == KeyLevel::Gesture::first)
            history.beginNewTransaction ("External sidechain");
        if (phase != KeyLevel::Gesture::finish)
            processor.sidechainKeys().setMix (mix, &history);
        if (enableExternal)
            if (auto* ext = processor.getValueTreeState().getParameter ("externalSidechain"); ext && ext->getValue() < 0.5f)
            {
                ext->beginChangeGesture();
                ext->setValueNotifyingHost (1.f);
                ext->endChangeGesture();
            }
        if (phase == KeyLevel::Gesture::first || phase == KeyLevel::Gesture::moving) return;
        processor.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
        history.beginNewTransaction();
        refreshControls (mix);
    }

    static auto find (KeyMix& mix, const juce::String& id)
    {
        return std::find_if (mix.sources.begin(), mix.sources.end(), [&] (const auto& route) { return route.id == id; });
    }

    void refreshControls (KeyMix mix)
    {
        for (auto& row : entries)
        {
            const auto it = find (mix, row->item.id);
            const bool known = it != mix.sources.end();
            const bool selected = known && it->enabled;
            row->enabled.setToggleState (selected, juce::dontSendNotification);
            row->enabled.setEnabled (selected || row->item.online);
            row->gain.sync (known ? it->db : 0.f);
        }
        const bool multi = mix.activeCount() > 0;
        host.setEnabled (multi);
        host.setToggleState (mix.includeHost, juce::dontSendNotification);
        clear.setEnabled (multi);
        const bool ext = processor.getValueTreeState().getRawParameterValue ("externalSidechain")->load() > 0.5f;
        status = ! ext ? "INNER" : ! multi ? "EX / DAW"
                        : processor.sidechainKeys().receiving() ? "EX / Connected" : "EX / Waiting";
        repaint();
    }

    void refresh()
    {
        auto list = MultiKey::discover();
        auto mix = processor.sidechainKeys().mix();
        for (auto item : mix.sources)
            if (item.enabled && std::none_of (list.begin(), list.end(), [&] (const auto& available) { return item.id == available.id; }))
            {
                item.online = false;
                list.push_back (item);
            }

        if (entries.size() != list.size()
            || ! std::equal (entries.begin(), entries.end(), list.begin(), [] (const auto& row, const auto& src)
            {
                return row->item.id == src.id && row->item.label == src.label && row->item.online == src.online;
            }))
        {
            entries.clear();
            rows.setSize (449, (int) list.size() * 42);
            for (const auto& src : list)
            {
                const auto y = (int) entries.size() * 42;
                auto& r = *entries.emplace_back (std::make_unique<Row>());
                r.item = src;
                rows.addAndMakeVisible (r.enabled);
                rows.addAndMakeVisible (r.gain);
                r.enabled.setBounds (0, y, 312, 40);
                r.enabled.setComponentID ("route-" + src.id);
                r.gain.setComponentID ("level-" + src.id);
                auto name = src.displayName();
                if (std::count_if (list.begin(), list.end(), [&] (const auto& s) { return s.displayName() == name; }) > 1)
                    name = src.id.substring (0, 6) + "  " + name;
                r.enabled.setButtonText ((src.online ? "" : "[Offline] ") + name);
                r.enabled.setTooltip (src.displayName() + "  /  " + src.id);
                r.enabled.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffffcc22));
                r.enabled.onClick = [this, &r]
                {
                    if (! owner) return;
                    auto config = processor.sidechainKeys().mix();
                    const auto add = r.enabled.getToggleState();
                    if (! config.update (r.item, add, r.gain.value())) { refreshControls (config); return; }
                    if (! config.activeCount()) config.dawOnly();
                    change (config, add);
                };
                r.gain.setBounds (320, y + 6, 123, 28);
                r.gain.onLevel = [this, &r] (float db, KeyLevel::Gesture phase)
                {
                    if (! owner) return;
                    auto config = processor.sidechainKeys().mix();
                    const bool selected = r.enabled.getToggleState();
                    if (! config.update (r.item, selected, db)) { refreshControls (config); return; }
                    change (config, selected, phase);
                };
            }
        }
        refreshControls (mix);
    }

    juce::Component::SafePointer<juce::Component> owner;
    DB5035AudioProcessor& processor;
    juce::Component rows;
    juce::Viewport view;
    juce::ToggleButton host;
    juce::TextButton clear, done, reload;
    juce::String status;
    std::vector<std::unique_ptr<Row>> entries;
};
}
